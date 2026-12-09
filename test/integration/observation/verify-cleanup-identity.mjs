import assert from 'node:assert/strict';
import { randomUUID } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { freshEvidence, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { readPackageIdentity } from './runtime-package.mjs';

const evidence = freshEvidence('OutputRoot');
const reader = path.join(repo, 'build/.ninja/build-tools/ntvdm-package-id.exe');
const fixture = path.join(evidence, 'identity.exe');
const identity = randomUUID();
const [first, second, third, ...rest] = identity.split('-');
const reverseBytes = value => value.match(/../g).reverse().join('');
const expected = [first, second, third].map(reverseBytes).concat(rest).join('').toUpperCase();

try {
    assert.equal(readPackageIdentity(fixture), null, 'Missing image accepted');
    fs.copyFileSync(reader, fixture, fs.constants.COPYFILE_EXCL);
    assert.equal(readPackageIdentity(fixture), null, 'Unstamped image accepted');
    const stamped = await runOwned(reader, [identity, fixture], { stdout: path.join(evidence, 'stamp.log') });
    assert.equal(stamped.exit, 0, 'Fixture identity stamping failed');
    const before = hashFile(fixture);
    assert.equal(readPackageIdentity(fixture), expected, 'Identity bytes mismatch');
    assert.equal(hashFile(fixture), before, 'Identity read changed image');
    console.log('PASS native identity lookup, missing/unstamped rejection and read-only bytes');
} finally {
    if (fs.existsSync(fixture)) fs.unlinkSync(fixture);
}
