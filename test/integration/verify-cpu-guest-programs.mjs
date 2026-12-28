import { observerJob } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { prepareProbeBatch, probeScreens } from './dos/probe-batch.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const profiles = {
    Transfer: ['ccpu_transfer_probe.asm', ['CCPU NOT XCHG LEA PASS checks=3276800'], 'CCPU TRANSFER FAIL phase=1'],
    Alu: ['ccpu_alu_probe.asm', ['CCPU ALU PASS phases=48 records=1086848 instructions=3260544'], 'CCPU ALU FAIL phase=01 form=01 index=0000 reason=V'],
    SignFlags: ['ccpu_sign_flag_probe.asm', ['CCPU SIGN PASS cases=524288', 'CCPU CDQ BOUNDARIES PASS cases=8',
        'CCPU FLAGS PASS cases=114688', 'CCPU SIGN FLAGS REVERSE COPY PASS'], 'CCPU SIGN FLAGS FAIL phase=A'],
    Control: ['ccpu_control_probe.asm', ['CCPU CONTROL PASS', 'NOP32 CLI32 CLTS4 WAIT4 IDT16', 'DIVFAULT6 JCXZ4 STRFAULT1 RSRVD5'],
        'CCPU CONTROL FAIL phase=A'],
    BitMemory: ['ccpu_bit_memory_probe.asm', ['BITMEM POSITIVE PASS', 'BITMEM NEGATIVE PASS']],
    BiosDispatch: ['bios_dispatch_probe.asm', ['BIOS DISPATCH PASS cases=836', 'CONTROL768 ILLEGAL64 EMSBAD4'], 'BIOS DISPATCH FAIL phase=C'],
    DummyInt: ['bios_dispatch_probe.asm', ['DUMMY INT PASS cases=16'], 'DUMMY INT FAIL phase=D'],
    SystemDevices: ['system_capability.asm', ['S24_TIMER_OK', 'S24_CMOS_OK', 'S24_RTC_PERIODIC_OK', 'S24_PIC_OK',
        'S24_DMA_PORT_OK', 'S24_ROM_READ_OK', 'S24_SYSTEM_OK'], 'S24_CMOS_FAIL'],
    DiskReset: ['disks_capability.asm', ['S28_INT13_RESET_OK S28_DISKS_OK'], 'S28_INT13_RESET_FAIL'],
    VideoInvalid: ['bios_dispatch_probe.asm', ['VIDEO INVALID PASS cases=1812', 'GENERIC908 EGA904'], 'VIDEO INVALID FAIL phase=V'],
    SlaveBios: ['slave_bios_vector_probe.asm', ['SLAVE BIOS ORIGINAL VECTOR BOP IRET PASS 5']],
    RtcEntry: ['rtc_entry_probe.asm', ['RTC AUDIT MUTABLE INT12 BDA PASS', 'RTC ASYNC WAIT COMPLETE 976 FLAG PRESERVED',
        'RTC CANCEL NO COMPLETION PASS', 'RTC SYNC WAIT COMPLETE PASS']],
    RtcAlarm: ['rtc_alarm_probe.asm', ['RTC ALARM INT4A ONCE RETURN EOI RESTORE PASS']],
    Mapping: ['ems_mapping_probe.asm', ['EMS MAP SWITCH ALIAS UNMAP MOVE EXCHANGE WINDOW FREE PASS']],
    CallReturn: ['ems_call_return_probe.asm', ['T430_EMS_CALL_RETURN_STACK_MAP_OK']]
};
const negativeForbidden = {
    SignFlags: 'CCPU SIGN FLAGS REVERSE COPY PASS', BiosDispatch: 'BIOS DISPATCH PASS',
    DummyInt: 'DUMMY INT PASS', SystemDevices: 'S24_SYSTEM_OK', DiskReset: 'S28_DISKS_OK', VideoInvalid: 'VIDEO INVALID PASS'
};

