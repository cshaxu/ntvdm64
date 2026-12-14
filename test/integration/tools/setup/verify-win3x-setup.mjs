import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../../support/fixture-process.mjs';

import { assertAbsent, normalizeIni, profileFixture, profileIni } from './setup-profile-fixture.mjs';

const { BuildRoot, Version, AddonRoot, OriginalMedia } = fixtureOptions(['BuildRoot'], ['Version', 'AddonRoot', 'OriginalMedia']);
assert(!Version || ['30', '31'].includes(Version), 'Choose Windows 30 or 31');
const output = path.resolve(repo, BuildRoot);
// SETUP.PIF stores CONFIG.NT and AUTOEXEC.NT in fixed 64-byte OEM fields.
assert(OriginalMedia || path.join(output, '31/M/PATCH/TEMP/AUTOEXEC.NT').length < 63,
    'Use a short build root such as build/W3 for the PIF paths');
const root = freshEvidence('BuildRoot', ['--build-root', output]);
const release = fs.realpathSync(path.resolve(repo, AddonRoot ?? 'assets/release'));
const components = ['PIF.EXE', 'INI.EXE', 'INSIGNIA.386', 'MLTITASK.386', 'KRNLEXEC.SYS', 'SFTCON.SYS'];
const legacy = ['WINSTD.CMD', 'WIN386.CMD', 'WINSTD.PIF', 'WIN386.PIF'];
async function verifyMediaRoundtrip(original, version) {
    const media = fs.realpathSync(original);
    const patch = path.join(root, 'PATCH');
    const win30 = version === '30';
    const mouse = win30 ? 'MOUSE.DRV' : 'MOUSE.DR_';
    const names = win30 ? ['SETUP.EXE', 'SETUP.INF', 'KERNEL.EXE', 'DOSX.EXE', 'KRNL286.EXE', 'KRNL386.EXE', 'WIN386.EXE', mouse] :
        ['SETUP.EXE', 'DOSX.EX_', 'KRNL286.EX_', 'KRNL386.EX_', 'WIN386.EX_', mouse];
    const hashes = Object.fromEntries(names.map(name => {
        const destination = path.join(root, name);
        fs.copyFileSync(path.join(media, name), destination, fs.constants.COPYFILE_EXCL);
        return [name, hashFile(destination)];
    }));
    const backups = names.filter(name => /^(KERNEL|KRNL|WIN386)/.test(name));
    for (const name of backups) fs.writeFileSync(path.join(root, name + '.BAK'), 'unrelated-backup');
    const keep = path.join(patch, 'KEEP.TXT');
    if (!win30) {
        fs.mkdirSync(patch);
        fs.writeFileSync(keep, 'owner content');
    }
    const { run, results } = profileFixture(root, root);
    const tools = path.join(repo, 'tools/win' + version + '-setup');
    const apply = path.join(tools, 'APPLY.CMD');
    const unapply = path.join(tools, 'UNAPPLY.CMD');
    const input = root + '\r\n';
    await run('apply', apply, [], input);
    for (const name of names.filter(name => name !== mouse)) assert.equal(hashFile(path.join(root, name)), hashes[name], name);
    const payload = { 'SETUP.CMD': path.join(tools, 'SETUP.CMD'), 'WIN.CMD': path.join(tools, 'WIN.CMD'),
        'DRVCFG.CMD': path.join(repo, 'tools/common/drvcfg.cmd'),
        ...Object.fromEntries(components.map(name => [name, path.join(release, name)])) };
    for (const [name, file] of Object.entries(payload)) assert.equal(hashFile(path.join(patch, name)), hashFile(file), name);
    const expected = Object.keys(payload);
    if (!win30) expected.push('KEEP.TXT');
    assert.deepEqual(fs.readdirSync(patch).map(name => name.toUpperCase()).sort(), expected.sort());
    assert.equal(hashFile(path.join(root, mouse + '.BAK')), hashes[mouse], 'Original mouse backup differs');
    const expanded = path.join(root, 'mouse-check.bin');
    await run('expand-mouse', path.join(process.env.SystemRoot, 'System32/expand.exe'), [path.join(root, mouse), expanded]);
    assert.equal(hashFile(expanded), hashFile(path.join(release, 'MOUSE.DRV')), 'Mouse replacement differs');
    await run('reapply', apply, [], input, win30 ? 5 : 0);
    if (win30) fs.writeFileSync(keep, 'owner content');
    else assert.equal(fs.readFileSync(keep, 'utf8'), 'owner content', 'APPLY changed the preexisting owner file');
    const nested = path.join(patch, 'TEMP', 'KEEP.TXT');
    fs.mkdirSync(path.dirname(nested), { recursive: true });
    fs.writeFileSync(nested, 'nested owner');
    assertAbsent(patch, ['HASH.EXE', 'WIN30-PACKAGE.ID']);
    if (win30) fs.writeFileSync(path.join(patch, 'WIN30-PACKAGE.ID'), 'win30-setup-v1\r\n');
    else fs.copyFileSync(path.join(release, 'HASH.EXE'), path.join(patch, 'HASH.EXE'));
    await run('unapply', unapply, [], input);
    for (const name of names) assert.equal(hashFile(path.join(root, name)), hashes[name], 'Recovery changed ' + name);
    for (const name of backups) assert.equal(fs.readFileSync(path.join(root, name + '.BAK'), 'utf8'), 'unrelated-backup');
    assertAbsent(root, [mouse + '.BAK']);
    assertAbsent(patch, ['SETUP.CMD', 'WIN.CMD', 'DRVCFG.CMD', 'MOUSE.DRV', ...components, 'HASH.EXE', 'WIN30-PACKAGE.ID']);
    assert.equal(fs.readFileSync(keep, 'utf8'), 'owner content');
    assert.equal(fs.readFileSync(nested, 'utf8'), 'nested owner');
    await run('repeat-unapply', unapply, [], input, 2);
    assert.equal(hashFile(path.join(root, mouse)), hashes[mouse]);
    return { version, media, preserved: hashes, untouchedBackups: backups, steps: results };
}

