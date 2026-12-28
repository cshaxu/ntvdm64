import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { taskCleanupInputs, verifyTaskCleanupStage, verifyTaskCleanup } from './dpmi/task-cleanup.mjs';
import { saveRuntimeManifest } from './observation/runtime-package.mjs';
import { prepareProbeBatch, probeScreens } from './dos/probe-batch.mjs';
import { withDosProbeSession } from './dos/probe-session.mjs';

const { RuntimeRoot, Observer, BuildRoot, Case, DosOnly = '0' } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'BuildRoot', 'Case'], ['DosOnly']);
const observer = fs.realpathSync(Observer);
const runtime = fs.realpathSync(RuntimeRoot);
const cache = path.join(repo, 'build/.ninja/fixtures-x86');
const probes = path.join(cache, 'guest-probes/memory-transition');
const sources = path.join(repo, 'test/integration/observation');
const int32 = ['S38_INT32_RETURN_OK', 'S38_FAULT32_RETURN_NEGATIVE_OK', 'S38_HARDWARE_IRQ_RETURN_OK'];
const desc32 = ['S38_DESCRIPTOR_CLIENT32_OK', 'S38_DESCRIPTOR_REJECTION_PRESERVATION_OK'];
const tsrMarkers = ['S38_INT21_IO_STATE_FAILURE_CLEANUP_OK', 'S38_TSR_PARENT_RETURN_OK', 'S38_TSR_FOLLOWING_DPMI_CLIENTS_OK',
    'S38_TSR_MCB_OWNER_SIZE_CONTENT_OK', ...desc32];
const table = {
    interrupt16: ['dpmi_interrupt_return.asm', [], ['S38_INT16_RETURN_OK', 'S38_FAULT16_RETURN_NEGATIVE_OK', 'S38_HARDWARE_IRQ_RETURN_OK']],
    interrupt32: ['dpmi_interrupt_return.asm', ['CLIENT32'], int32],
    code32: ['dpmi_interrupt_return.asm', ['CLIENT32', 'CODE32'], int32],
    'descriptor16': ['dpmi_descriptor_contract.asm', [], [desc32[1]]],
    'descriptor32': ['dpmi_descriptor_contract.asm', ['CLIENT32'], desc32],
    'descriptor-lifetime': ['dpmi_descriptor_contract.asm', ['CLIENT32'], desc32],
    'memory-info': ['dpmi_memory_info.asm', [], ['S38_MEMORY_INFO_ALLOC_FREE_FIELDS_OK']],
    'memory-info-high': ['dpmi_memory_info.asm', ['CLIENT32', 'HIGH_OFFSET'],
        ['S38_MEMORY_INFO_HIGH_EDI_OK', 'S38_MEMORY_INFO_CLIENT32_OK', 'S38_MEMORY_INFO_ALLOC_FREE_FIELDS_OK']],
    'tsr-resident': ['dpmi_int21_state.asm', ['TSR_EXIT'], tsrMarkers],
    'tsr-pm-resident': ['dpmi_int21_state.asm', ['TSR_EXIT', 'TSR_PM_RETENTION'], [...tsrMarkers, 'S38_TSR_PM_SELECTOR_MEMORY_RETAINED_OK']],
    'task-cleanup': ['dpmi_task_cleanup.asm', [], ['S36_DPMI_TASK_EXIT_CAPACITY_RESTORED_OK']],
    'ems-call': ['ems_call_return_probe.asm', [], ['T430_EMS_CALL_RETURN_STACK_MAP_OK']],
    'xms-failure': ['xms_capability.asm', ['FORCED_RELOCATION'], ['S36_XMS_FORCED_RELOCATION_DATA_RELEASE_OK']]
};
assert(Case === 'all' || Object.hasOwn(table, Case), 'Unknown memory transition case');
assert(/^[01]$/.test(DosOnly), 'DosOnly requires 0 or 1');
assert(DosOnly === '0' || Case.startsWith('tsr-'), 'DosOnly selection applies to TSR cases');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const baseEnv = await logonEnvironmentVariables(path.join(cache, 'logon-environment.exe'), path.join(root, 'environment-process.json'));

