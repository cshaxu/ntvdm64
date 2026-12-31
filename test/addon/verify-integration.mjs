import { registry } from './tools-exe/reg/verify-layout.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../support/fixture-process.mjs';

const { Profile, OutputRoot, MediaRoot } = fixtureOptions(['Profile', 'OutputRoot'], ['MediaRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const bin = path.join(repo, 'assets/release');
const tool = name => path.join(bin, name + '.EXE');
async function run(name, script, args, option = '--out') {
    const result = await runOwned(process.execPath, [path.join(repo, 'test', script), ...args, option, path.join(out, name)], {timeout: 300000});
    assert.equal(result.exit, 0, name + ' failed: ' + result.stderr + result.stdout);
    console.log(result.stdout.trimEnd());
}
async function check(name, verify, args) {
    const start = performance.now();
    function remaining(limit = 300000) {
        const left = 300000 - Math.floor(performance.now() - start);
        assert(left > 0, name + ' deadline');
        return Math.min(left, limit);
    }
    const result = await verify([...args, '--out', path.join(out, name)], remaining);
    remaining();
    return result;
}
const reg = (mode, ...args) => check('reg-' + mode, registry, [mode, '--reg', tool('REG'), ...args]);
const relocate = (mode, ...args) => run('relocate-' + mode, 'integration/tools/win-path/verify-relocation.mjs',
    [mode, '--bin', bin, ...args]);

if (Profile === 'media-win9x') {
    assert(MediaRoot);
    await run(Profile, 'integration/boot-media/verify-media.mjs',
        ['--media-root', MediaRoot], '--run-root');
} else {
    assert(!MediaRoot && Profile === 'win9x');
    const system = path.join(process.env.NTVDM_TEMP, 'fixtures/vdmboot/95/WINDOWS');
    const inputs = ['SYSTEM.DAT', 'USER.DAT'];
    const original = inputs.map(file => hashFile(path.join(system, file)));
    for (const file of inputs) fs.copyFileSync(path.join(system, file), path.join(out, file));
    const hive = path.join(out, inputs[0]);
    await reg('space', '--system', hive);
    const proof = await reg('batch', '--win95', out);
    await relocate('multisz', '--system', hive, '--root-proof', JSON.stringify(proof));
    await reg('malformed', '--system', hive);
    assert.deepEqual(inputs.map(file => hashFile(path.join(system, file))), original);
}
