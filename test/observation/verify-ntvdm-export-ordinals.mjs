import assert from 'node:assert/strict';
import fs from 'node:fs';
import { readObservationCsv } from './performance-evidence.mjs';

function readExports(image) {
    const bytes = fs.readFileSync(image);
    assert.equal(bytes.readUInt16LE(0), 0x5a4d, 'Not an MZ image');
    const pe = bytes.readUInt32LE(0x3c);
    assert.equal(bytes.readUInt32LE(pe), 0x4550, 'Not a PE image');
    const optional = pe + 24;
    const magic = bytes.readUInt16LE(optional);
    assert(magic === 0x10b || magic === 0x20b, 'Unknown PE optional header');
    const directory = optional + (magic === 0x10b ? 96 : 112);
    const sectionTable = optional + bytes.readUInt16LE(pe + 20);
    assert(directory + 8 <= sectionTable && bytes.readUInt32LE(directory - 4) >= 1, 'Missing PE export data directory');

    const sections = Array.from({ length: bytes.readUInt16LE(pe + 6) }, (_, index) => {
        const section = sectionTable + index * 40;
        return { virtual: bytes.readUInt32LE(section + 12), length: bytes.readUInt32LE(section + 16),
            raw: bytes.readUInt32LE(section + 20) };
    });
    function locate(rva, length) {
        const section = sections.find(row => rva >= row.virtual && rva - row.virtual < row.length);
        assert(section, 'RVA outside file-backed section: 0x' + rva.toString(16));
        const offset = section.raw + rva - section.virtual;
        assert(offset + length <= bytes.length && rva - section.virtual + length <= section.length,
            'PE export data exceeds file-backed section');
        return { offset, end: Math.min(section.raw + section.length, bytes.length) };
    }

    const exportRva = bytes.readUInt32LE(directory);
    assert(exportRva, 'No PE export directory');
    const header = locate(exportRva, 40).offset;
    const base = bytes.readUInt32LE(header + 16);
    const functions = bytes.readUInt32LE(header + 20);
    const count = bytes.readUInt32LE(header + 24);
    const addresses = locate(bytes.readUInt32LE(header + 28), functions * 4).offset;
    const names = locate(bytes.readUInt32LE(header + 32), count * 4).offset;
    const ordinals = locate(bytes.readUInt32LE(header + 36), count * 2).offset;
    const exports = new Map();
    for (let index = 0; index < count; ++index) {
        const { offset, end } = locate(bytes.readUInt32LE(names + index * 4), 1);
        const zero = bytes.indexOf(0, offset);
        assert(zero > offset && zero < end, 'Unterminated or empty export name');
        const nameBytes = bytes.subarray(offset, zero);
        assert(nameBytes.every(byte => byte <= 0x7f), 'Non-ASCII PE export name');
        const name = nameBytes.toString('ascii');
        const slot = bytes.readUInt16LE(ordinals + index * 2);
        assert(slot < functions && bytes.readUInt32LE(addresses + slot * 4) && !exports.has(name),
            'Invalid or duplicate PE export: ' + name);
        exports.set(name, base + slot);
    }
    return exports;
}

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
    const actual = readExports(image);
    for (const [name, ordinal] of expected) {
        if (actual.get(name) !== ordinal) {
            console.error('FAIL ' + name + ': expected ' + ordinal + ', got ' + (actual.get(name) ?? 'missing'));
            process.exitCode = 1;
        }
    }
    if (!process.exitCode) console.log('PASS NTVDM PE ordinals: ' + expected.size + ' contract entries, ' + actual.size + ' named exports');
} catch (error) {
    console.error('FAIL NTVDM PE export check: ' + error.message);
    process.exitCode = 1;
}
