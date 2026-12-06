import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';

const { BuildRoot, Version, AddonRoot } = fixtureOptions(['BuildRoot'], ['Version', 'AddonRoot']);
assert(!Version || ['30', '31'].includes(Version), 'Choose Windows 30 or 31');
const output = path.resolve(repo, BuildRoot);
// SETUP.PIF stores CONFIG.NT and AUTOEXEC.NT in fixed 64-byte OEM fields.
assert(path.join(output, '31/M/PATCH/TEMP/AUTOEXEC.NT').length < 63,
    'Use a short build root such as build/W3 for the PIF paths');
const root = freshEvidence('BuildRoot', ['--build-root', output]);
const release = fs.realpathSync(path.resolve(repo, AddonRoot ?? 'assets/release'));
const components = ['PIF.EXE', 'INI.EXE', 'INSIGNIA.386', 'NTVDM64.386', 'KRNLEXEC.SYS', 'SFTCON.SYS'];
const legacy = ['WINSTD.CMD', 'WIN386.CMD', 'WINSTD.PIF', 'WIN386.PIF'];
const ini = '[boot]\r\nmouse.drv=mouse.drv\r\n\r\n[386Enh]\r\ndevice=*vmd\r\n; unrelated comment\r\ndevice=other.386\r\n[other]\r\nkeep=value\r\n';
const normalize = text => text.replaceAll('\r\n', '\n');
const versions = [];
for (const version of Version ? [Version] : ['30', '31']) {
    const dir = path.join(root, version);
    const patch = path.join(dir, 'M', 'PATCH');
    const bin = path.join(dir, 'B');
    const install = path.join(dir, 'W');
    const dest = path.join(install, 'PATCH');
    const incomplete = path.join(dir, 'I');
    for (const folder of [patch, bin, dest, incomplete, path.join(install, 'SYSTEM')]) {
        fs.mkdirSync(folder, { recursive: true });
    }
    for (const name of ['SETUP.CMD', 'WIN.CMD']) {
        fs.copyFileSync(path.join(repo, 'tools/win' + version + '-setup', name), path.join(patch, name));
    }
    fs.copyFileSync(path.join(repo, 'tools/common/drvcfg.cmd'), path.join(patch, 'DRVCFG.CMD'));
    for (const name of components) fs.copyFileSync(path.join(release, name), path.join(patch, name));
    const setup = path.join(patch, 'SETUP.CMD');
    const win = path.join(dest, 'WIN.CMD');
    const systemIni = path.join(install, 'SYSTEM.INI');
    const launches = path.join(bin, 'calls.txt');
    const temp = path.join(patch, 'TEMP');
    const env = { ...process.env, PATH: bin + ';' + process.env.PATH, TEMP: dir, TMP: dir, NTVDM_SETUP_TEST_NO_PAUSE: '1' };
    const results = [];

    function shim(exitCode) {
        fs.writeFileSync(path.join(bin, 'run16.cmd'), [
            '@echo off', 'if not "%TEMP%"=="%TMP%" exit /b 81',
            'if not exist "%TEMP%\\" exit /b 82', '>>"%~dp0calls.txt" echo %~1',
            '>>"%~dp0temp.txt" echo %TEMP%', 'exit /b ' + exitCode, ''
        ].join('\r\n'));
    }
    const count = () => fs.readFileSync(launches, 'utf8').trim().split(/\r?\n/).length;
    async function run(name, image, args = [], input = '', expected = 0) {
        const stdin = path.join(dir, name + '.in');
        const stdout = path.join(dir, name + '.out');
        fs.writeFileSync(stdin, input, { flag: 'wx' });
        const cmd = image.endsWith('.CMD');
        const result = await runOwned(cmd ? process.env.ComSpec || 'cmd.exe' : image,
            cmd ? ['/d', '/v:off', '/s', '/c', cmdLine(image, args)] : args,
            { cwd: dir, env, stdin, stdout, windowsVerbatimArguments: cmd, timeout: 30000 });
        const text = fs.readFileSync(stdout, 'utf8');
        assert.equal(result.exit, expected, name + ': ' + text);
        results.push({ name, exit: result.exit });
        return text;
    }
    const assertAbsent = (base, names) => {
        for (const name of names) assert(!fs.existsSync(path.join(base, name)), 'Unexpected artifact: ' + name);
    };
    assert.doesNotMatch(fs.readFileSync(setup, 'utf8'), /\bpowershell\b|\.ps1\b/i);
    shim(37);
    await run('setup-child-error', setup, [], '', 37);
    assert.equal(fs.readFileSync(launches, 'utf8').trim(), path.join(temp, 'SETUP.PIF'));
    assertAbsent(patch, ['TEMP', 'SETUP.PIF', 'CONFIG.NT', 'AUTOEXEC.NT', 'WORK']);
    if (version === '31') {
        shim(0);
        assert.match(await run('setup-incomplete', setup, [], incomplete + '\r\n', 5),
            /Setup may have been cancelled or is incomplete/);
        assert.equal(fs.readFileSync(path.join(bin, 'temp.txt'), 'utf8').trim().split(/\r?\n/).at(-1), temp);
        assertAbsent(patch, ['TEMP']);
        assertAbsent(incomplete, ['PATCH']);
    }
    const known = ['WIN.COM', 'SYSTEM/DOSX.EXE', 'SYSTEM/KRNL386.EXE', 'SYSTEM/WIN386.EXE', 'SYSTEM/MOUSE.DRV', 'PROGMAN.INI'];
    const frozen = known.map(name => {
        const file = path.join(install, name);
        fs.writeFileSync(file, 'fixture ' + name);
        return [file, hashFile(file)];
    });
    fs.writeFileSync(systemIni, ini);
    for (const name of legacy) fs.writeFileSync(path.join(dest, name), 'obsolete generated launcher');
    shim(0);
    await run('setup-complete', setup, [], install + '\r\n');
    for (const name of components) assert.equal(hashFile(path.join(dest, name)), hashFile(path.join(patch, name)));
    assertAbsent(dest, ['WIN.PIF', ...legacy]);
    const settings = [[0, 0, 1], [0, 1, 0], [1, 0, 0], [1, 0, 1], [1, 1, 0], [0, 0, 0], [0, 0, 1]];
    if (version === '30') settings.push([0, 2, 0], [1, 2, 0]);
    for (const [index, [dos, mode, multitask]] of settings.entries()) {
        const tag = 'profile-' + index;
        const choices = [dos, mode, ...(mode === 0 ? [multitask] : [])].join('\r\n') + '\r\n';
        await run(tag, win, [], choices);
        assert.equal(fs.readFileSync(launches, 'utf8').trim().split(/\r?\n/).at(-1), path.join(dest, 'WIN.PIF'));
        const pif = await run(tag + '-pif', path.join(dest, 'PIF.EXE'), ['show', path.join(dest, 'WIN.PIF')]);
        const expected = ['PROGRAM=' + install + '\\WIN.COM', 'DIRECTORY=' + install,
            'ARGUMENTS=' + ['/3', '/S', '/R'][mode], 'CONFIG=' + dest + '\\CONFIG.NT', 'AUTOEXEC=' + dest + '\\AUTOEXEC.NT',
            'STANDARD.CLOSE_ON_EXIT=YES', 'W386.MAX_XMS_KB=65535', 'W386.FLAGS=0x00001003', 'NT31.FLAGS=0x00000001'];
        const fields = pif.split(/\r?\n/);
        for (const field of expected) assert(fields.includes(field), 'Absent PIF field: ' + field);
        const auto = fs.readFileSync(path.join(dest, 'AUTOEXEC.NT'), 'utf8');
        for (const setting of ['TEMP=' + dest + '\\TEMP', 'TMP=' + dest + '\\TEMP',
            'PATH=' + install + ';' + install + '\\SYSTEM;%SystemRoot%\\system32']) {
            assert(auto.split(/\r?\n/).includes('SET ' + setting), 'Absent AUTOEXEC setting: ' + setting);
        }
        assert(fs.statSync(path.join(dest, 'TEMP')).isDirectory());
        assert.doesNotMatch(auto, /\bdosx(?:\.exe)?\s*$/im);
        const config = fs.readFileSync(path.join(dest, 'CONFIG.NT'), 'utf8').split(/\r?\n/);
        assert.equal(config.includes('dosonly'), dos === 1);
        const krnl = config.indexOf('device=' + dest + '\\KRNLEXEC.SYS');
        assert(krnl >= 0 && krnl < config.indexOf('device=' + dest + '\\SFTCON.SYS'), 'Wrong DOS driver order');
        const actual = normalize(fs.readFileSync(systemIni, 'utf8'));
        for (const [name, enabled] of [['INSIGNIA.386', mode === 0], ['NTVDM64.386', mode === 0 && multitask === 0]]) {
            const matches = actual.split('\n').filter(line => line.includes(name));
            assert.deepEqual(matches, [(enabled ? '' : ';') + 'device=' + dest + '\\' + name]);
        }
        assert.equal(actual.replace(/^;?device=.*(?:INSIGNIA|NTVDM64)\.386\n/gim, ''), normalize(ini));
        assertAbsent(dest, ['WINCFG']);
    }
    shim(37);
    await run('launch-child-error', win, [], '1\r\n0\r\n', 37);
    shim(0);
    const launched = count();
    await run('invalid-choice', win, [], '9\r\n', 4);
    assert.equal(count(), launched);
    fs.writeFileSync(systemIni, '[boot]\r\nkeep=value\r\n');
    await run('invalid-ini', win, [], '1\r\n0\r\n', 5);
    assert.equal(count(), launched);
    for (const [file, hash] of frozen) assert.equal(hashFile(file), hash, 'Fixture guest changed: ' + file);
    assertAbsent(dest, [...legacy, 'MULTITASK.CMD', 'MULTITASK.HASH', 'MULTITASK.INI.NEW', 'MULTITASK.INI.BAK', 'WINCFG']);
    versions.push({ version, profiles: settings.length, results, preservedGuestInputs: frozen.length });
    console.log('PASS Windows ' + version + ' Setup runner and launch profile checks');
}
writeJson(path.join(root, 'result.json'), { versions, scope: 'Actual patch scripts and released utilities with stubbed run16' });
