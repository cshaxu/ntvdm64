import { shortPattern } from '../../support/output-path.mjs';
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';

// Only the integration staging helpers may retire files in a fresh private copy.
export function retireCopiedDrivers(patch) {
    const actual = fs.realpathSync(patch);
    assert.match(actual, new RegExp(String.raw`^${shortPattern}\\[a-z0-9_.-]+\\(?:(?:drivec\\)?WINDOWS\\)?PATCH$`, 'i'));
    assert.equal(actual.toLowerCase(), path.resolve(patch).toLowerCase());
    for (const file of ['compat95.sys','rmmcmp95.386','ioscmp95.386','pdbcmp95.386',
        'fatcmp95.sys','fatcmp95.dll','lfncmp95.386','lfncmp95.dll','tmrcmp98.386','tmrcmp98.dll']) {
        const old = path.join(patch, file);
        if (fs.existsSync(old)) fs.unlinkSync(old);
    }
}
