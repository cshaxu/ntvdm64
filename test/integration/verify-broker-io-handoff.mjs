import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, runOwned, writeJson } from '../support/fixture-process.mjs';
import { packageBinaryRoot, requirePrivateDesktop, withReadOnlyRuntime } from './observation/runtime-package.mjs';

const { RuntimeRoot, Observer, ReportPrefix, Case = 'nested-window', NativeMachine = 'I386',
    WindowOwnedConsole = '0', GuestPath } = fixtureOptions(['RuntimeRoot', 'Observer', 'ReportPrefix'],
    ['Case', 'NativeMachine', 'WindowOwnedConsole', 'GuestPath']);
assert(['native', 'native-native-dos', 'nested-console', 'nested-window'].includes(Case), 'Unknown broker handoff case');
assert(['I386', 'AMD64'].includes(NativeMachine), 'Unknown CMD machine');
assert(/^[01]$/.test(WindowOwnedConsole), 'Expected --window-owned-console 0 or 1');
const window = Case === 'nested-window';
const ownedConsole = window && WindowOwnedConsole === '1';
const runtime = fs.realpathSync(RuntimeRoot);
const observer = fs.realpathSync(Observer);
const prefix = buildOwnedPath(ReportPrefix);
const report = prefix + '.observer';
assert(!fs.readdirSync(path.dirname(prefix)).some(name => name === path.basename(prefix) ||
    name.startsWith(path.basename(prefix) + '.')), 'Use a fresh report prefix');
const sourceBinary = packageBinaryRoot(runtime);
function machine(file) {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.toString('ascii', 0, 2), 'MZ');
    const offset = bytes.readUInt32LE(60);
    assert.equal(bytes.readUInt32LE(offset), 0x4550, 'Expected PE image: ' + file);
    return bytes.readUInt16LE(offset + 4);
}
const amd64 = NativeMachine === 'AMD64';
let cmd = path.join(process.env.WINDIR, amd64 ? 'System32/cmd.exe' : 'SysWOW64/cmd.exe');
assert.equal(machine(cmd), amd64 ? 0x8664 : 0x14c);
if (window) assert.equal(machine(observer), machine(path.join(sourceBinary, 'ntcon.exe')), 'Observer and NTCON width mismatch');
if (amd64 && machine(path.join(sourceBinary, 'run16.exe')) === 0x14c) cmd = path.join(process.env.WINDIR, 'Sysnative/cmd.exe');
const names = ['run16.exe', 'ntsrv.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntcon.exe', 'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL',
    ...['nthook32.dll', 'nthook64.dll'].filter(name => fs.existsSync(path.join(sourceBinary, name)))];
const identity = names.map(name => ({ name, sha256: hashFile(path.join(sourceBinary, name)) }));
writeJson(prefix + '.package.json', identity);
if (!ownedConsole) requirePrivateDesktop(observer, prefix + '.environment.txt');

await withReadOnlyRuntime(runtime, observer, async (stage, binary) => {
    const launcher = path.join(binary, 'run16.exe');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
        !/^MVDM_OBSERVER_/i.test(key) && !(GuestPath && /^path$/i.test(key))));
    Object.assign(env, { MVDM_OBSERVER_SHORT_HISTORY: '1', MVDM_OBSERVER_MILESTONE_INPUT: '1',
        MVDM_OBSERVER_OWN_JOB: '1', NTVDM_BOOTSTRAP_TRACE: prefix + '.bootstrap.txt',
        NTVWM_GEOMETRY_ERROR_LOG: prefix + '.native-errors.txt' });
    if (GuestPath) env.PATH = GuestPath;
    if (ownedConsole) {
        env.MVDM_OBSERVER_CAF_OWNED_CONSOLE = '1';
        env.MVDM_OBSERVER_CAF_OUTER_COMMAND = '"' + launcher + '"';
    } else env.MVDM_OBSERVER_PRIVATE_DESKTOP = '1';
    if (window) env.MVDM_OBSERVER_WINDOW_INPUT = '1';
    const child = '.\\run16.exe --id=4294967295 .\\COMMAND.COM';
    const input = Case === 'native' ? 'exit /b 23\r' : [
        Case === 'native-native-dos' ? '.\\run16.exe cmd /d /c .\\run16.exe COMMAND.COM' : child, 'ver', 'mem', 'exit', 'echo S6-PARENT-RETURN', 'exit /b 23', ''
    ].join('\r');
    const args = [launcher, binary, report, cmd, '/d', '--observe-console-input-text', input,
        '--observe-console-line-delay-ms', '1800', '--observation-timeout-ms', '40000'];
    writeJson(prefix + '.launch.json', { stage, binary, observer, nativeMachine: NativeMachine, case: Case, input, ownedConsole });
    const result = await runOwned(observer, args, { cwd: binary, env, timeout: 55000,
        stdout: prefix + '.observer-stdout.txt', stderr: prefix + '.observer-stderr.txt' });
    fs.writeFileSync(prefix + '.observer-exit.txt', String(result.exit));
    assert.equal(result.exit, 0, 'Handoff observer failed: ' + report);
    const receipt = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    for (const witness of ['result=exited', 'exit=0x00000017', 'scripted-console-input=delivered']) {
        assert(receipt.includes(witness), 'Missing receipt: ' + witness);
    }
    const screen = fs.readFileSync(report + '.console.txt', 'utf8');
    assert.match(screen, /exit \/b 23/i);
    if (Case !== 'native') {
        assert.match(fs.readFileSync(report + '.line-01.console.txt', 'utf8'), /Microsoft\(R\) Windows (?:NT )?DOS/i);
        assert.match(fs.readFileSync(report + '.line-03.console.txt', 'utf8'), /bytes total conventional memory/i);
        assert.match(screen, /^\[\d+\] S6-PARENT-RETURN\r?$/m);
    }
    if (window) {
        const caf = fs.readFileSync(report + '.caf.txt', 'utf8');
        assert.match(caf, /caf-visible-window=1/);
        assert.match(caf, /^result=pass stage=verify-owner error=0\r?$/m);
    }
    for (const { name, sha256 } of identity) {
        for (const dir of [binary, sourceBinary]) assert.equal(hashFile(path.join(dir, name)), sha256);
    }
    writeJson(prefix + '.result.json', { case: Case, nativeMachine: NativeMachine, ownedConsole,
        exit: 23, windowOwnerVerified: window, dosAndMem: Case !== 'native' });
});
console.log('PASS broker I/O ' + Case + ' ' + NativeMachine + ', direct exit 23');
