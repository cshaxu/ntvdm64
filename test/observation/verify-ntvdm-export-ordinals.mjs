import assert from 'node:assert/strict';
import fs from 'node:fs';
import { readObservationCsv } from './performance-evidence.mjs';
import { namedExports, readPe } from './pe-image.mjs';


try {
    const [image, contract] = process.argv.slice(2);
    assert.equal(process.argv.length, 4, 'Usage: verify-ntvdm-export-ordinals.mjs IMAGE CONTRACT');
    const expected = new Map(), numbers = new Set();
    for (const { name, ordinal } of readObservationCsv(contract)) {
        const number = Number(ordinal);
        assert(name && /^\d+$/.test(ordinal ?? '') && number >= 1 && number <= 65535 &&
            !numbers.has(number) && !expected.has(name), 'Invalid or duplicate contract: ' + name + ' ' + ordinal);
        expected.set(name, number);
        numbers.add(number);
    }
    assert(expected.size, 'Empty export contract');
    const actual = namedExports(readPe(fs.readFileSync(image)));
    for (const [name, ordinal] of expected) {
        const found = actual.get(name)?.ordinal;
        if (found !== ordinal) {
            console.error('FAIL ' + name + ': expected ' + ordinal + ', got ' + (found ?? 'missing'));
            process.exitCode = 1;
        }
    }
    if (!process.exitCode) console.log('PASS NTVDM PE ordinals: ' + expected.size + ' contract entries, ' + actual.size + ' named exports');
} catch (error) {
    console.error('FAIL NTVDM PE export check: ' + error.message);
    process.exitCode = 1;
}
