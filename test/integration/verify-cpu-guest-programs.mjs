import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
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
const builder = path.join(repo, 'tools/build-fixtures.cmd');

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

async function aluData(root, oracle, negative) {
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
    if (negative) {
        const file = path.join(data, 'ADD8.BIN');
        const bytes = fs.readFileSync(file);
        bytes[8] ^= 1;
        fs.writeFileSync(file, bytes);
    }
    return snapshot(files);
}

async function runCase(root, workload, negative, oracle) {
    const [source, markers, failMarker] = profiles[workload];
    const alu = workload === 'Alu';
    const ems = ['Mapping', 'CallReturn'].includes(workload);
    const data = alu ? await aluData(root, oracle, negative) : [];
    if (alu) saveHashes(root, 'oracle-data-inputs', data);
    const variant = workload + (negative && !alu ? '-negative' : '');
    const input = { SystemDevices: 'system/SYSTST.COM', DiskReset: 'disks/D28.COM' }[variant]
        ?? 'cpu-integration/' + variant + '.COM';
    const program = path.join(root, 'EMSPROBE.COM');
    fs.copyFileSync(path.join(native, 'guest-probes', input), program);
    const inputs = snapshot([runner, path.join(sourceDir, source), program, observer, pifPreparation, environmentExe,
        path.join(sourceDir, 'logon-environment.mjs'), ...(alu ? [oracle] : [])]);
    saveHashes(root, 'inputs', inputs);
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        fs.mkdirSync(tests, { recursive: true });
        fs.copyFileSync(program, path.join(tests, 'E30.COM'));
        for (const [, , file] of data) fs.copyFileSync(file, path.join(tests, path.basename(file)));
        await cmd(root, 'pif-profile', pifPreparation, [tests, '--close-on-exit'], 30000);
        saveHashes(root, 'profile-inputs', snapshot([path.join(sourceDir, 'fixtures/memory-profile.pif'),
            pifPreparation, ...['E30.COM', 'E30.PIF', 'E30.NT', 'E30AUTO.NT'].map(name => path.join(tests, name))]));
        const runtimeNames = new Set(['run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe',
            'wow32.dll','vdmredir.dll','nthook32.dll','nthook64.dll','command.com', 'dosx.exe']);
        saveHashes(root, 'runtime-inputs', snapshot(fs.readdirSync(binary).filter(name => runtimeNames.has(name.toLowerCase()))
            .map(name => path.join(binary, name))));
        const env = await logonEnvironmentVariables(environmentExe, path.join(root, 'environment-process.json'));
        Object.assign(env, { TEMP: stage, TMP: stage, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
        csv(path.join(root, 'environment-shape.csv'), ['name', 'characters'],
            Object.entries(env).map(([name, value]) => [name, name.length + value.length + 2]));
        const report = path.join(root, 'observer.txt');
        await runTool(root, 'observer', observer, [path.join(binary, 'run16.exe'), tests, report, '--wait',
            path.join(tests, 'E30.PIF'), '--observation-timeout-ms', alu ? '120000' : '45000'], alu ? 130000 : 55000, env);
        const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(status.includes('result=exited') && status.includes('exit=0x0000000' + (negative ? '1' : '0')),
            'Guest did not exit with expected status: ' + workload);
        const text = fs.readFileSync(report + '.console.txt', 'utf8').toLowerCase();
        if (negative) {
            assert(text.includes(failMarker.toLowerCase()), 'Wrong reference was not rejected: ' + workload);
            assert(!text.includes((negativeForbidden[workload] ?? markers[0]).toLowerCase()), 'Unexpected success marker: ' + workload);
        } else {
            for (const marker of markers) assert(text.includes(marker.toLowerCase()), 'Missing guest marker: ' + marker);
        }
        unchanged(data, 'Oracle data changed during guest execution');
        unchanged(inputs, 'Probe inputs changed');
    }, { freshPackageIdentity: !ems });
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
    await cmd(out, 'probe-build', builder, ['x86', 'cpu-guest-probes'], 300000);
    await cmd(out, 'environment-build', builder, ['x64', 'logon-environment'], 300000);
    let oracle = Oracle ? fs.realpathSync(Oracle) : undefined;
    if ((all || selected === 'Alu') && !oracle) {
        await cmd(out, 'oracle-build', builder, ['x86', 'ccpu-alu-oracle'], 300000);
        oracle = path.join(native, 'ccpu-alu-oracle.exe');
    }
    const cases = all ? Object.entries(profiles).flatMap(([name, profile]) =>
        profile[2] ? [[name, false], [name, true]] : [[name, false]]) : [[selected, NegativeOracle === '1']];
    for (const [name, negative] of cases) {
        const root = all ? path.join(out, name + (negative ? '-negative' : '')) : out;
        if (all) fs.mkdirSync(root);
        await runCase(root, name, negative, oracle);
    }
    writeJson(path.join(out, 'suite.json'), { passed: cases.map(([workload, negative]) => ({ workload, negative })) });
    fs.writeFileSync(path.join(out, 'exit.txt'), '0\n');
} catch (error) {
    fs.writeFileSync(path.join(out, 'failure.txt'), (error.stack ?? String(error)) + '\n');
    fs.writeFileSync(path.join(out, 'exit.txt'), '1\n');
    throw error;
}