function prepareInputs(name, out, source, tsr) {
    const lifetime = name === 'descriptor-lifetime';
    const template = name === 'ems-call' ? path.join(cache, 'guest-probes/cpu-integration/CallReturn.COM')
        : path.join(probes, (lifetime ? 'descriptor32' : name) + '.COM');
    const sourceInputs = [path.join(sources, source)];
    let probe = tsr ? 'D38T16.COM' : lifetime ? 'D38I.COM' : 'S6PROBE.COM';
    const files = [];
    const copy = (source, local) => {
        const target = path.join(out, local);
        fs.copyFileSync(source, target, fs.constants.COPYFILE_EXCL);
        files.push(target);
    };
    if (name === 'task-cleanup') {
        const cleanup = taskCleanupInputs(probes, out);
        sourceInputs.push(path.join(sources, 'dpmi_suballoc.asm'));
        return { files: cleanup.map(file => file.copy), sourceInputs, probe, cleanup };
    }
    copy(template, probe);
    if (tsr) {
        copy(path.join(probes, name.replace('-resident', '-check') + '.COM'), 'D38R.COM');
        copy(path.join(probes, 'descriptor32.COM'), 'D38I.COM');
        sourceInputs.push(path.join(sources, 'dpmi_tsr_resident.asm'), path.join(sources, 'dpmi_descriptor_contract.asm'));
    }
    if (lifetime || tsr) {
        probe = tsr ? 'T.BAT' : 'S6PROBE.BAT';
        const source = path.join(repo, 'test/integration/dpmi', tsr ? 'dpmi_tsr_lifetime.bat' : 'dpmi_pm_lifetime.bat');
        const batch = path.join(out, probe);
        fs.writeFileSync(batch, fs.readFileSync(source, 'ascii').replace(/\r?\n/g, '\r\n'), 'ascii');
        files.push(batch);
        sourceInputs.push(source);
    }
    return { files, sourceInputs, probe };
}

async function prepareEms(out, stage, binary) {
    const script = path.join(repo, 'test/integration/setup/prepare-ems-test.cmd');
    const prepare = (folder, tag) => runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(script, [folder])],
        { windowsVerbatimArguments: true, stdout: path.join(out, 'ems-' + tag + '.txt'), timeout: 15000 });
    assert.equal((await prepare(out, 'nonstage')).exit, 2, 'EMS preparation admitted a non-stage directory');
    assert.equal((await prepare(stage, 'first')).exit, 0, 'EMS profile generation failed');
    const ems = ['E30.COM', 'E30.PIF', 'E30.NT', 'E30AUTO.NT'].map(file => path.join(binary, file));
    const hashes = ems.map(hashFile);
    assert.equal((await prepare(stage, 'repeat')).exit, 2, 'EMS preparation overwrote an existing profile');
    assert.deepEqual(ems.map(hashFile), hashes);
    writeJson(path.join(out, 'ems-preparation.json'), ems.map((file, index) => ({ file, sha256: hashes[index] })));
}

function prepareBatch(names, out) {
    // Run the five descriptor clients on a clean DOSX before the EXEC parent.
    const [lifetime, ...clients] = names;
    const inputs = prepareInputs(lifetime, out, table[lifetime][0], false);
    const entries = clients.map(name => ({ file: path.join(probes, name + '.COM') }));
    inputs.files.push(...prepareProbeBatch(out, 'S6PROBE.COM', entries, 'tests\\'));
    inputs.sourceInputs.push(...clients.map(name => path.join(sources, table[name][0])));
    fs.appendFileSync(path.join(out, inputs.probe), '\r\ntests\\S6PROBE.COM\r\n', 'ascii');
    return inputs;
}

