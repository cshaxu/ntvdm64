import assert from 'node:assert/strict';
import { inventory } from '../tools/setup/media-inventory.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile as hash, repo, runOwned } from '../../support/fixture-process.mjs';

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
function requireFiles(root, files) {
    for (const name of files) assert(fs.statSync(path.join(root, name)).isFile(), 'Missing file: ' + name);
}
function checkHelpers(patch) {
    assert.deepEqual(fs.readdirSync(patch, { withFileTypes: true }).map(entry => {
        assert(entry.isFile(), entry.name);
        return entry.name.toUpperCase();
    }).sort(), ['BEFORE.TXT', ...helpers]);
    assert.equal(read(path.join(patch, 'BEFORE.TXT')), 'preexisting owner');
}
async function run(label, file, args, { env, expected = 0, stdin } = {}) {
    const capture = {};
    const start = performance.now();
    const result = await runOwned(file, args, { capture, env, stdin, timeout: 60000, windowsVerbatimArguments: !!stdin });
    if (process.env.NTVDM_TRACE_ENTRY) console.log(Version,label,'ms',Math.round(performance.now()-start));
    assert.equal(result.exit, expected, label + ' exit differs. ' + capture.stdout + capture.stderr);
    return capture.stdout;
}
function quote(file) {
    assert(!/["%\r\n]/.test(file), 'CMD fixture path contains unsupported characters');
    return '"' + file + '"';
}
function batch(label, script, input, expected, env) {
    return run(label, process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c',
        '"call ' + quote(script) + '"'], { expected, env, stdin: Buffer.from(input, 'ascii') });
}
async function viewPif(guestPatch, label, file, row) {
    const lines = (await run(label, path.join(release,'addon.tools', 'PIF.EXE'), ['show', file])).split(/\r?\n/);
    // A generated STDPIF sum can be zero for a particular installation path.
    // Check the byte even when the inspector calls that legacy encoding NONE.
    const bytes = fs.readFileSync(file);
    assert(bytes.length >= 369);
    const sum = bytes.subarray(2, 369).reduce((a, b) => a + b, 0) & 255;
    assert.equal(bytes[1], sum, label);
    for (const expected of [row, 'DIRECTORY=' + path.dirname(guestPatch), 'ARGUMENTS=', 'CHECKSUM=' + (sum ? 'VALID' : 'NONE'),
        'STANDARD.MS_FLAGS=0x10', 'STANDARD.CLOSE_ON_EXIT=YES', 'CONFIG=' + path.join(guestPatch, 'CONFIG.NT'),
        'AUTOEXEC=' + path.join(guestPatch, 'AUTOEXEC.NT')]) assert(lines.includes(expected), expected);
    return bytes;
}
function patchMedia(label, command, expected = 0) {
    return batch(label, path.join(tool, command + '.CMD'), source + '\r\n\r\n\r\n', expected);
}
const bin = path.join(out, 'fbin');
fs.mkdirSync(bin);
fs.writeFileSync(path.join(bin, 'COMMAND.COM'), 'Presence-only COMMAND fixture');
async function setup(label, install, expected = 0) {
    const fake = path.join(bin, 'run16.cmd');
    const profile = path.join(bin, label + '.nt');
    const setupPif = path.join(bin, label + '.pif');
    fs.writeFileSync(fake, [
        '@echo off',
        'if /i "%~x1"==".EXE" (',
        ' if /i not "%~nx1"=="SETVER.EXE" exit /b 94',
        ' if /i not "%~3"=="' + kernel + '.BIN" exit /b 95',
        ' if not "%~4"=="' + (Version === '101' ? '3.30' : '3.20') + '" exit /b 96',
        ' echo SETVER-CONFIGURED',
        ' exit /b 0',
        ')',
        ...(label === 'setup' ? ['copy /b "%~1" ' + quote(setupPif) + ' >nul || exit /b 91'] : []),
        'copy /b "%~dp1CONFIG.NT" ' + quote(profile) + ' >nul || exit /b 93',
        'if not "' + expected + '"=="0" exit /b ' + expected,
        'echo [windows]>' + quote(path.join(install, 'WIN.INI')),
        'for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if not exist "' + install + '\\%%F" copy /b "%~dp1%%F" "' + install + '\\%%F" >nul',
        'for %%F in (WIN.COM ' + kernel + '.BIN ' + kernel + '.OVL SETUP.EXE) do type nul > ' + quote(install).slice(0, -1) + '\\%%F"',
        'exit /b 0', ''
    ].join('\r\n'), 'ascii');
    const output = await batch(label, path.join(source, 'PATCH/SETUP.CMD'), (expected === 0 ? install : '') + '\r\n\r\n', expected, {
        ...process.env, PATH: bin + ';' + process.env.PATH, RUN16: fake
    });
    assert.equal(output.includes('SETVER-CONFIGURED'), expected === 0);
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
const source = path.join(path.dirname(out), 'm');
const patch = path.join(source, 'PATCH');
fs.mkdirSync(patch);
fs.writeFileSync(path.join(patch, 'BEFORE.TXT'), 'preexisting owner');
// Synthetic installs never launch a guest. The version lease owns these
// private directories and preserves all three together on failure.
function installDirectory(name) {
    const dir = path.join(out, name);
    fs.mkdirSync(dir);
    return dir;
}
const mouse = path.join(source, 'MOUSE.DRV');
const adapter = hash(path.join(release,'addon.drivers', 'PEHOOK16.EXE'));
const prior = hash(mouse);
const applied = await patchMedia('apply', 'APPLY');
assert(applied.includes('Replace: MOUSE.DRV => ' + source));
for (const helper of ['SETUP.CMD', 'SETVER.EXE', 'PIF.EXE', 'HASH.EXE']) assert(applied.includes('New: ' + helper + ' => ' + patch));
checkHelpers(patch);
// Repeat on media with a pre-existing owner file. Include the original backup.
const firstPatch = inventory(source);
assert.equal(firstPatch['mouse.drv.bak'], prior);
await patchMedia('repeat-apply', 'APPLY');
assert.deepEqual(inventory(source), firstPatch);
// A failed installation must leave the same media usable for a new one.
await setup('failure-setup', installDirectory('f'), 37);
for (const name of ['TEMP', 'setup-result.txt', 'CONFIG.NT', 'AUTOEXEC.NT', 'SETUP.PIF'])
    assert(!exists(path.join(patch, name)), name);
// The original installer cannot deterministically create both matching and
// user-owned root profiles. Run both branches against the same patched media.
const rootProfiles = ['CONFIG.NT', 'AUTOEXEC.NT', 'WIN.PIF', 'SETUP.PIF'];
{
    const install = installDirectory('i');
    await setup('setup', install);
    requireFiles(install, ['PEHOST.PIF', 'PEHOOK16.EXE']);
    function checkLayout() {
        assert.equal(hash(path.join(install, 'PEHOOK16.EXE')), adapter);
        for (const name of rootProfiles) assert(!exists(path.join(install, name)), 'Unexpected root profile: ' + name);
        assert.deepEqual(fs.readdirSync(guestPatch).filter(name => /\.pif$/i.test(name)), ['WIN.PIF']);
    }
    assert.match(read(path.join(install, 'WIN.INI')), /^run\s*=\s*PEHOOK16\.EXE\s*$/im);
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
    const command = read(launcher);
    assert.match(command, /^call "%RUN16%" /im);
    assert.match(command, /^set "TEMP=%PATCH%TEMP"/im);
    assert.doesNotMatch(command, /SystemRoot%\\Temp/i);

    const launchBin = path.join(out, 'b');
    fs.mkdirSync(launchBin);
    fs.copyFileSync(path.join(release,'addon.tools', 'HASH.EXE'), path.join(launchBin, 'run16.exe'));
    fs.writeFileSync(path.join(launchBin, 'COMMAND.COM'), 'Presence-only COMMAND fixture');
    const launchEnv = { ...process.env, RUN16: '', PATH: launchBin + ';' + path.join(process.env.SystemRoot, 'System32') };
    const winIni = path.join(install, 'WIN.INI');
    fs.writeFileSync(winIni, '[windows]\nrun=KEEP.EXE PEHKW101.EXE PEHOOK16.EXE\n');
    const upgrade = path.join(out, 'upgrade.cmd');
    fs.writeFileSync(upgrade, '@call ' + quote(path.join(patch, 'ph16hlpr.cmd')) + ' ' +
        quote(install) + ' ' + quote(path.join(launchBin, 'run16.exe')) + '\n');
    await batch('upgrade-startup', upgrade, '', 0, launchEnv);
    assert.match(read(winIni), /^run=KEEP\.EXE PEHOOK16\.EXE\s*$/im);
    const hostProfile = await viewPif(guestPatch, 'upgrade-pehost', pehost, 'PROGRAM=' + path.join(launchBin, 'COMMAND.COM'));
    // DOSONLY changes CONFIG.NT only. Every regenerated PIF must match its verified profile byte for byte.
    for (const [index, option] of ['', '1', '0'].entries()) {
        await batch('launch-' + index, launcher, option + '\r\n', 0, launchEnv);
        // Default exercises PATH lookup. Subsequent modes use the same explicit launcher.
        launchEnv.RUN16 = path.join(launchBin, 'run16.exe');
        assertConfig(path.join(guestPatch, 'CONFIG.NT'), option === '1', true);
        assert.deepEqual(fs.readFileSync(chosenPif), winProfile, 'launch-pif-' + index);
        assert.deepEqual(fs.readFileSync(pehost), hostProfile, 'pehost-' + index);
        checkLayout();
        assert(!exists(path.join(guestPatch, 'WINCFG')));
    }
    await batch('launch-invalid', launcher, '9\r\n', 4, launchEnv);
    assert.deepEqual(fs.readFileSync(chosenPif), winProfile);
}

{
    const custom = installDirectory('u');
    for (const name of rootProfiles) fs.writeFileSync(path.join(custom, name), 'owner ' + name);
    await setup('custom-profiles', custom);
    for (const name of rootProfiles) assert.equal(read(path.join(custom, name)), 'owner ' + name);
}

fs.writeFileSync(path.join(patch, 'KEEP.TXT'), 'owner content');
fs.mkdirSync(path.join(patch, 'TEMP'));
fs.writeFileSync(path.join(patch, 'TEMP/KEEP.TXT'), 'nested owner');
assert((await patchMedia('unapply', 'UNAPPLY')).includes('Windows ' + display + ' media restored.'));
assert.equal(hash(mouse), prior);
assert(!exists(mouse + '.BAK'));

const unapplyResidue = helpers.filter(name => exists(path.join(patch, name)));
assert.deepEqual(unapplyResidue, []);
assert.equal(read(path.join(patch, 'KEEP.TXT')), 'owner content');
assert.equal(read(path.join(patch, 'TEMP/KEEP.TXT')), 'nested owner');
await patchMedia('repeat-unapply', 'UNAPPLY', 2);
assert.equal(hash(mouse), prior);
assert.equal(read(path.join(patch, 'TEMP/KEEP.TXT')), 'nested owner');
assert.equal(read(path.join(patch, 'BEFORE.TXT')), 'preexisting owner');
fs.writeFileSync(mouse + '.BAK', 'unrecognised backup', {flag: 'wx'});
await patchMedia('conflict', 'APPLY', 5);
assert.equal(hash(mouse), prior);
assert.equal(read(mouse + '.BAK'), 'unrecognised backup');
assert.equal(read(path.join(patch, 'BEFORE.TXT')), 'preexisting owner');
console.log('PASS Win' + display + ' APPLY, SETUP, launch selection, and original mouse restoration');
