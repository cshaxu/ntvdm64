import { privateDesktop, hiddenStartup } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { OutputRoot, Suite = 'console' } = fixtureOptions(['OutputRoot'], ['Suite']);
assert(['console', 'frame-codepage'].includes(Suite), 'Unknown console suite: ' + Suite);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
async function build(arch, target, name) {
    const result = await buildFixture([arch, target], {
        stdout: path.join(root, name + '.log'), stderr: path.join(root, name + '.err')
    });
    assert.equal(result.exit, 0, name + ' failed');
}
await build('x64', 'observation-tools', 'observer-build');
const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');
const cases = [];
async function verify(name, architecture, component, image, assertions) {
    const exe = path.join(repo, 'build/.ninja/msvc-' + architecture + '-release', component, image + '.exe');
    const report = path.join(root, name + '.txt');
    const args = [exe, path.dirname(exe), report, '--observation-timeout-ms', assertions ? '30000' : '15000'];
    if (assertions) args.push(assertions);
    const sha256 = hashFile(exe);
    const result = await runOwned(observer, args, {
        stdout: path.join(root, name + '.observer.stdout'), stderr: path.join(root, name + '.observer.stderr'),
        env: { ...process.env, ...privateDesktop, ...hiddenStartup }, timeout: 60000
    });
    assert.equal(result.exit, 0, 'Observer failed: ' + name);
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Console fixture failed: ' + name);
    const witness = assertions && fs.readFileSync(assertions, 'utf8').trim();
    if (assertions) assert.match(witness, /^FRAME-CODEPAGE checks=[1-9]\d* failures=0 production-import=yes repeated-frame=yes$/m);
    assert.equal(hashFile(exe), sha256, 'Fixture changed during observation: ' + name);
    cases.push({ name, architecture, exit: 0, observerPid: result.pid, sha256, witness });
}

if (Suite === 'frame-codepage') {
    for (const [architecture, component] of [['x86', 'worker'], ['x64', 'frontend']]) {
        await build(architecture, 'frame-codepage', architecture + '-build');
        await verify(architecture, architecture, component, 'frontend-frame-codepage-test',
            path.join(root, architecture + '-frame.txt'));
    }
} else {
    await build('x86', 'console-contracts', 'console-build');
    await verify('console-input-contract', 'x86', 'worker', 'console-input-contract');
}
writeJson(path.join(root, 'result.json'), { exit: 0, cases, scope: Suite });
console.log('PASS ' + Suite);
