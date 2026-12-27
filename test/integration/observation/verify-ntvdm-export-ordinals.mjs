import assert from 'node:assert/strict';
import fs from 'node:fs';
import { readObservationCsv } from './performance-evidence.mjs';
import { namedExports, readPe } from '../../support/pe-image.mjs';


try {
    const [image, contract, retired = ''] = process.argv.slice(2);
    assert(process.argv.length === 4 || process.argv.length === 5,
        'Usage: verify-ntvdm-export-ordinals.mjs IMAGE CONTRACT [RETIRED_ORDINALS]');
    const expected = new Map(), numbers = new Set();
    for (const { name, ordinal } of readObservationCsv(contract)) {
        const number = Number(ordinal);
        assert(name && /^\d+$/.test(ordinal ?? '') && number >= 1 && number <= 65535 &&
            !numbers.has(number) && !expected.has(name), 'Invalid or duplicate contract: ' + name + ' ' + ordinal);
        expected.set(name, number);
        numbers.add(number);
    }
    assert(expected.size, 'Empty export contract');
    const pe = readPe(fs.readFileSync(image));
    const actual = namedExports(pe);
    assert.equal(actual.size, expected.size, 'Named export count');
    const directory = pe.locate(pe.directory(0).rva, 40).offset;
    const base = pe.bytes.readUInt32LE(directory + 16);
    const count = pe.bytes.readUInt32LE(directory + 20);
    const addresses = pe.locate(pe.bytes.readUInt32LE(directory + 28), 4 * count).offset;
    if (/ntvdm[.]exe$/i.test(image)) {
        const privateSlots = [];
        for (let slot = 0; slot < count; ++slot)
            if (!numbers.has(base + slot) && pe.bytes.readUInt32LE(addresses + 4 * slot))
                privateSlots.push(base + slot);
        assert.deepEqual(privateSlots, [16, 261, 262, 276, 324], 'Private ordinal-only exports');
    }
    for (const field of retired.split(',').filter(Boolean)) {
        const ordinal = Number(field);
        assert(Number.isInteger(ordinal) && ordinal > 0, 'Invalid retired ordinal: ' + field);
        assert(ordinal < base || ordinal >= base + count ||
            pe.bytes.readUInt32LE(addresses + 4 * (ordinal - base)) === 0,
        'Retired ordinal resolves: ' + ordinal);
    }
    for (const [name, ordinal] of expected) {
        const found = actual.get(name)?.ordinal;
        if (found !== ordinal) {
            console.error('FAIL ' + name + ': expected ' + ordinal + ', got ' + (found ?? 'missing'));
            process.exitCode = 1;
        }
    }
    if (!process.exitCode) console.log('PASS PE ordinals for ' + image + ': ' + actual.size + ' named exports');
} catch (error) {
    console.error('FAIL PE export check: ' + error.message);
    process.exitCode = 1;
}
