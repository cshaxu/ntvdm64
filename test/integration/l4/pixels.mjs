import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, writeJson } from '../../support/fixture-process.mjs';

// The probe paints 32 white pixels, then inverts one span per row.
export function verifyPixels(file, logs, label, flags) {
    const actual = fs.readFileSync(file);
    const expected = Buffer.alloc(32 * 32 * 4);
    for (let i = 0; i < expected.length; i += 4) expected.writeUInt32LE(0xffffff, i);
    let row = 0;
    for (const width of [1, 2, 3, 8]) {
        for (let start = 8; start < 16; start++) {
            const offset = (row++ * 32 + start) * 4;
            expected.fill(0, offset, offset + width * 4);
        }
    }
    const witness = path.join(logs, label + '-pixels.bin');
    fs.writeFileSync(witness, actual, { flag: 'wx' });
    assert.deepEqual(actual, expected, label + ' PATINVERT');
    writeJson(path.join(logs, 'patinvert.json'), {
        variant: label, flags, rectangles: row, pixels: actual.length / 4, sha256: hashFile(witness), passed: true
    });
}
