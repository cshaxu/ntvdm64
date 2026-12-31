import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes } from '../../support/fixture-process.mjs';

export function verifyUserProfile(RepositoryRoot, GuestUser) {
    const profile = JSON.parse(fs.readFileSync(path.join(RepositoryRoot, 'docs/etc/evidence/t485-s1/n023-user-guest-exports.json'), 'utf8'));
    const bytes = fs.readFileSync(GuestUser);
    assert.equal(hashBytes(bytes), profile.sha256.toUpperCase(), 'Unexpected XP USER.EXE identity');
    assert.deepEqual(profile.exports.map(entry => entry.ordinal), [32, 46, 58, 157, 263]);
    for (const field of profile.exports) {
        const { fileOffset, hex, offset, jumpTarget, targetHex, ordinal } = field;
        assert(Number.isInteger(fileOffset) && fileOffset >= 0 && /^(?:[\da-f]{2})+$/i.test(hex), 'Invalid profile field: ' + field.name);
        assert.equal(bytes.subarray(fileOffset, fileOffset + hex.length / 2).toString('hex').toLowerCase(),
            hex.toLowerCase(), 'XP USER export differs: ' + field.name);
        checkThunk(bytes, fileOffset, ordinal, fileOffset - offset + jumpTarget, targetHex);
    }
    // Additional offsets belong to this exact, hash-verified XP image.
    for (const [ordinal, fileOffset] of [[17, 0x572b], [179, 0x50dc], [180, 0x57ff]])
        checkThunk(bytes, fileOffset, ordinal);
    return profile;
}

function checkThunk(bytes, entry, ordinal, expected, targetHex) {
    // USER.EXE wrapper restores DX/BP then jumps to the WOW16Call stub.
    const branch = bytes.subarray(entry, entry + 48).indexOf(Buffer.from([0x5a, 0x5d, 0xe9]));
    assert(branch >= 0, 'No thunk jump for USER @' + ordinal);
    const next = entry + branch + 5;
    const target = next + bytes.readInt16LE(next - 2);
    if (targetHex) {
        assert.equal(target, expected);
        assert.equal(bytes.subarray(target, target + targetHex.length / 2).toString('hex'), targetHex);
    }
    // push argument size, push zero, push USER ordinal, far call.
    assert.equal(bytes[target], 0x6a);
    assert.deepEqual(bytes.subarray(target + 2, target + 9),
        Buffer.from([0x68, 0, 0, 0x68, ordinal & 255, ordinal >> 8, 0x9a]));
}