async function run(session, names, out, dosOnly) {
    const [name] = names;
    const batch = names.length > 1;
    const [source, , markers] = table[name];
    const tsr = name.startsWith('tsr-');
    // DOSONLY's internal COMMAND sees AL. Native batch dispatch sees AH=03h as well.
    const status = dosOnly === '1' ? 0 : 0x0300;
    const expected = tsr ? [...markers, 'S38_TSR_RETURN_STATUS_' + status + '_OK'] : markers;
    const { files, sourceInputs, probe, cleanup } = batch ? prepareBatch(names, out) : prepareInputs(name, out, source, tsr);
    const restored = await session(files, async (stage, binary) => {
        const manifest = saveRuntimeManifest(stage, path.join(out, 'stage-manifest.json'));
        if (cleanup) verifyTaskCleanupStage(stage, cleanup);
        const image = path.join(stage, 'tests', probe);
        const product = ['run16.exe', 'ntsrv.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntcon.exe', 'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL']
            .map(name => path.join(binary, name));
        const hashes = product.map(file => {
            const name = path.basename(file).toLowerCase();
            return manifest.find(row => row.name.toLowerCase() === name).sha256;
        });
        writeJson(path.join(out, 'package.json'), product.map((file, index) => ({ file, sha256: hashes[index] })));
        writeJson(path.join(out, 'guest-identity.json'), [...sourceInputs, ...files, image, observer,
            path.join(binary, 'DOSX.EXE'), path.join(binary, 'HIMEM.SYS')].map(file => ({ file, sha256: hashFile(file) })));
        if (name === 'ems-call') await prepareEms(out, stage, binary);
        const report = path.join(out, 'guest.txt');
        const args = [path.join(binary, 'run16.exe'), stage, report, '--wait', name === 'ems-call' ? 'E30.PIF' : 'COMMAND.COM'];
        if (tsr) args.push('--observe-console-input-text', 'tests\\' + path.parse(probe).name + ' ' + status + ' ' + (status + 1) + '\rexit\rexit\r');
        else if (name !== 'ems-call') args.push('/c', image);
        args.push('--observation-timeout-ms', '25000');
        const env = { ...baseEnv, PATH: binary + ';' + baseEnv.PATH, TEMP: stage, TMP: stage,
            MVDM_OBSERVER_INITIAL_GEOMETRY: batch ? '80,50' : '80,30' };
        if (tsr) env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
        const result = await runOwned(observer, args, { env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 35000 });
        writeJson(path.join(out, 'observer-process.json'), result);
        const text = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && text.includes('result=exited') && text.includes('exit=0x00000000'), 'Guest did not exit naturally');
        if (tsr) assert(text.includes('scripted-console-input=delivered'), 'TSR batch and parent exit input not delivered');
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        // The first block is the lifetime BAT, followed by numbered COMs.
        const outputs = batch ? [screen.split('#0#', 1)[0], ...probeScreens(screen, names.length - 1)] : [screen];
        names.forEach((item, i) => {
            for (const marker of batch ? table[item][2] : expected) {
                const count = outputs[i].split(marker).length - 1;
                const required = item === 'descriptor-lifetime' ? 5 : tsr && desc32.includes(marker) ? 2 : 1;
                assert.equal(count, required, item + ': incorrect guest marker count: ' + marker);
            }
            if (item === 'descriptor16') assert(!outputs[i].includes(desc32[0]), 'Expected a 16-bit descriptor client');
            if (item === 'memory-info') assert.doesNotMatch(outputs[i], /S38_MEMORY_INFO_(?:HIGH_EDI|CLIENT32)_OK/);
        });
        if (tsr) assert.deepEqual(screen.match(/S38_TSR_RETURN_STATUS_\d+_OK/g), ['S38_TSR_RETURN_STATUS_' + status + '_OK']);
        if (name === 'descriptor-lifetime') assert.match(outputs[0], /S38_PM_FIVE_CLIENTS_OK/);
        assert.doesNotMatch(screen, /S38_FAIL|S36_DPMI_FAIL|S36_DPMI_TASK_EXIT_FAIL|T430_EMS_CALL_RETURN_FAIL|S35_XMS_FAIL/);
        assert.deepEqual(product.map(hashFile), hashes, 'Product changed during the test');
        if (cleanup) return verifyTaskCleanup(screen);
    });
    for (const item of names) {
        const result = { case: item, result: 'PASS', markers: batch ? table[item][2] : expected, exit: 0,
            definitions: table[item][1].map(def => '-D' + def), dosOnly: Number(dosOnly),
            tsrStatus: tsr ? status : null, ...restored };
        writeJson(path.join(out, batch ? item + '.json' : 'result.json'), result);
        console.log('PASS actual DOS guest ' + item + ' DOSONLY=' + dosOnly);
    }
}

const outcomes = [];
const selections = Case === 'all' ? Object.keys(table).flatMap(name =>
    name.startsWith('tsr-') ? [[name, '0'], [name, '1']] : [[name, '0']]) : [[Case, DosOnly]];
async function runSelection(session, names, dosOnly) {
    const labels = names.map(name => dosOnly === '1' ? name + '-dosonly' : name);
    const out = Case === 'all' ? path.join(root, names.length > 1 ? 'clients' : labels[0]) : root;
    if (out !== root) fs.mkdirSync(out);
    try {
        await run(session, names, out, dosOnly);
        for (const label of labels) outcomes.push({ case: label, result: 'pass' });
    } catch (error) {
        for (const label of labels) outcomes.push({ case: label, result: 'fail', error: error.message });
        console.error('FAIL ' + labels.join(', ') + ' ' + error.message);
    }
    writeJson(path.join(root, 'results.json'), outcomes);
}

// TSRs retain resident state. Allocation recovery must measure a fresh DOSX.
const clients = [], isolated = [], dosOnly = [];
for (const [name, mode] of selections) {
    if (mode === '1') dosOnly.push(name);
    else if (name === 'descriptor-lifetime') clients.unshift(name);
    else if (name.startsWith('tsr-') || name === 'task-cleanup') isolated.push(name);
    else if (name !== 'ems-call') clients.push(name);
}
if (clients.length || isolated.length) await withDosProbeSession(runtime, observer, async session => {
    if (clients.length) await runSelection(session, clients, '0');
    for (const name of isolated) await runSelection(session, [name], '0');
});
if (dosOnly.length) await withDosProbeSession(runtime, observer, async (session, binary) => {
    fs.appendFileSync(path.join(binary, 'CONFIG.NT'), '\r\nDOSONLY\r\n', 'ascii');
    for (const name of dosOnly) await runSelection(session, [name], '1');
});
if (Case === 'all' || Case === 'ems-call')
    await withDosProbeSession(runtime, observer, session => runSelection(session, ['ems-call'], '0'));
assert.deepEqual(outcomes.map(row => row.case).sort(),
    selections.map(([name, mode]) => mode === '1' ? name + '-dosonly' : name).sort(), 'Memory profile coverage changed');
if (outcomes.some(row => row.result === 'fail')) process.exitCode = 1;
