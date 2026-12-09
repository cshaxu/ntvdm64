import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo } from '../../../support/fixture-process.mjs';
import { readGuestArchiveMember } from '../../observation/guest-archive.mjs';

function table(bytes) {
    assert.equal(bytes.toString('ascii', 0, 2), 'MZ');
    const header = bytes.readUInt16LE(8) * 16;
    assert.equal(bytes.toString('ascii', header + 10, header + 18), 'SETVERXX');
    const start = header + bytes.readUInt32LE(header + 20);
    const end = start + bytes.readUInt16LE(header + 24);
    assert(start > 0 && start < end && end <= bytes.length, 'Invalid SETVER table bounds');
    let cursor = start;
    const entries = new Map();
    while (bytes[cursor]) {
        const size = bytes[cursor++];
        assert(size <= 12 && cursor + size + 2 < end, 'Malformed SETVER entry');
        const name = bytes.toString('ascii', cursor, cursor + size);
        assert(!entries.has(name), 'Duplicate SETVER entry: ' + name);
        cursor += size;
        entries.set(name, [bytes[cursor++], bytes[cursor++]]);
    }
    return { start, end, entries };
}

const { Win101, Win203, Win95 } = fixtureOptions(['Win101', 'Win203'], ['Win95']);
const source = path.join(repo, 'assets/release/SETVER.EXE');
const original = fs.readFileSync(source);
const original_sha256 = hashFile(source);
assert.equal(original_sha256, '3F31A33A1D3C77906E6FC509D7A1152F122892C02BBF060E541F34DD85258EAB');
assert(original.equals(readGuestArchiveMember('WINNT/SYSTEM32/SETVER.EXE')));
const base = table(original);
const cases = [
    [Win101, { 'WIN100.BIN': [3, 30] }],
    [Win203, { 'WIN200.BIN': [3, 20] }]
];
// Win95 now uses COMPAT95. Accept an older private SETVER copy for historical checks.
if (Win95) cases.push([Win95, { 'WIN.COM': [7, 0], 'VMM32.VXD': [7, 0] }]);

const copies = cases.map(([file, overrides]) => {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.length, original.length);
    assert(bytes.subarray(0, base.start).equals(original.subarray(0, base.start)) &&
        bytes.subarray(base.end).equals(original.subarray(base.end)), 'Changes outside the SETVER table: ' + file);
    const configured = table(bytes);
    assert.equal(configured.start, base.start);
    assert.equal(configured.end, base.end);
    assert.deepEqual(configured.entries, new Map([...base.entries, ...Object.entries(overrides)]));
    return { path: file, sha256: hashFile(file), overrides, only_table_changed: true };
});
console.log(JSON.stringify({ original_sha256, table_offset: base.start, table_size: base.end - base.start, copies }, null, 2));
