import assert from 'node:assert/strict';
import fs from 'node:fs';
import { fixtureOptions, hashFile } from '../../support/fixture-process.mjs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

export function inspectMouseDriver(file, snapshot) {
    const driver = fs.realpathSync(file);
    const bytes = fs.readFileSync(driver);
    function span(offset, size, limit = bytes.length) {
        assert(offset >= 0 && size >= 0 && offset + size <= limit && limit <= bytes.length,
            'Truncated NE region at ' + offset);
    }
    function word(offset) {
        span(offset, 2);
        return bytes.readUInt16LE(offset);
    }
    span(0, 64);
    assert.equal(bytes.toString('ascii', 0, 2), 'MZ');
    const neOffset = bytes.readUInt32LE(60);
    span(neOffset, 64);
    assert.equal(bytes.toString('ascii', neOffset, neOffset + 2), 'NE');
    const offset = field => neOffset + word(neOffset + field);
    const shift = word(neOffset + 50);
    assert(shift <= 16, 'Invalid segment alignment');
    const segmentCount = word(neOffset + 28);
    const segments = Array.from({ length: segmentCount }, (_, index) => {
        const at = offset(34) + index * 8;
        span(at, 8);
        const start = word(at) * 2 ** shift;
        const length = word(at + 2) || 65536;
        span(start, length);
        return { number: index + 1, offset: start, length, flags: word(at + 4) };
    });

    let cursor = offset(4);
    const end = cursor + word(neOffset + 6);
    span(cursor, end - cursor);
    let ordinal = 1;
    const entries = [];
    while (cursor < end) {
        const count = bytes[cursor++];
        if (!count) break;
        span(cursor, 1, end);
        const segmentType = bytes[cursor++];
        for (let index = 0; index < count; ++index, ++ordinal) {
            if (!segmentType) continue;
            const movable = segmentType === 255;
            span(cursor, movable ? 6 : 3, end);
            if (movable) assert.equal(word(cursor + 1), 0x3fcd, 'Invalid movable entry');
            const segment = movable ? bytes[cursor + 3] : segmentType;
            const entryOffset = word(cursor + (movable ? 4 : 1));
            assert(segments[segment - 1] && entryOffset < segments[segment - 1].length, 'Entry outside segment');
            const code = segments[segment - 1];
            const firstBytes = bytes.subarray(code.offset + entryOffset,
                code.offset + Math.min(entryOffset + 24, code.length)).toString('hex').match(/../g).join(' ');
            entries.push({ ordinal, segment, offset: entryOffset, flags: bytes[cursor], firstBytes });
            cursor += movable ? 6 : 3;
        }
    }
    function names(start, limit) {
        const rows = [];
        span(start, limit - start);
        while (start < limit) {
            const size = bytes[start++];
            if (!size) break;
            span(start, size + 2, limit);
            rows.push({ name: bytes.toString('ascii', start, start + size), ordinal: word(start + size) });
            start += size + 2;
        }
        return rows;
    }
    const imports = Array.from({ length: word(neOffset + 30) }, (_, index) => {
        const nameOffset = word(offset(40) + index * 2);
        assert(nameOffset, 'Absent NE module name');
        const start = offset(42) + nameOffset;
        span(start, 1);
        span(start + 1, bytes[start]);
        return bytes.toString('ascii', start + 1, start + 1 + bytes[start]);
    });
    const nonresidentStart = bytes.readUInt32LE(neOffset + 44);
    const vectors = [];
    if (snapshot) {
        const memory = fs.readFileSync(snapshot);
        const hex = (value, size) => value.toString(16).toUpperCase().padStart(size, '0');
        for (const vector of [0x0a, 0x33, 0x71]) {
            const start = vector * 4;
            assert(memory.length >= start + 4, 'Truncated IVT snapshot');
            vectors.push({ interrupt: 'INT' + hex(vector, 2),
                address: hex(memory.readUInt16LE(start + 2), 4) + ':' + hex(memory.readUInt16LE(start), 4) });
        }
    }
    return { kind: 'read-only NE and IVT audit', driver, sha256: hashFile(driver), neOffset,
        neVersion: word(neOffset + 62), neFlags: word(neOffset + 12), automaticDataSegment: word(neOffset + 14),
        segments, entries, imports, residentNames: names(offset(38), offset(40)),
        nonresidentNames: names(nonresidentStart, nonresidentStart + word(neOffset + 32)), vectors };
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const { Driver, Snapshot } = fixtureOptions(['Driver'], ['Snapshot']);
    console.log(JSON.stringify(inspectMouseDriver(Driver, Snapshot), null, 2));
}
