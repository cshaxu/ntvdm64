import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { createGuestInstall, freshGuestProbePath, removeGuestProbeCopy } from '../../prepare-guest-probe-copy.mjs';
import { fixtureOptions, freshEvidence, hashFile as hash, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';

const { Version = '101', ToolRoot, BuildRoot } = fixtureOptions(['BuildRoot'], ['ToolRoot', 'Version']);
assert(['101', '203'].includes(Version), 'Expected Win101 or Win203');
const tool = fs.realpathSync(ToolRoot ?? path.join(repo, 'tools/win' + Version + '-setup'));
const release = path.join(repo, 'assets/release');
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
assert(path.join(out, 'm/PATCH/TEMP/CONFIG.NT').length <= 63, 'Use a short physical BuildRoot for the PIF field');
const display = Version === '101' ? '1.01' : '2.03';
const kernel = Version === '101' ? 'WIN100' : 'WIN200';
const helpers = ['HASH.EXE', 'INI.EXE', 'PEHOOK16.EXE', 'PH16HLPR.CMD', 'PIF.EXE', 'SETUP.CMD', 'SETVER.EXE', 'WIN.CMD'];
const read = file => fs.readFileSync(file, 'utf8');
const exists = file => fs.existsSync(file);
const results = [];
function requireFiles(root, files) {
    for (const name of files) assert(fs.statSync(path.join(root, name)).isFile(), 'Missing file: ' + name);
}
function checkHelpers(patch) {
    assert.deepEqual(fs.readdirSync(patch, { withFileTypes: true }).filter(entry => entry.isFile())
        .map(entry => entry.name.toUpperCase()).sort(), helpers);
}
async function run(label, file, args, { env, expected = 0, verbatim = false } = {}) {
    const stdout = path.join(out, label + '.out');
    const stderr = path.join(out, label + '.err');
    const result = await runOwned(file, args, { stdout, stderr, env, timeout: 60000, windowsVerbatimArguments: verbatim });
    assert.equal(result.exit, expected, label + ' exit differs. See ' + stdout + ' and ' + stderr);
    results.push({ label, exit: result.exit });
    return read(stdout);
}
function quote(file) {
    assert(!/["%\r\n]/.test(file), 'CMD fixture path contains unsupported characters');
    return '"' + file + '"';
}
async function batch(label, script, input, expected, env) {
    const filename = path.join(out, label + '.input');
    fs.writeFileSync(filename, input, 'ascii');
    return run(label, process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c',
        '"call ' + quote(script) + ' < ' + quote(filename) + '"'], { expected, env, verbatim: true });
}
async function viewPif(guestPatch, label, file, row) {
    const lines = (await run(label, path.join(release, 'PIF.EXE'), ['show', file])).split(/\r?\n/);
    for (const expected of [row, 'DIRECTORY=' + path.dirname(guestPatch), 'ARGUMENTS=', 'CHECKSUM=VALID',
        'STANDARD.MS_FLAGS=0x10', 'STANDARD.CLOSE_ON_EXIT=YES', 'CONFIG=' + path.join(guestPatch, 'CONFIG.NT'),
        'AUTOEXEC=' + path.join(guestPatch, 'AUTOEXEC.NT')]) assert(lines.includes(expected), expected);
    return fs.readFileSync(file);
}
function media(name) {
    const directory = path.join(out, name);
    fs.mkdirSync(directory);
    const inputs = Version === '101' ? ['SETUP.LBL', 'DISK1', 'DISK2', 'DISK3', 'DISK4', 'DISK5'] : ['SETUP.INF'];
    for (const file of [...inputs, 'SETUP.EXE', 'KERNEL.EXE', 'USER.EXE', 'GDI.EXE', 'MOUSE.DRV']) {
        fs.writeFileSync(path.join(directory, file), file, 'ascii');
    }
    return directory;
}
function patchMedia(label, command, source, expected = 0) {
    return batch(label, path.join(tool, command + '.CMD'), source + '\r\n\r\n\r\n', expected);
}
const bin = path.join(out, 'fbin');
fs.mkdirSync(bin);
fs.writeFileSync(path.join(bin, 'COMMAND.COM'), 'Presence-only COMMAND fixture');
async function setup(label, source, install, expected) {
    const fake = path.join(bin, 'run16.cmd');
    const profile = path.join(bin, label + '.nt');
    const setupPif = path.join(bin, label + '.pif');
    fs.writeFileSync(fake, [
        '@echo off',
        'if /i "%~x1"==".EXE" (',
        ' if /i not "%~nx1"=="SETVER.EXE" exit /b 94',
        ' if /i not "%~3"=="' + kernel + '.BIN" exit /b 95',
        ' if not "%~4"=="' + (Version === '101' ? '3.30' : '3.20') + '" exit /b 96',
        ' echo SETVER-CONFIGURED>' + quote(path.join(install, 'setver-command.txt')),
        ' exit /b 0',
        ')',
        'copy /b "%~1" ' + quote(setupPif) + ' >nul || exit /b 91',
        'copy /b "%~dp1CONFIG.NT" ' + quote(profile) + ' >nul || exit /b 93',
        'if not "' + expected + '"=="0" exit /b ' + expected,
        'mkdir ' + quote(install) + ' >nul 2>nul',
        'echo [windows]>' + quote(path.join(install, 'WIN.INI')),
        'for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if not exist "' + install + '\\%%F" copy /b "%~dp1%%F" "' + install + '\\%%F" >nul',
        'for %%F in (WIN.COM ' + kernel + '.BIN ' + kernel + '.OVL SETUP.EXE) do type nul > ' + quote(install).slice(0, -1) + '\\%%F"',
        'exit /b 0', ''
    ].join('\r\n'), 'ascii');
    await batch(label, path.join(source, 'PATCH/SETUP.CMD'), (expected === 0 ? install : '') + '\r\n\r\n', expected, {
        ...process.env, PATH: bin + ';' + process.env.PATH, RUN16: fake
    });
    assertConfig(profile, false, true);
    if (label === 'setup')
        await viewPif(path.join(source, 'PATCH'), 'setup-pif', setupPif, 'PROGRAM=' + path.join(source, 'SETUP.EXE'));
}
function assertConfig(file, dosonly, realMode = false) {
    const config = read(file);
    assert.equal(/^ *dosonly\s*$/im.test(config), dosonly);
    assert.match(config, /^\s*device=.*SETVER\.EXE\s*$/im);
    assert.match(config, Version === '101' ? /^files=128\s*$/im : /^files=20\s*$/im);
    if (realMode) assert.doesNotMatch(config, /\.386/i);
}

for (const name of ['PIF.EXE', 'HASH.EXE', 'MOUSE.DRV', 'SETVER.EXE']) assert(!exists(path.join(tool, name)), 'Duplicated ' + name);
const pif = path.join(out, 'close.pif');
await run('close-create', path.join(release, 'PIF.EXE'), ['create', pif, '--title', 'close receipt', '--program', 'SETUP.EXE',
    '--directory', out, '--arguments', '', '--config', 'CONFIG.NT', '--autoexec', 'AUTOEXEC.NT', '--close-on-exit']);
const close = (await run('close-show', path.join(release, 'PIF.EXE'), ['show', pif])).split(/\r?\n/);
assert(close.includes('STANDARD.MS_FLAGS=0x10') && close.includes('STANDARD.CLOSE_ON_EXIT=YES'));

const source = media('m');
const patch = path.join(source, 'PATCH');
async function withInstall(use) {
    const install = freshGuestProbePath(Version);
    try {
        createGuestInstall(install, out, source);
        await use(install);
    } finally {
        removeGuestProbeCopy(install, out, source);
    }
}
const mouse = path.join(source, 'MOUSE.DRV');
const adapter = hash(path.join(release, 'PEHOOK16.EXE'));
const prior = hash(mouse);
const applied = await patchMedia('apply', 'APPLY', source);
assert(applied.includes('Replace: MOUSE.DRV => ' + source));
for (const helper of ['SETUP.CMD', 'SETVER.EXE', 'PIF.EXE', 'HASH.EXE']) assert(applied.includes('New: ' + helper + ' => ' + patch));
checkHelpers(patch);
assert.equal(hash(path.join(patch, 'PEHOOK16.EXE')), adapter);
assert.equal(hash(mouse), hash(path.join(release, 'MOUSE.DRV')));
assert.equal(hash(mouse + '.BAK'), prior);
await patchMedia('reapply', 'APPLY', source);
assert.equal(hash(mouse + '.BAK'), prior);
for (const name of ['configure-launch.ps1', 'run-setup.ps1', 'win.cmd.template', 'WIN31-TEMPLATE.PIF', 'addon-files.json',
    'TEMP', 'MOUSE.DRV', 'README.TXT']) assert(!exists(path.join(patch, name)), 'Unexpected media file: ' + name);
const rootProfiles = ['CONFIG.NT', 'AUTOEXEC.NT', 'WIN.PIF', 'SETUP.PIF'];
await withInstall(async install => {
    await setup('setup', source, install, 0);
    requireFiles(install, ['setver-command.txt', 'PEHOST.PIF', 'PEHOOK16.EXE']);
    function checkLayout() {
        assert.equal(hash(path.join(install, 'PEHOOK16.EXE')), adapter);
        for (const name of rootProfiles) assert(!exists(path.join(install, name)), 'Unexpected root profile: ' + name);
        assert.deepEqual(fs.readdirSync(guestPatch).filter(name => /\.pif$/i.test(name)), ['WIN.PIF']);
    }
    assert.match(read(path.join(install, 'WIN.INI')), /^run\s*=\s*PEHOOK16\.EXE\s*$/im);
    assert(!exists(path.join(patch, 'TEMP')));
    checkHelpers(patch);
    const guestPatch = path.join(install, 'PATCH');
    requireFiles(guestPatch, ['WIN.PIF', 'CONFIG.NT', 'AUTOEXEC.NT', 'WIN.CMD', 'PIF.EXE', 'SETVER.EXE']);
    checkLayout();
    assertConfig(path.join(guestPatch, 'CONFIG.NT'), false);
    const chosenPif = path.join(guestPatch, 'WIN.PIF');
    const pehost = path.join(install, 'PEHOST.PIF');
    const winProfile = await viewPif(guestPatch, 'installed-pif', chosenPif, 'PROGRAM=' + path.join(install, 'WIN.COM'));
    await viewPif(guestPatch, 'installed-pehost', pehost, 'PROGRAM=' + path.join(bin, 'COMMAND.COM'));
    assert.equal(hash(path.join(guestPatch, 'ph16hlpr.cmd')), hash(path.join(patch, 'ph16hlpr.cmd')));
    const launcher = path.join(guestPatch, 'WIN.CMD');
    assert.match(read(launcher), /^call "%RUN16%" /im);
    assert.match(read(launcher), /^set "TEMP=%PATCH%TEMP"/im);
    assert.doesNotMatch(read(launcher), /SystemRoot%\\Temp/i);

    const launchBin = path.join(out, 'b');
    fs.mkdirSync(launchBin);
    fs.copyFileSync(path.join(release, 'HASH.EXE'), path.join(launchBin, 'run16.exe'));
    fs.writeFileSync(path.join(launchBin, 'COMMAND.COM'), 'Presence-only COMMAND fixture');
    const launchEnv = { ...process.env, PATH: launchBin + ';' + path.join(process.env.SystemRoot, 'System32') };
    const winIni = path.join(install, 'WIN.INI');
    fs.writeFileSync(winIni, '[windows]\nrun=KEEP.EXE PEHKW101.EXE PEHOOK16.EXE\n');
    const upgrade = path.join(out, 'upgrade.cmd');
    fs.writeFileSync(upgrade, '@call ' + quote(path.join(patch, 'ph16hlpr.cmd')) + ' ' +
        quote(install) + ' ' + quote(path.join(launchBin, 'run16.exe')) + '\n');
    await batch('upgrade-startup', upgrade, '', 0, launchEnv);
    assert.match(read(winIni), /^run=KEEP\.EXE PEHOOK16\.EXE\s*$/im);
    const hostProfile = await viewPif(guestPatch, 'upgrade-pehost', pehost, 'PROGRAM=' + path.join(launchBin, 'COMMAND.COM'));
    // DOSONLY changes CONFIG.NT only. Every regenerated PIF must match its verified profile byte for byte.
    for (const [index, option] of ['', '0', '1', '0'].entries()) {
        await batch('launch-' + index, launcher, option + '\r\n', 0, launchEnv);
        assertConfig(path.join(guestPatch, 'CONFIG.NT'), option === '1', true);
        assert.deepEqual(fs.readFileSync(chosenPif), winProfile, 'launch-pif-' + index);
        assert.deepEqual(fs.readFileSync(pehost), hostProfile, 'pehost-' + index);
        checkLayout();
        assert(!exists(path.join(guestPatch, 'WINCFG')));
    }
    const beforeInvalid = hash(chosenPif);
    await batch('launch-invalid', launcher, '9\r\n', 4, launchEnv);
    assert.equal(hash(chosenPif), beforeInvalid);
});

await withInstall(async custom => {
    for (const name of rootProfiles) fs.writeFileSync(path.join(custom, name), 'owner ' + name);
    await setup('custom-profiles', source, custom, 0);
    for (const name of rootProfiles) assert.equal(read(path.join(custom, name)), 'owner ' + name);
});

fs.writeFileSync(path.join(patch, 'KEEP.TXT'), 'owner content');
fs.mkdirSync(path.join(patch, 'TEMP'));
fs.writeFileSync(path.join(patch, 'TEMP/KEEP.TXT'), 'nested owner');
assert((await patchMedia('unapply', 'UNAPPLY', source)).includes('Windows ' + display + ' media restored.'));
assert.equal(hash(mouse), prior);
assert(!exists(mouse + '.BAK'));

const unapplyResidue = helpers.filter(name => exists(path.join(patch, name)));
assert.deepEqual(unapplyResidue, []);
assert.equal(read(path.join(patch, 'KEEP.TXT')), 'owner content');
assert.equal(read(path.join(patch, 'TEMP/KEEP.TXT')), 'nested owner');
await patchMedia('repeat-unapply', 'UNAPPLY', source, 2);
assert.equal(hash(mouse), prior);
assert.equal(read(path.join(patch, 'TEMP/KEEP.TXT')), 'nested owner');
const preexisting = media('p');
fs.mkdirSync(path.join(preexisting, 'PATCH'));
fs.writeFileSync(path.join(preexisting, 'PATCH/KEEP.TXT'), 'preexisting owner');
await patchMedia('preexisting-apply', 'APPLY', preexisting);
await patchMedia('preexisting-unapply', 'UNAPPLY', preexisting);
assert.equal(read(path.join(preexisting, 'PATCH/KEEP.TXT')), 'preexisting owner');
const failed = media('f');
await patchMedia('failure-apply', 'APPLY', failed);
await withInstall(install => setup('failure-setup', failed, install, 37));
for (const name of ['TEMP', 'setup-result.txt']) assert(!exists(path.join(failed, 'PATCH', name)));
const conflict = media('c');
const conflictMouse = path.join(conflict, 'MOUSE.DRV');
fs.writeFileSync(conflictMouse + '.BAK', 'unrecognised backup');
const beforeConflict = hash(conflictMouse);
await patchMedia('conflict', 'APPLY', conflict, 5);
assert.equal(hash(conflictMouse), beforeConflict);
writeJson(path.join(out, 'result.json'), { version: Version, pehook16Sha256: adapter, results, unapplyResidue });
console.log('PASS Win' + display + ' APPLY, SETUP, launch selection, and original mouse restoration');
