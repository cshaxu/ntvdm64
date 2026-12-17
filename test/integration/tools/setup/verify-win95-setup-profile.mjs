import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../../support/fixture-process.mjs';
import { createSetupMedia, withShortSetupStage } from './win95-setup-fixture.mjs';
import { assertAbsent, normalizeIni, profileFixture, profileIni, readText } from './setup-profile-fixture.mjs';

const { BuildRoot, AddonRoot, PreviousRoot, GuestRoot } = fixtureOptions(['BuildRoot'], ['AddonRoot', 'PreviousRoot', 'GuestRoot']);
const evidence = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
await withShortSetupStage(async root => {
const output = root;
const install = path.join(output, 'W');
const patch = path.join(install, 'PATCH');
const guest = GuestRoot || install;
assert(/^[A-Z]:\\[^ \r\n%"]+$/i.test(guest) && path.join(patch, 'AUTOEXEC.NT').length < 63,
    'Use a short build root and a short absolute DOS guest path');
const release = fs.realpathSync(path.resolve(repo, AddonRoot ?? 'assets/release'));
const tool = path.join(repo, 'tools/win95-setup');
const bin = path.join(root, 'bin');
for (const dir of [bin, path.join(install, 'SYSTEM', 'IOSUBSYS'), path.join(install, 'Start Menu')]) {
    fs.mkdirSync(dir, { recursive: true });
}
const fixture = await createSetupMedia(root, root, release);
const setup = fixture.setup;
const { run, shim, count, launches, results } = profileFixture(root, bin, { PROMPT: '$P$G custom', PATH: bin + ';' + fixture.bin + ';' + process.env.PATH });
const systemIni = path.join(install, 'SYSTEM.INI');
const guestFiles = ['WIN.COM', 'COMMAND.COM', 'SYSTEM/VMM32.VXD', 'SYSTEM/KRNL386.EXE', 'SYSTEM/MOUSE.DRV', 'DOSPRMPT.PIF',
    'Start Menu/MS-DOS Prompt.PIF', 'SYSTEM/IOSUBSYS/RMM.PDR', 'SYSTEM/IOSUBSYS/RMM.PDR.BAK',
    'SYSTEM/VMM32.VXD.BAK', 'SYSTEM/MOUSE.DRV.BAK'];
const frozen = guestFiles.map(name => {
    const file = path.join(install, name);
    if (name !== 'WIN.COM') fs.writeFileSync(file, 'fixture ' + name);
    return file;
});
fs.writeFileSync(path.join(install, 'SYSTEM.CB'), '[intl]\r\nSystemLocale=00000804\r\nOEMCP=936\r\n');
fs.writeFileSync(systemIni, profileIni);
for (const name of ['WININIT.EXE', 'WININIT.INI']) fs.writeFileSync(path.join(install, name), 'fixture');
await run('install-missing-win', setup, [], install + '\r\n' + guest + '\r\n', 4);
assert.equal(readText(systemIni), profileIni);
assertAbsent(install, ['PATCH']);
fs.writeFileSync(frozen[0], 'fixture WIN.COM');
fs.unlinkSync(frozen[1]);
await run('install-missing-command', setup, [], install + '\r\n' + guest + '\r\n', 4);
assertAbsent(install, ['PATCH']);
const mediaTemp = path.join(fixture.patch, 'TEMP');
const profile = ['CONFIG.NT', 'AUTOEXEC.NT', 'SETUP.PIF'];
for (const file of profile) assert(fs.statSync(path.join(mediaTemp, file)).isFile());
fs.writeFileSync(path.join(mediaTemp, 'KEEP.TXT'), 'owner');
fs.writeFileSync(frozen[1], 'fixture COMMAND.COM');
const before = frozen.map(file => [file, hashFile(file)]);
fs.writeFileSync(systemIni, profileIni.replace('[386Enh]', '[386Enh]\r\ndevice=OLD\\PATCH\\NTVDM64.386\r\n;device=OLD\\PATCH\\MULTITSK.386'));
await run('install', setup, [], install + '\r\n' + guest + '\r\n');
assertAbsent(mediaTemp, [...profile, 'SETUPCFG']);
assert.equal(readText(path.join(mediaTemp, 'KEEP.TXT')), 'owner');
assertAbsent(install, [...profile, 'WIN.PIF']);
assert.equal(hashFile(path.join(patch, 'LOGO.SYS')), hashFile(path.join(fixture.patch, 'LOGO.SYS')), 'Original artwork not deployed');
for (const name of ['W9XFAT.SYS', 'W9XFAT.DLL']) fs.unlinkSync(path.join(patch, name));
assertAbsent(patch, ['MOUSE.REF', 'MOUSE.DRV']);
assert.equal(readText(path.join(patch, 'ROOT.DOS')).trim(), guest);
assertAbsent(patch, ['WIN.PIF']);

// A failed upgrade must not consume unrelated names or a previous driver.
const answers = install + '\r\n' + guest + '\r\n';
const collision = path.join(patch, 'RMMCMP95.386');
fs.writeFileSync(collision, 'unowned');
const unchanged = hashFile(systemIni);
await run('refuse-foreign', setup, [], answers, 4);
assert.equal(readText(collision), 'unowned');
assert.equal(hashFile(systemIni), unchanged);
await run('mixed-launch', path.join(patch, 'WIN.CMD'), [], '0\r\n', 2);
fs.unlinkSync(collision);
const pair = path.join(fixture.patch, 'W9XLFN.DLL');
const bytes = fs.readFileSync(pair);
fs.appendFileSync(pair, 'changed');
await run('mismatch', setup, [], answers, 2);
fs.writeFileSync(pair, bytes);
assert.equal(hashFile(systemIni), unchanged);
fs.chmodSync(systemIni, 0o444);
try {
    await run('rollback', setup, [], answers, 4);
    assertAbsent(patch, ['PREPARE', 'W9XFAT.SYS', 'W9XFAT.DLL']);
    assert.equal(hashFile(systemIni), unchanged);
} finally {
    fs.chmodSync(systemIni, 0o666);
}
if (PreviousRoot) {
    const old = fs.realpathSync(PreviousRoot);
    const ten = ['compat95.sys', 'rmmcmp95.386', 'ioscmp95.386', 'pdbcmp95.386', 'fatcmp95.sys',
        'fatcmp95.dll', 'lfncmp95.386', 'lfncmp95.dll', 'tmrcmp98.386', 'tmrcmp98.dll'];
    for (const name of fs.readdirSync(patch).filter(n => /^w9x/i.test(n))) fs.unlinkSync(path.join(patch, name));
    for (const name of [...ten, 'DRVCFG.CMD', 'WIN.CMD']) fs.copyFileSync(path.join(old, name), path.join(patch, name));
    fs.writeFileSync(path.join(patch, 'KEEP.TXT'), 'owner');
    const devices = ten.filter(n => n.endsWith('.386')).map(n => 'device=' + guest + '\\PATCH\\' + n);
    fs.writeFileSync(systemIni, profileIni.replace('[386Enh]', '[386Enh]\r\n' + devices.join('\r\n')));
    const oldIni = hashFile(systemIni);
    fs.chmodSync(systemIni, 0o444);
    try {
        await run('upgrade-rollback', setup, [], answers, 4);
        for (const name of ten) assert.equal(hashFile(path.join(patch, name)), hashFile(path.join(old, name)));
        assert.equal(hashFile(systemIni), oldIni);
        assertAbsent(patch, ['PREPARE', 'w9xcore.386']);
    } finally {
        fs.chmodSync(systemIni, 0o666);
    }
    await run('upgrade', setup, [], answers);
    assertAbsent(patch, ten);
    assert.equal(readText(path.join(patch, 'KEEP.TXT')), 'owner');
    assert.doesNotMatch(readText(systemIni), /cmp95\.386|tmrcmp98\.386/i);
    for (const name of ['W9XFAT.SYS', 'W9XFAT.DLL']) fs.unlinkSync(path.join(patch, name));
}
const drivers = ['INSIGNIA.386', 'MLTITASK.386', 'w9xcore.386', 'w9xlfn.386', 'w9xtimer.386'];
for (const name of [...drivers, 'KRNLEXEC.SYS', 'w9xcore.sys', 'W9XLFN.DLL', 'W9XTIMER.DLL']) {
    assert.equal(hashFile(path.join(patch, name)), hashFile(path.join(release, name)));
}
const win = path.join(patch, 'WIN.CMD');
const dosPatch = guest + '\\PATCH\\';
const configPath = path.join(patch, 'CONFIG.NT');
const mouseIni = profileIni;
shim(0);
const profiles = [0, 1, 0];
for (const [index, dos] of profiles.entries()) {
    await run('profile-' + index, win, [], dos + '\r\nunexpected-extra-prompt\r\n');
    assert.equal(readText(launches).trim().split(/\r?\n/).at(-1), path.join(patch, 'WIN.PIF'));
    const fields = (await run('pif-' + index, path.join(patch, 'PIF.EXE'), ['show', path.join(patch, 'WIN.PIF')])).split(/\r?\n/);
    for (const expected of ['PROGRAM=' + guest + '\\COMMAND.COM', 'DIRECTORY=' + guest, 'ARGUMENTS=/c ' + dosPatch + 'STARTWIN.BAT',
        'CONFIG=' + configPath, 'AUTOEXEC=' + path.join(patch, 'AUTOEXEC.NT'), 'STANDARD.CLOSE_ON_EXIT=YES',
        'W386.FLAGS=0x00001003', 'NT31.FLAGS=0x00000001']) {
        assert(fields.includes(expected), 'Missing PIF field: ' + expected);
    }
    assert.deepEqual(readText(path.join(patch, 'STARTWIN.BAT')).trim().split(/\r?\n/), [
        '@echo off', dosPatch + 'NLSSET.COM 86 936', 'if errorlevel 1 goto end',
        guest + '\\WININIT.EXE', 'if errorlevel 1 goto end', guest + '\\WIN.COM', ':end'
    ]);
    const config = readText(configPath).split(/\r?\n/);
    assert.equal(config.includes('dosonly'), dos === 1);
    const krnl = config.indexOf('device=' + dosPatch + 'KRNLEXEC.SYS');
    assert(krnl >= 0 && krnl < config.indexOf('device=' + dosPatch + 'w9xcore.sys /ROOT=' + guest + ' /LOGO=' + dosPatch + 'LOGO.SYS'),
        'Missing or misordered drivers');
    assert.doesNotMatch(config.join('\n'), /setver|ioscmp95\.sys/i);
    assert.doesNotMatch(readText(path.join(patch, 'AUTOEXEC.NT')), /^SET PROMPT=/im);
    const actual = normalizeIni(readText(systemIni));
    for (const name of drivers) {
        assert.deepEqual(actual.split('\n').filter(line => line.includes(name)), ['device=' + dosPatch + name]);
    }
    assert.equal(actual.replace(/^;?device=.*(?:INSIGNIA|MLTITASK|w9xcore|w9xlfn|w9xtimer)\.386\n/gim, ''),
        normalizeIni(mouseIni));
    assertAbsent(patch, ['WINCFG']);
}
// A media copy without artwork must still install and launch without /LOGO.
fs.unlinkSync(path.join(fixture.patch, 'LOGO.SYS'));
fs.unlinkSync(path.join(patch, 'LOGO.SYS'));
await run('install-no-logo', setup, [], install + '\r\n' + guest + '\r\n');
assertAbsent(patch, ['LOGO.SYS']);
await run('launch-no-logo', win, [], '0\r\n');
assert.doesNotMatch(readText(configPath), /\/LOGO=/i);
for (const name of ['W9XFAT.SYS', 'W9XFAT.DLL']) fs.unlinkSync(path.join(patch, name));
const cb = path.join(install, 'SYSTEM.CB');
const originalCb = fs.readFileSync(cb);
const launchCount = count(), savedPif = hashFile(path.join(patch, 'WIN.PIF'));
for (const [name, value] of [
    ['missing-locale', '[intl]\r\nOEMCP=936\r\n'],
    ['ambiguous-locale', '[intl]\r\nSystemLocale=00000804\r\nSystemLocale=00000409\r\nOEMCP=936\r\n'],
    ['host-default', '[intl]\r\nSystemLocale=00000400\r\nOEMCP=936\r\n'],
    ['malformed-codepage', '[intl]\r\nSystemLocale=00000804\r\nOEMCP=936&exit\r\n']
]) {
    fs.writeFileSync(cb, value);
    await run('nls-' + name, win, [], '0\r\n', 5);
    assert.equal(count(), launchCount);
    assert.equal(hashFile(path.join(patch, 'WIN.PIF')), savedPif);
    assertAbsent(patch, ['WINCFG']);
}
fs.unlinkSync(cb);
await run('nls-missing-file', win, [], '', 2);
fs.writeFileSync(cb, originalCb);
let launched = count();
fs.copyFileSync(path.join(release, 'W9XFAT.SYS'), path.join(patch, 'W9XFAT.SYS'));
await run('w9xfat-incomplete', win, [], '1\r\n', 5);
assert.equal(count(), launched);
fs.copyFileSync(path.join(release, 'W9XFAT.DLL'), path.join(patch, 'W9XFAT.DLL'));
await run('w9xfat-complete', win, [], '1\r\n');
assert.equal(count(), launched + 1);
assertAbsent(patch, ['FATCMP95.INI']);
const lastPath = readText(path.join(bin, 'path.txt')).split(/\r?\n/).filter(line => /^path=/i.test(line)).at(-1);
assert(lastPath.toLowerCase().startsWith(('PATH=' + patch + '\\;').toLowerCase()), 'Child PATH omits FATCMP95 DLL directory');
assert(readText(configPath).split(/\r?\n/).includes('device=' + dosPatch + 'W9XFAT.SYS'));
shim(37);
await run('child-error', win, [], '1\r\n', 37);
// A normal DOS exit (including WIN.COM's internal 43h) must not relaunch.
launched = count();
for (const code of [67, 255]) {
    shim(code);
    await run('ordinary-exit-' + code, win, [], '1\r\n', code);
    assert.equal(count(), ++launched);
}
// Simulate WININIT consuming its work before the guest requests a reboot.
fs.writeFileSync(path.join(bin, 'run16.cmd'), [
    '@echo off', '>>"%~dp0calls.txt" echo %~1',
    'if not exist WININIT.INI exit /b 0', 'del WININIT.INI || exit /b 81', 'exit /b 21058', ''
].join('\r\n'));
const reboot = await run('guest-reboot', win, [], '1\r\n');
assert.equal(count(), launched + 2);
assert.equal(reboot.split('DOSONLY [').length, 2);
assert(!readText(path.join(patch, 'STARTWIN.BAT')).includes('WININIT.EXE'));
assert.match(readText(configPath), /^dosonly\r?$/im);
shim(0);
launched = count();
await run('invalid-choice', win, [], '9\r\n', 4);
fs.writeFileSync(systemIni, '[boot]\r\nkeep=value\r\n');
await run('invalid-ini', win, [], '1\r\n', 5);
assert.equal(count(), launched);
for (const [file, sha256] of before) assert.equal(hashFile(file), sha256, 'Guest input changed: ' + file);
assertAbsent(patch, ['WINSTD.CMD', 'WIN386.CMD', 'WINSTD.PIF', 'WIN386.PIF', 'MULTITASK.CMD',
    'MULTITASK.HASH', 'MULTITASK.INI.NEW', 'MULTITASK.INI.BAK', 'WINCFG']);

const media = path.join(root, 'M');
const mediaPatch = path.join(media, 'PATCH');
fs.mkdirSync(media);
await run('apply-missing-media', path.join(tool, 'APPLY.CMD'), [], media + '\r\n', 2);
assert.deepEqual(fs.readdirSync(media), []);
fs.mkdirSync(path.join(mediaPatch, 'TEMP'), { recursive: true });
const unapply = path.join(tool, 'UNAPPLY.CMD');
await run('unapply-missing-metadata', unapply, [], media + '\r\n', 2);
fs.copyFileSync(path.join(release, 'HASH.EXE'), path.join(mediaPatch, 'HASH.EXE'));
const cabinet = path.join(media, 'MINI.CAB');
const backup = cabinet + '.BAK';
fs.writeFileSync(cabinet, 'adapted cabinet bytes');
fs.writeFileSync(backup, 'original cabinet bytes');
const originalHash = hashFile(backup);
const adaptedHash = hashFile(cabinet);
fs.writeFileSync(path.join(mediaPatch, 'CABORIG.TXT'), originalHash + '|MINI.CAB\r\n');
fs.writeFileSync(path.join(mediaPatch, 'CABNEW.TXT'), adaptedHash + '|MINI.CAB\r\n');
fs.writeFileSync(path.join(mediaPatch, 'KEEP.TXT'), 'owner content');
fs.writeFileSync(path.join(mediaPatch, 'TEMP/KEEP.TXT'), 'nested owner');
fs.writeFileSync(path.join(mediaPatch, 'PIF.EXE'), 'patch payload');
const list = path.join(mediaPatch, 'CABNEW.TXT');
const recoveryRows = fs.readFileSync(list, 'ascii');
for (const [id, corrupt] of [
    ['empty', ''], ['duplicate', recoveryRows.repeat(2)],
    ['unpaired', recoveryRows.replace('MINI.CAB', 'OTHER.CAB')],
    ['short', recoveryRows.slice(1)]
]) {
    fs.writeFileSync(list, corrupt);
    await run('unapply-' + id, unapply, [], media + '\r\n', 4);
    assert.equal(hashFile(cabinet), adaptedHash);
    assert.equal(hashFile(backup), originalHash);
}
fs.writeFileSync(list, recoveryRows);
fs.writeFileSync(cabinet, 'unexpected cabinet bytes');
const changed = hashFile(cabinet);
await run('unapply-mismatch', unapply, [], media + '\r\n', 4);
assert.equal(hashFile(cabinet), changed);
assert.equal(hashFile(backup), originalHash);
fs.writeFileSync(cabinet, 'adapted cabinet bytes');
await run('unapply', unapply, [], media + '\r\n');
assert.equal(hashFile(cabinet), originalHash);
assertAbsent(media, ['MINI.CAB.BAK']);
assertAbsent(mediaPatch, ['HASH.EXE', 'CABORIG.TXT', 'CABNEW.TXT', 'PIF.EXE', 'RESTORE']);
assert.equal(readText(path.join(mediaPatch, 'KEEP.TXT')), 'owner content');
assert.equal(readText(path.join(mediaPatch, 'TEMP/KEEP.TXT')), 'nested owner');
await run('unapply-repeated', unapply, [], media + '\r\n', 2);
for (const [file, sha256] of before) assert.equal(hashFile(file), sha256, 'Recovery changed installed files: ' + file);
writeJson(path.join(evidence, 'result.json'), { profiles: profiles.length, results, preservedGuestInputs: before.length,
    scope: 'Launch profiles, FATCMP95, and cabinet recovery with synthetic media and stubbed run16' });
for (const name of fs.readdirSync(root).filter(name => /\.(in|out|err)$/.test(name))) fs.copyFileSync(path.join(root, name), path.join(evidence, name));
});
console.log('PASS Win95 launch profiles, FATCMP95 and media recovery checks');