const options = fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['Workload', 'NegativeOracle', 'Oracle']);
const { PackageRoot, Observer, BuildRoot, Workload = 'SignFlags', NegativeOracle = '0', Oracle } = options;
assert(/^[01]$/.test(NegativeOracle), 'Expected --negative-oracle 0 or 1');
const selected = Object.keys(profiles).find(name => name.toLowerCase() === Workload.toLowerCase());
const all = Workload.toLowerCase() === 'all';
assert(all || selected, 'Unknown guest workload: ' + Workload);
assert(all ? NegativeOracle === '0' : NegativeOracle === '0' || profiles[selected][2], 'Unsupported negative workload');
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const observer = fs.realpathSync(Observer);
const runner = fileURLToPath(import.meta.url);
const sourceDir = path.join(repo, 'test/integration/observation');
const native = path.join(repo, 'build/.ninja/fixtures-x86');
const pifPreparation = path.join(repo, 'test/integration/setup/prepare-memory-pif.cmd');
const environmentExe = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
async function prepare(architecture, target) {
    const result = await buildFixture([architecture, target], {
        stdout: path.join(out, target + '.stdout.txt'), stderr: path.join(out, target + '.stderr.txt')
    });
    writeJson(path.join(out, target + '.process.json'), result);
    assert.equal(result.exit, 0, target + ' build failed');
}

function csv(file, headings, rows) {
    const quote = value => '"' + String(value).replaceAll('"', '""') + '"';
    fs.writeFileSync(file, [headings, ...rows].map(row => row.map(quote).join(',')).join('\r\n') + '\r\n', { flag: 'wx' });
}
function snapshot(files) {
    return files.map(file => ['SHA256', hashFile(file), file]);
}
function saveHashes(root, name, rows) {
    csv(path.join(root, name + '.csv'), ['Algorithm', 'Hash', 'Path'], rows);
}
function unchanged(rows, message) {
    for (const [, hash, file] of rows) assert.equal(hashFile(file), hash, message + ': ' + file);
}
async function runTool(root, name, image, args, timeout, env) {
    const result = await runOwned(image, args, { cwd: root, stdout: path.join(root, name + '.stdout.txt'),
        stderr: path.join(root, name + '.stderr.txt'), timeout, env,
        windowsVerbatimArguments: image === (process.env.ComSpec || 'cmd.exe') });
    writeJson(path.join(root, name + '.process.json'), { ...result, image, arguments: args, timeout });
    fs.writeFileSync(path.join(root, name + '.exit.txt'), result.exit + '\n');
    assert.equal(result.exit, 0, name + ' failed');
}
function cmd(root, name, script, args, timeout) {
    return runTool(root, name, process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(script, args)], timeout);
}

async function aluData(root, oracle) {
    const data = path.join(root, 'data');
    fs.mkdirSync(data);
    await runTool(root, 'oracle', oracle, [data], 120000);
    const files = [];
    for (const stem of ['ADD', 'ADC0_', 'ADC1_', 'AND', 'CMP', 'DEC0_', 'DEC1_', 'INC0_', 'INC1_', 'NEG',
        'OR', 'SBB0_', 'SBB1_', 'SUB', 'TEST', 'XOR']) {
        for (const width of [8, 16, 32]) {
            const file = path.join(data, stem + width + '.BIN');
            assert.equal(fs.statSync(file).size, width === 8 ? 917504 : 16744, 'Wrong oracle record size: ' + file);
            files.push(file);
        }
    }
    assert.equal(fs.readdirSync(data).length, 48, 'Unexpected oracle file set');
    return snapshot(files);
}

