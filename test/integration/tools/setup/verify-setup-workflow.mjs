import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';
import { runSetupCommand, withShortSetupStage } from './win95-setup-fixture.mjs';

const { InstalledRoot, Output } = fixtureOptions(['InstalledRoot', 'Output']);
const installed = fs.realpathSync(InstalledRoot);
const out = freshEvidence('Output', ['--output', Output]);
const results = await withShortSetupStage(async stage => {
    const media = path.join(stage, 'source');
    const patch = path.join(media, 'PATCH');
    const drive = path.join(stage, 'target');
    const target = path.join(drive, 'WINDOWS');
    const bin = path.join(stage, 'bin');
    fs.mkdirSync(patch, { recursive: true });
    fs.mkdirSync(drive);
    fs.mkdirSync(bin);
    fs.cpSync(path.join(installed, 'WINDOWS'), target, { recursive: true });
    for (const name of ['HASH.EXE', 'PIF.EXE', 'INI.EXE', 'FATCMP95.SYS', 'FATCMP95.DLL', 'compat95.sys', 'KRNLEXEC.SYS',
        'INSIGNIA.386', 'MLTITASK.386', 'rmmcmp95.386', 'ioscmp95.386', 'pdbcmp95.386', 'lfncmp95.386', 'LFNCMP95.DLL', 'tmrcmp98.386', 'TMRCMP98.DLL']) {
        fs.copyFileSync(path.join(repo, 'assets/release', name), path.join(patch, name));
    }
    for (const [source, name] of [['win95-setup/SETUP.CMD', 'SETUP.CMD'], ['win95-setup/WIN.CMD', 'WIN.CMD'],
        ['common/DRVCFG.CMD', 'DRVCFG.CMD']]) fs.copyFileSync(path.join(repo, 'tools', source), path.join(patch, name));
    const systemIni = path.join(target, 'SYSTEM.INI');
    const newIni = path.join(out, 'system.ini');
    // The supplied retained installation may already select the patched mouse.
    const revertMouse = await runOwned(path.join(patch, 'INI.EXE'), [systemIni, newIni, 'set', 'boot', 'mouse.drv', 'mouse.drv'],
        { stdout: path.join(out, 'original-mouse.log'), timeout: 10000 });
    assert.equal(revertMouse.exit, 0, 'Cannot prepare original mouse binding in fixture');
    fs.copyFileSync(newIni, systemIni);

    for (const file of [path.join(media, 'SETUP.EXE'), path.join(bin, 'FORCEDOS.EXE')]) {
        fs.writeFileSync(file, 'presence-only fixture');
    }
    const shim = path.join(out, 'shim.cs');
    fs.writeFileSync(shim,
        'class SetupFixture { static int Main(string[] args) { return args.Length == 3 && args[0] == "--wait" ? 233 : 64; } }\n');
    const csc = path.join(process.env.SystemRoot, 'Microsoft.NET/Framework64/v4.0.30319/csc.exe');
    const compiler = await runOwned(csc, ['/nologo', '/target:exe', '/out:' + path.join(bin, 'run16.exe'), shim],
        { timeout: 30000, stdout: path.join(out, 'compile.log') });
    assert.equal(compiler.exit, 0, 'Fixture compile failed');

    const env = { ...process.env, PATH: bin + ';' + process.env.PATH };
    const setup = path.join(patch, 'SETUP.CMD');
    const cases = [];
    async function run(name, answer, expected, guestRoot = 'C:\\WINDOWS') {
        const stdin = path.join(out, name + '.input.txt');
        fs.writeFileSync(stdin, answer + '\r\n' + guestRoot + '\r\n', 'ascii');
        const result = await runSetupCommand(setup, [], { out, name, cwd: media, env, stdin });
        assert.equal(result.exit, expected, 'Wrong setup result: ' + name);
        const transcript = fs.readFileSync(path.join(out, name + '.log'), 'utf8');
        assert.match(transcript, /Setup launcher returned 233\./, 'Setup did not use the owned launcher fixture');
        assert.match(transcript, /Installed Windows directory on the host/i, 'Missing explicit host prompt');
        cases.push({ name, exit: result.exit });
    }
    await run('empty-target', '', 3);
    const invalid = path.join(stage, 'missing/WINDOWS');
    await run('missing-target', invalid, 3);
    assert(!fs.existsSync(path.dirname(invalid)), 'Invalid target was created');
    const initializer = path.join(target, 'WININIT.INI');
    const contents = fs.readFileSync(initializer);
    fs.unlinkSync(initializer);
    await run('incomplete-target', target, 3);
    fs.writeFileSync(initializer, contents);
    // Original Setup logs may describe a guest path unrelated to this host selection.
    fs.writeFileSync(path.join(drive, 'SETUPLOG.TXT'), 'InstallDir=D:\\WINDOWS,1,0\r\nFileCopy=Passed\r\n');
    // The explicit answer wins over old logs or registry paths.
    const guest = 'C:\\WINDOWS';
    await run('complete-host-target', target, 0);
    const installedPatch = path.join(target, 'PATCH');
    assert.equal(fs.readFileSync(path.join(installedPatch, 'ROOT.DOS'), 'utf8').trim().toLowerCase(), guest.toLowerCase());
    assert.match(fs.readFileSync(systemIni, 'utf8'), /^mouse\.drv=mouse\.drv\s*$/im);
    for (const name of ['FATCMP95.SYS', 'FATCMP95.DLL', 'WIN.CMD', 'compat95.sys', 'lfncmp95.386', 'LFNCMP95.DLL', 'tmrcmp98.386', 'TMRCMP98.DLL']) {
        assert.equal(hashFile(path.join(installedPatch, name)), hashFile(path.join(patch, name)), 'Target payload differs: ' + name);
    }
    assert(!fs.existsSync(path.join(patch, 'TEMP/setup-before-C.txt')), 'Obsolete automatic drive scan ran');
    const mouse = path.join(target, 'SYSTEM/MOUSE.DRV'), originalMouse = hashFile(mouse);
    for (const [name, root] of [['non-c-drive', 'D:\\WIN98'], ['unmapped-drive', target]]) {
        await run(name, target, 0, root);
        assert.equal(fs.readFileSync(path.join(installedPatch, 'ROOT.DOS'), 'utf8').trim().toLowerCase(), root.toLowerCase());
        assert.equal(hashFile(mouse), originalMouse);
        assert.match(fs.readFileSync(systemIni, 'utf8'), /^mouse\.drv=mouse\.drv\s*$/im);
    }
    const before = hashFile(systemIni), previousRoot = hashFile(path.join(installedPatch, 'ROOT.DOS'));
    for (const [name, root] of [['empty-guest', ''], ['relative-root', 'WINDOWS'], ['long-root', 'C:\\Long Windows']]) {
        await run(name, target, 4, root);
        assert.equal(hashFile(systemIni), before);
        assert.equal(hashFile(path.join(installedPatch, 'ROOT.DOS')), previousRoot);
    }
    return cases;
});
writeJson(path.join(out, 'result.json'), { passed: true, stageRemoved: true, cases: results, launcherFixtureExit: 233 });
console.log('PASS actual setup handoff CMD with explicit host/guest paths and mocked launcher-return cases');
