import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers } from '../observation/guest-archive.mjs';

const { Case, Fixture, BuildRoot } = fixtureOptions(['Case', 'Fixture', 'BuildRoot']);
assert(['classifier', 'lifecycle'].includes(Case), 'Expected classifier or lifecycle');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const fixture = fs.realpathSync(Fixture);
const classifier = Case === 'classifier';
const executable = classifier ? path.join(root, 'original-classifier.exe') : fixture;
if (classifier) {
    fs.copyFileSync(fixture, executable);
    for (const suffix of ['COM', 'pif', 'exe', 'bin']) {
        fs.writeFileSync(path.join(root, 'suffix.' + suffix), Buffer.alloc(64, 65));
    }
}
const mem = ['WINNT/SYSTEM32/MEM.EXE', 'MEM.EXE'];
const media = classifier ? copyVerifiedGuestArchiveMembers(path.join(root, 'media'), [
    mem, ['WINNT/SYSTEM32/COMMAND.COM', 'COMMAND.COM'], ['WINNT/EDIT.COM', 'EDIT.COM'], ['WINNT/WRITE.EXE', 'WRITE.EXE']
]) : copyVerifiedGuestArchiveMembers(root, [
    mem, ['WINNT/WRITE.EXE', 'system32/WRITE.EXE'], ['WINNT/SYSTEM32/KRNL386.EXE', 'system32/KRNL386.exe']
]);
const stdout = path.join(root, 'stdout.txt');
const stderr = path.join(root, 'stderr.txt');
const result = await runOwned(executable, classifier ? media.map(row => row.path) : [], {
    cwd: root, stdout, stderr, timeout: classifier ? 15000 : 30000
});
writeJson(path.join(root, 'result.json'), {
    fixture, sha256: hashFile(executable), pid: result.pid, exit: result.exit, media
});
process.stdout.write(fs.readFileSync(stdout, 'utf8'));
if (result.exit !== 0) process.stderr.write(fs.readFileSync(stderr, 'utf8'));
assert.equal(result.exit, 0, Case + ' fixture failed');