function prepareCase([workload, negative], { oracle, aluInputs, tests }, common) {
    const root = all ? path.join(out, workload + (negative ? '-negative' : '')) : out;
    if (all) fs.mkdirSync(root);
    const [source, markers, failMarker] = profiles[workload];
    const alu = workload === 'Alu';
    const data = alu ? [...aluInputs] : [];
    if (alu && negative) {
        const file = path.join(root, 'ADD8.BIN');
        const bytes = fs.readFileSync(data[0][2]);
        bytes[8] ^= 1;
        fs.writeFileSync(file, bytes, { flag: 'wx' });
        [data[0]] = snapshot([file]);
    }
    if (alu) saveHashes(root, 'oracle-data-inputs', data);
    const variant = workload + (negative && !alu ? '-negative' : '');
    const input = { SystemDevices: 'system/SYSTST.COM', DiskReset: 'disks/D28.COM' }[variant]
        ?? 'cpu-integration/' + variant + '.COM';
    const program = path.join(root, 'EMSPROBE.COM');
    fs.copyFileSync(path.join(native, 'guest-probes', input), program);
    const inputs = snapshot([path.join(sourceDir, source), program, ...(alu ? [oracle] : [])]);
    saveHashes(root, 'inputs', [...common, ...inputs]);
    // Only ADD8 differs between the negative and positive batches.
    if (alu) fs.copyFileSync(data[0][2], path.join(tests, 'ADD8.BIN'), fs.constants.COPYFILE_EXCL);
    return { root, workload, negative, file: program, exit: Number(negative), alu, data, inputs, markers, failMarker };
}

async function runGroup(group, context) {
    const { profile, tests, binary, env } = context;
    const common = snapshot([runner, observer, environmentExe, path.join(sourceDir, 'logon-environment.mjs')]);
    // The profile already tracks the preparation script through every launch.
    const sharedInputs = [...common, profile.find(([, , file]) => file === pifPreparation)];
    const cases = group.map(item => prepareCase(item, context, sharedInputs));
    const single = cases.length === 1;
    const { root, exit } = cases[0];
    const alu = cases.find(item => item.alu);
    const target = path.join(tests, 'E30.COM');
    if (single) fs.copyFileSync(cases[0].file, target, fs.constants.COPYFILE_EXCL);
    const files = single ? [target] : prepareProbeBatch(tests, 'E30.COM', cases);
    const hashes = [...profile, ...snapshot(files)];
    saveHashes(root, 'profile-inputs', hashes);
    const report = path.join(root, 'observer.txt');
    await runTool(root, 'observer', observer, [path.join(binary, 'run16.exe'), tests, report, '--wait',
        path.join(tests, 'E30.PIF'), '--observation-timeout-ms', alu ? '120000' : '45000'], alu ? 130000 : 55000, env);
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    const screen = fs.readFileSync(report + '.console.txt', 'utf8').toLowerCase();
    assert(status.includes('result=exited') && status.includes('exit=0x0000000' + (single ? exit : 0)),
        'Guest did not exit with expected status: ' + report);
    const outputs = single ? [screen] : probeScreens(screen, cases.length);
    unchanged(hashes, 'Memory profile or guest changed');
    unchanged(common, 'Shared CPU probe inputs changed');
    cases.forEach((item, i) => verify(item, outputs[i]));
    for (const file of files) fs.unlinkSync(file);
    if (alu) {
        const staged = path.join(tests, 'ADD8.BIN');
        assert.equal(hashFile(staged), alu.data[0][1], 'Staged ADD8 oracle changed');
        fs.unlinkSync(staged);
    }
}

function verify({ workload, negative, failMarker, markers, data, inputs, root }, text) {
    const failures = text.match(/(?:^|[ _])fail\b/g) ?? [];
    assert.equal(failures.length, Number(negative), 'Unexpected failure count: ' + workload);
    if (negative) {
        assert(text.includes(failMarker.toLowerCase()), 'Wrong reference was not rejected: ' + workload);
        assert(!text.includes((negativeForbidden[workload] ?? markers[0]).toLowerCase()), 'Unexpected success marker: ' + workload);
    } else {
        for (const marker of markers) assert.equal(text.split(marker.toLowerCase()).length - 1, 1,
            workload + ': expected one guest marker: ' + marker);
    }
    unchanged(data, 'Oracle data changed during guest execution');
    unchanged(inputs, 'Probe inputs changed');
    const message = 'PASS ' + workload + (negative ? ' wrong reference rejected, guest exit 1' : ' workload markers and guest exit 0');
    fs.writeFileSync(path.join(root, 'result.txt'), message + '\n');
    console.log(message);
}