if (OriginalMedia) {
    assert(Version && !AddonRoot, 'Original media requires one version and the current release assets');
    const roundtrip = await verifyMediaRoundtrip(OriginalMedia, Version);
    writeJson(path.join(root, 'result.json'), roundtrip);
    console.log('PASS Windows ' + Version + ' release media APPLY and UNAPPLY');
    process.exit(0);
}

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
    const temp = path.join(patch, 'TEMP');
    const { run, shim, count, launches, results } = profileFixture(dir, bin);
    assert.doesNotMatch(fs.readFileSync(setup, 'utf8'), /\bpowershell\b|\.ps1\b/i);
    shim(37);
    // Force the PIF creation command to fail before run16 can be invoked.
    const pifTool = path.join(patch, 'PIF.EXE');
    fs.renameSync(pifTool, pifTool + '.saved');
    fs.copyFileSync(path.join(release, 'HASH.EXE'), pifTool);
    fs.mkdirSync(temp);
    fs.writeFileSync(path.join(temp, 'KEEP.TXT'), 'owner');
    await run('setup-pif-error', setup, [], '', 4);
    assert.equal(count(), 0);
    assert.deepEqual(fs.readdirSync(temp), ['KEEP.TXT']);
    assert.equal(fs.readFileSync(path.join(temp, 'KEEP.TXT'), 'utf8'), 'owner');
    fs.unlinkSync(path.join(temp, 'KEEP.TXT'));
    fs.unlinkSync(pifTool);
    fs.renameSync(pifTool + '.saved', pifTool);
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
    fs.writeFileSync(systemIni, profileIni.replace('[386Enh]', '[386Enh]\r\ndevice=OLD\\PATCH\\NTVDM64.386'));
    for (const name of legacy) fs.writeFileSync(path.join(dest, name), 'obsolete generated launcher');
    shim(0);
    await run('setup-complete', setup, [], install + '\r\n');
    for (const name of [...components, 'WIN.CMD', 'DRVCFG.CMD']) {
        assert.equal(hashFile(path.join(dest, name)), hashFile(path.join(patch, name)), name);
    }
    assertAbsent(install, ['CONFIG.NT', 'AUTOEXEC.NT', 'WIN.PIF', 'SETUP.PIF']);
    assertAbsent(patch, ['TEMP']);
    assertAbsent(dest, ['WIN.PIF', ...legacy]);
    const settings = [[0, 0], [0, 1], [1, 0], [1, 1], [0, 0]];
    if (version === '30') settings.push([0, 2], [1, 2], [0, 0]);
    for (const [index, [dos, mode]] of settings.entries()) {
        const tag = 'profile-' + index;
        const choices = [dos, mode, 'unexpected-extra-prompt'].join('\r\n') + '\r\n';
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
        const actual = normalizeIni(fs.readFileSync(systemIni, 'utf8'));
        for (const [name, enabled] of [['INSIGNIA.386', mode === 0], ['MLTITASK.386', mode === 0]]) {
            const matches = actual.split('\n').filter(line => line.includes(name));
            assert.deepEqual(matches, [(enabled ? '' : ';') + 'device=' + dest + '\\' + name]);
        }
        assert.equal(actual.replace(/^;?device=.*(?:INSIGNIA|MLTITASK)\.386\n/gim, ''), normalizeIni(profileIni));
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
    if (version === '31') {
        const localPath = install.toLowerCase();
        const mediaPath = path.dirname(patch).toLowerCase();
        for (const name of fs.readdirSync(dest).filter(name => /\.(cmd|nt|pif)$/i.test(name))) {
            const contents = fs.readFileSync(path.join(dest, name), 'latin1').toLowerCase().replaceAll(localPath, '<install>');
            assert(!contents.includes(mediaPath) && !/\\work(?:\\|$)/im.test(contents), 'Installed file uses media or scratch: ' + name);
        }
    }
    versions.push({ version, profiles: settings.length, results, preservedGuestInputs: frozen.length });
    console.log('PASS Windows ' + version + ' Setup runner and launch profile checks');
}
writeJson(path.join(root, 'result.json'), { versions, scope: 'Actual patch scripts and released utilities with stubbed run16' });
