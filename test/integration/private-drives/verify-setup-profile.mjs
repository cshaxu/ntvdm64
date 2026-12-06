import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../observation/fixture-process.mjs';

const { Output } = fixtureOptions(['Output']);
const out = freshEvidence('Output', ['--output', Output]);
const scratch = fs.realpathSync('O:/tmp');
const stage = fs.mkdtempSync(path.join(scratch, 'p'));
let result;
try {
    const media = path.join(stage, 'media');
    const patch = path.join(media, 'PATCH');
    const bin = path.join(stage, 'bin');
    fs.mkdirSync(patch, { recursive: true });
    fs.mkdirSync(bin);

    const setup = path.join(patch, 'SETUP.CMD');
    fs.copyFileSync(path.join(repo, 'tools/win95-setup/SETUP.CMD'), setup);
    for (const name of ['INI.EXE', 'PIF.EXE', 'HASH.EXE', 'FATADD.SYS', 'FATADD.DLL']) {
        fs.copyFileSync(path.join(repo, 'assets/release', name), path.join(patch, name));
    }
    // Presence-only inputs make any accidental attempt to execute the guest fail.
    const originalSetup = path.join(media, 'SETUP.EXE');
    for (const placeholder of [originalSetup, path.join(bin, 'FORCEDOS.EXE'), path.join(bin, 'run16.exe'),
        path.join(patch, 'WIN.CMD'), path.join(patch, 'DRVCFG.CMD')]) fs.writeFileSync(placeholder, 'not executable');
    const env = { ...process.env, PATH: bin + ';' + process.env.PATH };
    const pifTool = path.join(patch, 'PIF.EXE');
    const pifFile = path.join(patch, 'TEMP/SETUP.PIF');
    const phases = [];
    async function prepare(name, options, expectedExit) {
        const command = cmdLine(setup, [...options, '--prepare-only']);
        const result = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command], {
            cwd: media, env, timeout: 30000, windowsVerbatimArguments: true,
            stdout: path.join(out, name + '.log'), stderr: path.join(out, name + '.err')
        });
        assert.equal(result.exit, expectedExit, 'Profile preparation: ' + name);
        phases.push({ name, exit: result.exit });
    }
    for (const [name, options] of [['ordinary', []], ['skip-scan', ['--skip-scandisk']]]) {
        await prepare(name, options, 0);
        const report = path.join(out, name + '.pif.txt');
        const result = await runOwned(pifTool, ['show', pifFile], { stdout: report, timeout: 10000 });
        assert.equal(result.exit, 0, 'Invalid generated PIF');
        const pif = fs.readFileSync(report, 'utf8');
        assert(!pif.includes('FORCEDOS.EXE') && pif.includes(originalSetup), 'Wrong original setup entry');
        assert(/ \/IS\b/i.test(pif) && !/ \/IW\b/i.test(pif), 'ScanDisk is the only suppressed check');
        const config = fs.readFileSync(path.join(patch, 'TEMP/CONFIG.NT'), 'utf8');
        assert(config.includes('device=' + path.join(patch, 'FATADD.SYS')), 'Wrong disk add-on path');
        for (const entry of ['TEMP/SETUPCFG', 'CONFIG.NT', 'AUTOEXEC.NT', 'SETUP.PIF', 'INSTALL.CMD', 'DATA']) {
            assert(!fs.existsSync(path.join(patch, entry)), 'Unexpected setup output: ' + entry);
        }
    }
    const before = hashFile(pifFile);
    await prepare('invalid-option', ['--invalid-option'], 64);
    assert.equal(hashFile(pifFile), before, 'Invalid option changed the profile');
    result = { passed: true, phases, unchangedOnRefusal: true, guestExecution: false };
} finally {
    assert.equal(path.dirname(fs.realpathSync(stage)).toLowerCase(), scratch.toLowerCase(), 'Stage outside O:/tmp');
    fs.rmSync(stage, { recursive: true });
}
writeJson(path.join(out, 'result.json'), { ...result, stageRemoved: true });
console.log('PASS default and explicit ScanDisk suppression, profile paths and invalid option refusal');
