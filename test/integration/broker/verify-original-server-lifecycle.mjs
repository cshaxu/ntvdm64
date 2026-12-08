import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../../observation/fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers } from '../../observation/guest-archive.mjs';

const { Fixture, BuildRoot } = fixtureOptions(['Fixture', 'BuildRoot']);
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const fixture = fs.realpathSync(Fixture);
const media = copyVerifiedGuestArchiveMembers(root, [
    ['WINNT/SYSTEM32/MEM.EXE', 'MEM.EXE'],
    ['WINNT/WRITE.EXE', 'system32/WRITE.EXE'],
    ['WINNT/SYSTEM32/KRNL386.EXE', 'system32/KRNL386.exe']
]);
const stdout = path.join(root, 'stdout.txt');
const stderr = path.join(root, 'stderr.txt');
const result = await runOwned(fixture, [], {
    cwd: root, stdout, stderr, timeout: 30000
});
writeJson(path.join(root, 'result.json'), {
    fixture, sha256: hashFile(fixture), pid: result.pid, exit: result.exit, media
});
process.stdout.write(fs.readFileSync(stdout, 'utf8'));
if (result.exit !== 0) process.stderr.write(fs.readFileSync(stderr, 'utf8'));
assert.equal(result.exit, 0, 'Original server lifecycle fixture failed');
