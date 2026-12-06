import assert from 'node:assert/strict';
import fs from 'node:fs';

export function openNeImage(file) {
    const source = fs.realpathSync(file);
    const bytes = fs.readFileSync(source);
    function span(offset, length, end = bytes.length) {
        assert(offset >= 0 && length >= 0 && offset + length <= end && end <= bytes.length,
            'Invalid NE file extent at ' + offset);
    }
    function word(offset) {
        span(offset, 2);
        return bytes.readUInt16LE(offset);
    }
    function dword(offset) {
        span(offset, 4);
        return bytes.readUInt32LE(offset);
    }
    span(0, 64);
    assert.equal(word(0), 0x5a4d, 'Expected MZ/NE image');
    const header = dword(60);
    span(header, 64);
    assert.equal(word(header), 0x454e, 'Expected NE signature');
    const table = field => header + word(header + field);
    function countedAscii(offset, end = bytes.length) {
        span(offset, 1, end);
        const length = bytes[offset];
        span(offset + 1, length, end);
        return bytes.toString('ascii', offset + 1, offset + 1 + length);
    }
    function segment(number) {
        assert(Number.isInteger(number) && number >= 1 && number <= word(header + 28), 'Invalid segment number');
        const shift = word(header + 50);
        assert(shift <= 16, 'Unsupported segment alignment');
        const record = table(34) + 8 * (number - 1);
        span(record, 8);
        // Do not use a JavaScript bit shift, which truncates to a signed 32-bit value.
        const offset = word(record) * 2 ** shift;
        const length = word(record + 2) || 65536;
        span(offset, length);
        return { offset, length, flags: word(record + 4) };
    }
    function* resources() {
        const start = table(36);
        const end = table(38);
        if (start === end) return;
        span(start, 2, end);
        const shift = word(start);
        assert(shift <= 16, 'Unsupported resource alignment');
        let cursor = start + 2;
        for (;;) {
            span(cursor, 2, end);
            const kind = word(cursor);
            if (!kind) break;
            span(cursor, 8, end);
            const count = word(cursor + 2);
            const typeName = kind & 0x8000 ? null : countedAscii(start + kind, end);
            cursor += 8;
            span(cursor, count * 12, end);
            for (let row = 0; row < count; ++row, cursor += 12) {
                const offset = word(cursor) * 2 ** shift;
                const length = word(cursor + 2) * 2 ** shift;
                span(offset, length);
                yield { kind, typeName, id: word(cursor + 6), offset, length };
            }
        }
    }
    return { source, bytes, header, span, word, dword, table, countedAscii, segment, resources };
}