try {
    await runTool(out, 'token-context', path.join(process.env.SystemRoot, 'System32/whoami.exe'), ['/groups', '/fo', 'csv'], 15000);
    const label = fs.readFileSync(path.join(out, 'token-context.stdout.txt'), 'utf8').match(/S-1-16-\d+/)?.[0];
    assert.equal(label, 'S-1-16-8192', 'Expected desktop-capable medium token');
    writeJson(path.join(out, 'runner-context.json'), { parent_pid: process.pid, host_path: process.execPath,
        integrity_sid: label, token_class: 'medium', script_sha256: hashFile(runner), private_desktop: true });
    await prepare('x86', 'cpu-guest-probes');
    await prepare('x64', 'logon-environment');
    let oracle = Oracle ? fs.realpathSync(Oracle) : undefined;
    if ((all || selected === 'Alu') && !oracle) {
        await prepare('x86', 'ccpu-alu-oracle');
        oracle = path.join(native, 'ccpu-alu-oracle.exe');
    }
    const cases = all ? Object.entries(profiles).flatMap(([name, profile]) =>
        profile[2] ? [[name, false], [name, true]] : [[name, false]]) : [[selected, NegativeOracle === '1']];
    const aluInputs = all || selected === 'Alu' ? await aluData(out, oracle) : [];
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        fs.mkdirSync(tests, { recursive: true });
        await cmd(out, 'pif-profile', pifPreparation, [tests, '--close-on-exit'], 30000);
        const profile = snapshot([path.join(sourceDir, 'fixtures/memory-profile.pif'),
            pifPreparation, ...['E30.PIF', 'E30.NT', 'E30AUTO.NT'].map(name => path.join(tests, name))]);
        const runtimeNames = new Set(['run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe',
            'wow32.dll','vdmredir.dll','nthook32.dll','nthook64.dll','command.com', 'dosx.exe']);
        saveHashes(out, 'runtime-inputs', snapshot(fs.readdirSync(binary).filter(name => runtimeNames.has(name.toLowerCase()))
            .map(name => path.join(binary, name))));
        const env = await logonEnvironmentVariables(environmentExe, path.join(out, 'environment-process.json'));
        Object.assign(env, { TEMP: stage, TMP: stage, TMPDIR: stage, ...observerJob });
        csv(path.join(out, 'environment-shape.csv'), ['name', 'characters'],
            Object.entries(env).map(([name, value]) => [name, name.length + value.length + 2]));
        const context = { oracle, aluInputs, tests, profile, binary, env };
        const shared = aluInputs.slice(1).map(([algorithm, hash, file]) => {
            const copy = path.join(tests, path.basename(file));
            fs.copyFileSync(file, copy, fs.constants.COPYFILE_EXCL);
            return [algorithm, hash, copy];
        });
        // The ALU summary fits alongside the other CPU receipts. Its negative
        // batch uses a different ADD8.BIN. RTC entry leaves the BIOS busy flag set.
        const groups = all ? [
            cases.filter(([, negative]) => negative),
            cases.filter(([name, negative]) => !negative && ['Transfer', 'Alu', 'SignFlags', 'Control', 'BitMemory',
                'BiosDispatch', 'DummyInt', 'VideoInvalid'].includes(name)),
            ['SlaveBios', 'Mapping', 'CallReturn', 'DiskReset', 'SystemDevices', 'RtcAlarm', 'RtcEntry']
                .map(name => [name, false])
        ] : [cases];
        assert.deepEqual(groups.flat().sort(), [...cases].sort(), 'Workload coverage changed');
        for (const group of groups) {
            await runGroup(group, context);
            if (group.some(([name]) => name === 'Alu')) unchanged(shared, 'Staged oracle changed');
        }
    });
    writeJson(path.join(out, 'suite.json'), { passed: cases.map(([workload, negative]) => ({ workload, negative })) });
    fs.writeFileSync(path.join(out, 'exit.txt'), '0\n');
} catch (error) {
    fs.writeFileSync(path.join(out, 'failure.txt'), (error.stack ?? String(error)) + '\n');
    fs.writeFileSync(path.join(out, 'exit.txt'), '1\n');
    throw error;
}
