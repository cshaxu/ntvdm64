import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { BuildRoot, Target, Architecture = 'x86' } = fixtureOptions(['BuildRoot', 'Target'], ['Architecture']);
const targets = ['window-render', 'worker-primitives', 'worker-primitives-high-resolution'];
assert(Target === 'all' || targets.includes(Target), 'Unknown native measurement');
assert(['x86', 'x64'].includes(Architecture), 'Unknown architecture');
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const results = [];
for (const name of Target === 'all' ? targets : [Target]) {
    const root = Target === 'all' ? path.join(out, name) : out;
    if (root !== out) fs.mkdirSync(root);
    const image = path.join(root, name + '.exe');
    const cmd = process.env.ComSpec || 'cmd.exe';
    const args = ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'tools/build-fixtures.cmd'), [Architecture, name])];
    for (const [phase, file, argv] of [['build', cmd, args], ['measure', image, []]]) {
        if (phase === 'measure') fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-' + Architecture, name + '.exe'), image);
        const timeout = 180000;
        const receipt = await runOwned(file, argv, { stdout: path.join(root, phase + '.stdout'),
            stderr: path.join(root, phase + '.stderr'), windowsVerbatimArguments: phase === 'build', timeout });
        writeJson(path.join(root, phase + '.owner.json'), { ...receipt, file, args: argv, timeout });
        fs.writeFileSync(path.join(root, phase + '.exit'), String(receipt.exit) + '\n');
        assert.equal(receipt.exit, 0, name + ' ' + phase + ' failed');
    }
    const measured = path.join(root, 'measure.stdout');
    assert(fs.statSync(measured).size > 0, 'Native measurement produced no results');
    fs.copyFileSync(measured, path.join(root, 'results.txt'));
    results.push({ target: name, architecture: Architecture, sha256: hashFile(image) });
    console.log('PASS ' + Architecture + ' ' + name);
}
writeJson(path.join(out, 'result.json'), results);
