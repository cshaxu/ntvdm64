import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

const root = freshEvidence('OutputRoot');
async function build(arch, target, name) {
    const result = await buildFixture([arch, target], {
        stdout: path.join(root, name + '.log'), stderr: path.join(root, name + '.err')
    });
    assert.equal(result.exit, 0, name + ' failed');
}
await build('x86', 'console-contracts', 'console-build');
await build('x64', 'observation-tools', 'observer-build');
const cases = [];
for (const name of ['console-display-toggle', 'console-input-contract']) {
    const exe = path.join(repo, 'build/.ninja/msvc-x86-release/worker', name + '.exe');
    const report = path.join(root, name + '.txt');
    const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');
    const result = await runOwned(observer, [exe, path.dirname(exe), report, '--observation-timeout-ms', '15000'], {
        stdout: path.join(root, name + '.observer.stdout'), stderr: path.join(root, name + '.observer.stderr'),
        env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1' }
    });
    assert.equal(result.exit, 0, 'Observer failed: ' + name);
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Console fixture failed: ' + name);
    cases.push({ name, architecture: 'x86', exit: 0, sha256: hashFile(exe) });
}
writeJson(path.join(root, 'result.json'), { exit: 0, cases, scope: 'Native Console cells/input; no guest GUI acceptance' });
console.log('PASS native console contracts');
