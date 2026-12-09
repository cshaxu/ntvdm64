import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { RuntimeRoot, Observer, BuildRoot, Case, DosOnly = '0' } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'BuildRoot', 'Case'], ['DosOnly']);
const observer = fs.realpathSync(Observer);
const runtime = fs.realpathSync(RuntimeRoot);
const cache = path.join(repo, 'build/.ninja/fixtures-x86');
const probes = path.join(cache, 'guest-probes/memory-transition');
const sources = path.join(repo, 'test/integration/observation');
const int32 = ['S38_INT32_RETURN_OK', 'S38_FAULT32_RETURN_NEGATIVE_OK', 'S38_HARDWARE_IRQ_RETURN_OK'];
const desc32 = ['S38_DESCRIPTOR_CLIENT32_OK', 'S38_DESCRIPTOR_REJECTION_PRESERVATION_OK'];
const tsrMarkers = ['S38_TSR_PARENT_RETURN_OK', 'S38_TSR_FOLLOWING_DPMI_CLIENTS_OK',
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
    copy(template, probe);
    if (tsr) {
        copy(path.join(probes, name.replace('-resident', '-check') + '.COM'), 'D38R.COM');
        copy(path.join(probes, 'descriptor32.COM'), 'D38I.COM');
        sourceInputs.push(path.join(sources, 'dpmi_tsr_resident.asm'), path.join(sources, 'dpmi_descriptor_contract.asm'));
    }
    if (lifetime || tsr) {
        probe = 'S6PROBE.BAT';
        const source = path.join(repo, 'test/integration/dpmi', tsr ? 'dpmi_tsr_lifetime.bat' : 'dpmi_pm_lifetime.bat');
        const batch = path.join(out, probe);
        fs.writeFileSync(batch, fs.readFileSync(source, 'ascii').replace(/\r?\n/g, '\r\n'), 'ascii');
        files.push(batch);
        sourceInputs.push(source);
    }
    if (name === 'task-cleanup') {
        files.push(...['D36N.COM', 'D36L.COM'].map(child => path.join(probes, child)));
        sourceInputs.push(path.join(sources, 'dpmi_suballoc.asm'));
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

async function run(name, out) {
    const [source, definitions, markers] = table[name];
    const tsr = name.startsWith('tsr-');
    const status = DosOnly === '1' ? 0 : 0x0300;
    const expected = tsr ? [...markers, 'S38_TSR_RETURN_STATUS_' + status + '_OK'] : markers;
    const { files, sourceInputs, probe } = prepareInputs(name, out, source, tsr);
    await withPhysicalRuntimeStage(runtime, observer, async (stage, binary) => {
        saveRuntimeManifest(stage, path.join(out, 'stage-manifest.json'));
        if (tsr && DosOnly === '1') fs.appendFileSync(path.join(binary, 'CONFIG.NT'), '\r\nDOSONLY\r\n', 'ascii');
        const image = path.join(stage, 'tests', probe);
        const product = ['run16.exe', 'ntsrv.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntcon.exe', 'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL']
            .map(name => path.join(binary, name));
        const hashes = product.map(hashFile);
        writeJson(path.join(out, 'package.json'), product.map((file, index) => ({ file, sha256: hashes[index] })));
        writeJson(path.join(out, 'guest-identity.json'), [...sourceInputs, ...files, image, observer,
            path.join(binary, 'DOSX.EXE'), path.join(binary, 'HIMEM.SYS')].map(file => ({ file, sha256: hashFile(file) })));
        if (name === 'ems-call') await prepareEms(out, stage, binary);
        const report = path.join(out, 'guest.txt');
        const args = [path.join(binary, 'run16.exe'), stage, report, '--wait', name === 'ems-call' ? 'E30.PIF' : 'COMMAND.COM'];
        if (tsr) args.push('--observe-console-input-text', 'tests\\' + probe + ' ' + status + ' ' + (status + 1) + '\rexit\rexit\r');
        else if (name !== 'ems-call') args.push('/c', image);
        args.push('--observation-timeout-ms', '25000');
        const env = { ...baseEnv, PATH: binary + ';' + baseEnv.PATH, TEMP: stage, TMP: stage,
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' };
        const result = await runOwned(observer, args, { env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 35000 });
        writeJson(path.join(out, 'observer-process.json'), result);
        const text = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && text.includes('result=exited') && text.includes('exit=0x00000000'), 'Guest did not exit naturally');
        if (tsr) assert(text.includes('scripted-console-input=delivered'), 'TSR batch and parent exit input not delivered');
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        for (const marker of expected) {
            const count = screen.split(marker).length - 1;
            assert(count > 0, 'Missing guest marker: ' + marker);
            if (name === 'descriptor-lifetime') assert.equal(count, 5, 'Incorrect marker count: ' + marker);
            if (tsr && marker.startsWith('S38_DESCRIPTOR_')) assert.equal(count, 2, 'Expected two following clients: ' + marker);
        }
        if (name === 'descriptor-lifetime') assert.match(screen, /S38_PM_FIVE_CLIENTS_OK/);
        assert.doesNotMatch(screen, /S38_FAIL|S36_DPMI_FAIL|S36_DPMI_TASK_EXIT_FAIL|T430_EMS_CALL_RETURN_FAIL|S35_XMS_FAIL/);
        assert.deepEqual(product.map(hashFile), hashes, 'Product changed during the test');
    }, { testFiles: files, freshPackageIdentity: true, retireOwnedUsers: true });
    const result = { case: name, result: 'PASS', markers: expected, exit: 0, definitions: definitions.map(def => '-D' + def),
        dosOnly: Number(DosOnly), tsrStatus: tsr ? status : null };
    writeJson(path.join(out, 'result.json'), result);
    console.log('PASS actual DOS guest ' + name + ' DOSONLY=' + DosOnly);
}

const outcomes = [];
for (const name of Case === 'all' ? Object.keys(table) : [Case]) {
    const out = Case === 'all' ? path.join(root, name) : root;
    if (out !== root) fs.mkdirSync(out);
    try {
        await run(name, out);
        outcomes.push({ case: name, result: 'pass' });
    } catch (error) {
        outcomes.push({ case: name, result: 'fail', error: error.message });
        console.error('FAIL ' + name + ' ' + error.message);
    }
    writeJson(path.join(root, 'results.json'), outcomes);
}
if (outcomes.some(row => row.result === 'fail')) process.exitCode = 1;
