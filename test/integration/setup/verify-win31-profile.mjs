import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { shortScratch, buildFixture, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

const root = freshEvidence('OutputRoot');
const names = ['SCHED.COM', 'FULLKEY.COM', 'RUNA.COM', 'RUNB.COM', 'PROMPT.EXE', 'PAIR.EXE', 'SCHEDULE.EXE', 'INTERACT.EXE'];
const profiles = [];
for (const [index, install] of [path.join(shortScratch, 'W31TEST'), path.join(shortScratch, 'W95 TEST')].entries()) {
    const log = path.join(root, 'build-' + index + '.log');
    const args = ['x86', 'win31-profile', install];
    assert.equal((await buildFixture(args, { stdout: log })).exit, 0, 'Profile build failed: ' + log);
    const receipts = [...fs.readFileSync(log, 'utf8').matchAll(/^NTVDM_PROFILE_BIN=([^\r\n]+)/gm)];
    assert.equal(receipts.length, 1, 'Expected one profile output receipt');
    const cache = fs.realpathSync(receipts[0][1]);
    assert(!profiles.some(profile => profile.cache.toLowerCase() === cache.toLowerCase()), 'Installations used the same cache');
    const files = names.map(name => path.join(cache, name));
    const before = files.map(file => fs.statSync(file, { bigint: true }).mtimeNs);
    const hashes = files.map(hashFile);
    const noop = path.join(root, 'noop-' + index + '.log');
    assert.equal((await buildFixture(args, { stdout: noop })).exit, 0, 'No-op profile build failed: ' + noop);
    assert.deepEqual(files.map(file => fs.statSync(file, { bigint: true }).mtimeNs), before, 'No-op rebuilt a witness');
    const expected = Buffer.from(install + '\\PATCH\\', 'ascii');
    for (const file of files) assert(fs.readFileSync(file).includes(expected), 'Wrong guest path: ' + file);
    profiles.push({ install, cache, files, hashes });
}
const log = path.join(root, 'rejected.log');
assert.notEqual((await buildFixture(['x86', 'win31-profile', 'invalid-relative'], { stdout: log })).exit, 0,
    'Invalid install path accepted');
for (const { files, hashes } of profiles) assert.deepEqual(files.map(hashFile), hashes, 'Later builds changed earlier witnesses');
for (const name of ['verify-win31-setup-modes.mjs', 'verify-win95-launch-matrix.mjs', 'windows-scheduling.mjs']) {
    const caller = fs.readFileSync(path.join(repo, 'test/integration/multitask', name), 'utf8');
    assert.doesNotMatch(caller, /\bnasm(?:\.exe)?\b/i, 'Matrix still invokes the assembler: ' + name);
}
writeJson(path.join(root, 'result.json'), { profiles, invalidPathRejected: true });
console.log('PASS eight matrix witnesses per install path, cached no-op and invalid path rejection');
