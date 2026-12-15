import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../../../support/fixture-process.mjs';
import { createSetupMedia, runSetupCommand, withShortSetupStage } from './win95-setup-fixture.mjs';

const { InstalledRoot, Output } = fixtureOptions(['InstalledRoot', 'Output']);
const installed = fs.realpathSync(InstalledRoot);
const out = freshEvidence('Output', ['--output', Output]);
const results = await withShortSetupStage(async stage => {
    const drive = path.join(stage, 'target');
    const target = path.join(drive, 'WINDOWS');
    const { media, patch, setup, env } = await createSetupMedia(stage, out);
    fs.cpSync(path.join(installed, 'WINDOWS'), target, { recursive: true });
    const systemIni = path.join(target, 'SYSTEM.INI');
    const newIni = path.join(out, 'system.ini');
    // The supplied retained installation may already select the patched mouse.
    const revertMouse = await runOwned(path.join(patch, 'INI.EXE'), [systemIni, newIni, 'set', 'boot', 'mouse.drv', 'mouse.drv'],
        { stdout: path.join(out, 'original-mouse.log'), timeout: 10000 });
    assert.equal(revertMouse.exit, 0, 'Cannot prepare original mouse binding in fixture');
    fs.copyFileSync(newIni, systemIni);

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
    for (const name of ['W9XFAT.SYS', 'W9XFAT.DLL', 'WIN.CMD', 'w9xcore.sys', 'w9xcore.386', 'w9xlfn.386', 'W9XLFN.DLL', 'w9xtimer.386', 'W9XTIMER.DLL']) {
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
