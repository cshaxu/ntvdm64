import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';
import { createSetupMedia, runSetupCommand, withShortSetupStage } from './win95-setup-fixture.mjs';
const { Output } = fixtureOptions(['Output']);
const out = freshEvidence('Output', ['--output', Output]);
const result = await withShortSetupStage(async stage => {
    const {media, patch, setup, env} = await createSetupMedia(stage, out);
    const stdin = path.join(out, 'empty.input'); fs.writeFileSync(stdin, '\r\n');
    const run = await runSetupCommand(setup, [], {out, name: 'ordinary', cwd: media, env, stdin});
    assert.equal(run.exit, 3, 'Empty installation answer must stop after launcher return');
    assert.match(fs.readFileSync(path.join(out, 'ordinary.log'), 'utf8'), /Setup launcher returned 233/);
    const pifFile = path.join(patch, 'TEMP/SETUP.PIF');
    const report = path.join(out, 'ordinary.pif.txt');
    const shown = await runOwned(path.join(patch, 'PIF.EXE'), ['show', pifFile], {stdout: report, timeout: 10000});
    assert.equal(shown.exit, 0);
    const pif = fs.readFileSync(report, 'utf8');
    assert(pif.includes(path.join(media, 'SETUP.EXE')) && !pif.includes('FORCEDOS.EXE'));
    assert(/ \/IS\b/i.test(pif) && !/ \/IW\b/i.test(pif), 'ScanDisk must always be skipped');
    const before = hashFile(pifFile);
    const cases = [];
    for (const version of ['101', '203', '30', '31', '95']) {
        for (const entry of ['APPLY', 'SETUP', 'WIN', 'UNAPPLY']) {
            const script = path.join(repo, 'tools/win' + version + '-setup', entry + '.CMD');
            for (const argument of ['--install', '--prepare-only', '--skip-scandisk', '--inherit-env', 'C:\\WINDOWS']) {
                const name = version + '-' + entry + '-' + cases.length;
                const refused = await runSetupCommand(script, [argument], {out, name, cwd: stage, env, stdin});
                assert.equal(refused.exit, 64, 'Argument accepted: ' + script + ' ' + argument);
                cases.push({version, entry, argument, exit: refused.exit});
            }
        }
    }
    assert.equal(hashFile(pifFile), before);
    return {passed: true, argumentRefusals: cases, unconditionalScanDiskSkip: true, guestExecution: false};
});
writeJson(path.join(out, 'result.json'), {...result, stageRemoved: true});
console.log('PASS unconditional /IS and 100 argument refusals across 20 interactive entrypoints');
