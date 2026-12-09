import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const options = fixtureOptions(['BuildRoot'], ['RuntimeRoot', 'Observer', 'Case', 'FixturePath',
    'ExpectedTraceCsv', 'NoShadow', 'GuestArguments']);
const { BuildRoot, RuntimeRoot = 'O:\\winnt', Observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'),
    Case = 'CpuEnv', FixturePath, ExpectedTraceCsv, NoShadow = '0', GuestArguments = '["MEM.EXE"]' } = options;
const named = {
    BootDriveAbsent: 'BOOTDRIVE-ABSENT',
    BootDriveMalformed: 'BOOTDRIVE-MALFORMED',
    BootDriveValid: 'BOOTDRIVE',
    CpuEnvMalformed: 'CPUENV-MALFORMED',
    WowSizeValid: 'WOW-CONFIG',
    WowSizeMalformed: 'WOW-CONFIG-MALFORMED'
};
const special = ['Keyboard', 'all'];
assert(['CpuEnv', ...special, ...Object.keys(named)].includes(Case), 'Unknown shadow case');
assert(/^[01]$/.test(NoShadow), 'NoShadow requires 0 or 1');
assert(Case === 'CpuEnv' || (NoShadow === '0' && !['FixturePath', 'ExpectedTraceCsv'].some(key => Object.hasOwn(options, key))),
    'Custom registry fixture options only apply to CpuEnv');
const guestArgs = JSON.parse(GuestArguments);
assert(Array.isArray(guestArgs) && guestArgs.length && guestArgs.every(arg => typeof arg === 'string'), 'GuestArguments requires a JSON argument array');

const observer = fs.realpathSync(Observer);
const runtime = fs.realpathSync(RuntimeRoot);
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const selected = Case === 'all' ? ['CpuEnv', ...Object.keys(named), 'Keyboard'] : [Case];
requirePrivateDesktop(observer, path.join(root, 'environment.txt'));
if (selected.includes('Keyboard')) {
    const build = await buildFixture(['x86', 'command-keyboard-shadow'], { stdout: path.join(root, 'keyboard-build.log') });
    assert.equal(build.exit, 0, 'Keyboard fixtures did not build');
}

function readTrace(name, trace) {
    const lines = fs.readFileSync(trace, 'utf8').trim().split(/\r?\n/);
    const expected = Object.hasOwn(named, name) ? 'LOAD_OK' :
        ExpectedTraceCsv ?? 'LOAD_OK,NT_OPEN_OK,NT_ENUM_OK,NT_ENUM_END,NT_CLOSE';
    for (const entry of expected.split(',').map(line => line.trim()).filter(Boolean)) {
        assert(lines.includes(entry), 'Original-reader trace lacks ' + entry);
    }
    const text = lines.join('\n');
    if (name === 'CpuEnvMalformed') {
        assert.match(text, /^NT_OPEN_SECTION:HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\Wow\\CpuEnv\nNT_ENUM_MALFORMED\nCLOSE\nNT_CLOSE$/m);
    } else if (name === 'WowSizeValid' || name === 'WowSizeMalformed') {
        const expected = name === 'WowSizeValid' ? 'QUERY_OK' : 'QUERY_MALFORMED';
        assert.match(text, new RegExp('^NT_OPEN_ABSENT\\n' + expected + '\\nCLOSE$', 'm'));
    } else if (name.startsWith('BootDrive')) {
        const query = /^((?:OPEN_SECTION|HOST_SNAPSHOT_OK):HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows\\CurrentVersion\\Setup)\n(QUERY_\w+)(?:\nQUERY_ABSENT_SECTION:HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows\\CurrentVersion\\Setup)?\nCLOSE$/im.exec(text)?.[2];
        const possible = {
            BootDriveAbsent: ['QUERY_HOST_OK', 'QUERY_ABSENT'], BootDriveMalformed: ['QUERY_MALFORMED'], BootDriveValid: ['QUERY_OK']
        };
        assert(possible[name].includes(query), 'Unexpected original Setup BootDir query: ' + query);
    }
}

