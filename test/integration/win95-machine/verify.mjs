import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson }
    from '../../observation/fixture-process.mjs';

const { Case, SdkArchive, OutputRoot, Rmm } = fixtureOptions(['Case', 'SdkArchive', 'OutputRoot'], ['Rmm']);
assert(Case === 'rmm' || Case === 'ios', 'Expected rmm or ios');
assert.equal(Boolean(Rmm), Case === 'rmm', 'Specify original RMM.PDR only for the rmm test');
const original = Rmm && fs.realpathSync(Rmm);
const originalHash = original && hashFile(original);
if (original) {
    assert.equal(originalHash, '209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0',
        'Expected the admitted original RMM.PDR');
}
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const archive = fs.realpathSync(SdkArchive);
const script = path.join(repo, 'tools/test/build-win95-machine-tests.cmd');
const build = await runOwned(process.env.ComSpec || 'cmd.exe',
    ['/d', '/v:off', '/s', '/c', cmdLine(script, [archive, Case])],
    { stdout: path.join(out, 'build.txt'), stderr: path.join(out, 'build.stderr'), windowsVerbatimArguments: true,
        timeout: 180000 });
assert.equal(build.exit, 0, 'Machine fixture build failed: ' + path.join(out, 'build.txt'));
const cache = path.join(repo, 'build/.ninja/win95-machine-tests');
const tester = path.join(cache, 'win95-machine-tests.exe');
const payload = path.join(cache, Case + '.bin');
const report = path.join(out, 'test.txt');
const execution = await runOwned(tester, [Case, payload, ...(original ? [original] : [])],
    { stdout: report, stderr: report + '.err', timeout: 30000 });
assert.equal(execution.exit, 0, 'Instruction fixture failed: ' + report + '.err');
if (original) assert.equal(hashFile(original), originalHash, 'Original RMM changed');
const result = fs.readFileSync(report, 'utf8').trim();
const details = Case === 'ios' ? JSON.parse(result) : undefined;
if (details) assert.equal(details.result, 'pass');
else assert.match(result, /^PASS real adapter instructions:/);
writeJson(path.join(out, 'receipt.json'), { case: Case, sdkArchiveSha256: hashFile(archive),
    fixtureSha256: hashFile(tester), payloadSha256: hashFile(payload), originalSha256: originalHash || undefined,
    build, execution, result: details ?? result });
console.log(result);
