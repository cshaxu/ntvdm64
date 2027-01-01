import { registry } from './tools-exe/reg/verify-layout.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../support/fixture-process.mjs';

const { OutputRoot } = fixtureOptions(['OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const bin = path.join(repo, 'assets/release/addon.tools');
const system = path.join(process.env.NTVDM_TEMP, 'fixtures/vdmboot/95/WINDOWS');
const inputs = ['SYSTEM.DAT', 'USER.DAT'];
const original = inputs.map(file => hashFile(path.join(system, file)));
for (const file of inputs) fs.copyFileSync(path.join(system, file), path.join(out, file));
const hive = path.join(out, inputs[0]);
const reg = (mode, ...args) => registry([mode, '--reg', path.join(bin, 'REG.EXE'),
    ...args, '--out', path.join(out, 'reg-' + mode)], limit => limit);
await reg('space', '--system', hive);
const proof = await reg('batch', '--win95', out);
const result = await runOwned(process.execPath, [
    path.join(repo, 'test/integration/tools/win-path/verify-relocation.mjs'),
    'multisz', '--bin', bin, '--system', hive, '--root-proof', JSON.stringify(proof),
    '--out', path.join(out, 'relocate-multisz')
], {timeout: 300000});
assert.equal(result.exit, 0, result.stderr + result.stdout);
console.log(result.stdout.trimEnd());
await reg('malformed', '--system', hive);
assert.deepEqual(inputs.map(file => hashFile(path.join(system, file))), original);
