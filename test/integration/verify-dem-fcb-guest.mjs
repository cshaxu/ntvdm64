import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { RuntimeRoot, Observer, OutputRoot } = fixtureOptions(['RuntimeRoot', 'Observer', 'OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const built = await buildFixture(['x86', 'guest-api'], { stdout: path.join(out, 'build.log') });
assert.equal(built.exit, 0, 'FCB guest probe assembly failed');
const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/api');
const inputs = ['FCBTEST.COM', 'AAA.TST', 'BBB.TST', 'CCC.TST']
    .map(name => ({ file: path.join(cache, name), name, sha256: hashFile(path.join(cache, name)) }));
writeJson(path.join(out, 'inputs.json'), inputs);
await withPhysicalRuntimeStage(RuntimeRoot, observer, async (root, binary) => {
    saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const guest = path.join(root, 'tests/DFCB01');
    for (const input of inputs) assert.equal(hashFile(path.join(guest, input.name)), input.sha256);
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1', MVDM_OBSERVER_MILESTONE_INPUT: '1' });
    const report = path.join(out, 'guest.txt');
    const args = [path.join(binary, 'run16.exe'), guest, report, '--wait',
        path.join(guest, 'FCBTEST.COM'), '--observation-timeout-ms', '20000'];
    const result = await runOwned(observer, args, { cwd: guest, env, timeout: 30000,
        stdout: path.join(out, 'observer.stdout'), stderr: path.join(out, 'observer.stderr') });
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000025'),
        'FCB probe did not return its direct receipt 37');
    const witness = path.join(guest, 'TRACE.BIN');
    const data = fs.readFileSync(witness);
    assert(data.length === 40 && data.toString('ascii', 0, 4) === 'FCB1');
    assert.deepEqual(data.subarray(4, 7), Buffer.of(3, 255, 255), 'Wrong FCB count or end/missing status');
    const names = [7, 18, 29].map(offset => data.toString('ascii', offset, offset + 11));
    assert.deepEqual([...names].sort(), ['AAA     TST', 'BBB     TST', 'CCC     TST']);
    fs.copyFileSync(witness, path.join(out, 'TRACE.BIN'), fs.constants.COPYFILE_EXCL);
    writeJson(path.join(out, 'result.json'), { result: 'PASS', names, probeExit: 37, probeSha256: inputs[0].sha256,
        scope: 'Guest INT21 FCB first, next, end, missing and direct completion' });
}, { freshPackageIdentity: true, testSubdirectory: 'DFCB01', testFiles: inputs.map(row => row.file), retireOwnedUsers: true });
console.log('DEM-FCB-GUEST-PASS: 3 unique names, EOF and missing FF, direct receipt 37');