async function observe(binary, out, args, env) {
    const report = path.join(out, 'observer.txt');
    const result = await runOwned(observer, [path.join(binary, 'run16.exe'), binary, report, ...args,
        '--observation-timeout-ms', '30000'], { cwd: binary, env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 40000 });
    writeJson(path.join(out, 'observer-process.json'), result);
    assert.equal(result.exit, 0, 'Guest observer failed');
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(status.includes('result=exited') && status.includes('exit=0x00000000'), 'MEM did not complete normally');
    const screen = fs.readFileSync(report + '.console.txt', 'utf8');
    assert.match(screen, /bytes total conventional mem/i);
    assert.doesNotMatch(screen, /Bad command or filename/i);
}

async function keyboard(stage, binary, out, env) {
    const tool = path.join(repo, 'test/integration/setup/prepare-keyboard-test.cmd');
    const prepared = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(tool, [stage, out])],
        { stdout: path.join(out, 'prepare.txt'), windowsVerbatimArguments: true, timeout: 20000 });
    assert.equal(prepared.exit, 0, 'CMD keyboard profile preparation failed');
    const pif = path.join(binary, 'KTEST/S45KEY.PIF');
    const report = path.join(out, 'pif.txt');
    const shown = await runOwned(path.join(repo, 'assets/release/PIF.EXE'), ['show', pif], { stdout: report, timeout: 10000 });
    assert.equal(shown.exit, 0, 'PIF reader failed');
    const fields = fs.readFileSync(report, 'utf8').toLowerCase().split(/\r?\n/);
    for (const field of ['W386.FLAGS=0x00001000', 'PROGRAM=' + path.join(binary, 'MEM.EXE'),
        'CONFIG=' + path.join(binary, 'config.nt'), 'AUTOEXEC=' + path.join(binary, 'autoexec.nt')]) {
        assert(fields.includes(field.toLowerCase()), 'Keyboard PIF field changed: ' + field);
    }
    await observe(binary, out, ['--wait', pif], env);
    // The Console layout query may take the original NoInstallkb16 path.
    // Verify the original keyboard reader's outcomes separately.
    const trace = path.join(out, 'reader.trace');
    const stdout = path.join(out, 'reader.txt');
    const reader = await runOwned(path.join(out, 'system32/s45-cmdkeyb-shadow-fixture.exe'), [], {
        stdout, env: { ...env, NTVDM_SHADOW_REGISTRY_TRACE: trace }, timeout: 15000
    });
    assert.equal(reader.exit, 0, 'Original keyboard reader failed');
    assert.match(fs.readFileSync(stdout, 'utf8'), /S45_CMDKEYB_DEFAULT_KDF_PACKAGE_AND_CAPACITY_OK/);
    const data = fs.readFileSync(trace, 'utf8');
    for (const marker of ['QUERY_OK', 'QUERY_MALFORMED', 'QUERY_ABSENT']) assert(data.includes(marker), 'Missing ' + marker);
}

async function verify(name, out) {
    await withPhysicalRuntimeStage(runtime, observer, async (stage, binary) => {
        saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
        const trace = path.join(out, 'registry.log');
        const env = { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1', NTVDM_SHADOW_REGISTRY_TRACE: trace };
        if (name === 'Keyboard') {
            env.PATH += ';' + process.env.SystemRoot;
            await keyboard(stage, binary, out, env);
            return;
        }
        const shadow = path.join(binary, 'NTVDM.REG');
        if (NoShadow === '1') {
            if (fs.existsSync(shadow)) fs.unlinkSync(shadow);
        } else {
            const fixture = FixturePath ?? path.join(repo, 'test/integration/shadow-readers/S45-' + (named[name] ?? 'CPUENV') + '-NTVDM.REG');
            fs.copyFileSync(fixture, shadow);
            assert.equal(hashFile(shadow), hashFile(fixture), 'Registry fixture differs after staging');
        }
        await observe(binary, out, guestArgs, env);
        readTrace(name, trace);
    }, { freshPackageIdentity: true, retireOwnedUsers: true });
}

const rows = [];
for (const name of selected) {
    const out = Case === 'all' ? path.join(root, name) : root;
    if (out !== root) fs.mkdirSync(out);
    try {
        await verify(name, out);
        rows.push({ case: name, result: 'pass' });
        console.log('PASS original shadow reader ' + name);
    } catch (error) {
        rows.push({ case: name, result: 'fail', error: error.message });
        console.error('FAIL original shadow reader ' + name + ': ' + error.message);
    }
    writeJson(path.join(root, 'results.json'), rows);
}
if (rows.some(row => row.result === 'fail')) process.exitCode = 1;
