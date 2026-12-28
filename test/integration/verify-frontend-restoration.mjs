import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';

const { Observer, Fixture, Report } = fixtureOptions(['Observer', 'Report'], ['Fixture']);
const observer = fs.realpathSync(Observer);
const report = buildOwnedPath(Report);
if (!Fixture) {
    const { buildUnitTargets } = await import('../support/unit/unit-targets.mjs');
    const built = await buildUnitTargets('x64', 'frontend', ['console-frame-failure-test.exe'], report + '.build');
    assert.equal(built.exit, 0, 'Restoration fixture build failed');
}
const image = fs.realpathSync(Fixture ?? path.join(repo,
    'build/.ninja/msvc-x64-release/frontend/console-frame-failure-test.exe'));
const build = fs.realpathSync(path.join(repo, 'build'));
const relative = path.relative(build, image);
assert(relative && !relative.startsWith('..' + path.sep) && relative !== '..' && !path.isAbsolute(relative),
    'Require a build fixture');
const evidence = ['', '.console.txt', '.environment.txt', '.inputs.json', '.stdout.txt', '.stderr.txt'];
assert(evidence.every(suffix => !fs.existsSync(report + suffix)), 'Require fresh restoration evidence');
requirePrivateDesktop(observer, report + '.environment.txt');
const inputs = [observer, image].map(file => ({ file, sha256: hashFile(file) }));
writeJson(report + '.inputs.json', inputs);
const result = await runOwned(observer,
    [image, path.dirname(image), report, '--observation-timeout-ms', '30000', '--restore-failures'], {
        env: { ...process.env, ...ownedDesktop },
        stdout: report + '.stdout.txt', stderr: report + '.stderr.txt', timeout: 40000
    });
assert.equal(result.exit, 0, 'Restoration observer failed');
const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Restoration fixture failed');
assert.match(fs.readFileSync(report + '.console.txt', 'utf8'), /PASS restoration API faults/);
for (const input of inputs) assert.equal(hashFile(input.file), input.sha256, 'Fixture or observer changed: ' + input.file);
console.log('PASS frontend restoration independent API failure matrix');
