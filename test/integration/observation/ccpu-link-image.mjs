import assert from 'node:assert/strict';
import fs from 'node:fs';
import { readPe } from './pe-image.mjs';

export const DIR32 = 6, REL32 = 20;

export class CoffObject {
    constructor(file) {
        const bytes = this.bytes = fs.readFileSync(file);
        assert.equal(bytes.readUInt16LE(0), 0x14c, 'Expected i386 COFF object: ' + file);
        const start = bytes.readUInt32LE(8), count = bytes.readUInt32LE(12);
        const stringTable = start + count * 18;
        const stringsEnd = stringTable + bytes.readUInt32LE(stringTable);
        assert(start >= 20 && stringsEnd <= bytes.length, 'Invalid COFF symbol table: ' + file);
        const symbols = new Map();
        for (let index = 0; index < count;) {
            const offset = start + index * 18;
            let name = bytes.toString('utf8', offset, offset + 8).replace(/\0+$/, '');
            if (bytes.readUInt32LE(offset) === 0) {
                const position = stringTable + bytes.readUInt32LE(offset + 4);
                const end = bytes.indexOf(0, position);
                assert(position >= stringTable + 4 && end >= position && end < stringsEnd, 'Invalid COFF long name: ' + file);
                name = bytes.toString('utf8', position, end);
            }
            symbols.set(index, { name, value: bytes.readUInt32LE(offset + 8), section: bytes.readInt16LE(offset + 12) });
            index += 1 + bytes[offset + 17];
            assert(index <= count, 'Invalid COFF auxiliary count: ' + file);
        }

        const sectionTable = 20 + bytes.readUInt16LE(16);
        this.sections = Array.from({ length: bytes.readUInt16LE(2) }, (_, section) => {
            const header = sectionTable + section * 40;
            const size = bytes.readUInt32LE(header + 16), raw = bytes.readUInt32LE(header + 20);
            const entries = bytes.readUInt32LE(header + 24), count = bytes.readUInt16LE(header + 32);
            assert(!raw || raw + size <= bytes.length, 'Truncated COFF section: ' + file);
            const body = raw ? bytes.subarray(raw, raw + size) : Buffer.alloc(0);
            const relocations = Array.from({ length: count }, (_, index) => {
                const at = entries + index * 10;
                const offset = bytes.readUInt32LE(at), kind = bytes.readUInt16LE(at + 8);
                const symbol = symbols.get(bytes.readUInt32LE(at + 4));
                assert(symbol, 'Unknown COFF relocation symbol: ' + file);
                return { offset, symbol: symbol.name, kind };
            });
            return { body, relocations };
        });
        this.symbols = symbols;
    }

    function(name) {
        const definitions = [...this.symbols.values()].filter(row => row.name === name && row.section > 0);
        assert.equal(definitions.length, 1, 'Expected one COFF definition for ' + name);
        const [{ section, value }] = definitions;
        assert.equal(value, 0, 'Expected a separately emitted section for ' + name);
        const code = this.sections[section - 1];
        assert(code?.body.length, 'Missing function bytes for ' + name);
        return code;
    }
}

export class ExecutableImage {
    constructor(file) {
        const pe = readPe(fs.readFileSync(file));
        assert(pe.pe32 && pe.machine === 0x14c, 'Expected i386 executable: ' + file);
        this.bytes = pe.bytes;
        this.base = Number(pe.imageBase);
        this.code = pe.sections.filter(section => section.flags & 0x20000000).map(section => {
            const end = section.raw + section.length;
            assert(end <= pe.bytes.length, 'Truncated PE executable section');
            return [section.raw, end, section.virtual];
        });
    }

    va(offset) {
        const range = this.code.find(([start, end]) => offset >= start && offset < end);
        assert(range, 'Not executable image data: ' + offset);
        return this.base + range[2] + offset - range[0];
    }

    find(body, mask = new Set()) {
        const spans = [];
        for (let start = 0; start < body.length;) {
            while (start < body.length && mask.has(start)) ++start;
            let end = start;
            while (end < body.length && !mask.has(end)) ++end;
            if (end > start) spans.push({ start, data: body.subarray(start, end) });
            start = end;
        }
        assert(spans.length, 'Missing unmasked function bytes');
        spans.sort((left, right) => right.data.length - left.data.length);
        const [anchor, ...remaining] = spans;
        const result = [];
        for (const [start, end] of this.code) {
            const section = this.bytes.subarray(start, end);
            let search = anchor.start;
            for (;;) {
                const offset = section.indexOf(anchor.data, search) - anchor.start;
                if (offset < 0 || offset + body.length > section.length) break;
                search = offset + anchor.start + 1;
                if (remaining.every(span => span.data.equals(section.subarray(offset + span.start,
                    offset + span.start + span.data.length)))) result.push(start + offset);
            }
        }
        return result;
    }
}

export function relocationMask(relocations, start, end) {
    const ignored = new Set();
    for (const { offset, kind } of relocations) {
        if (offset >= end || offset + 4 <= start) continue;
        assert(kind === DIR32 || kind === REL32, 'Unsupported i386 relocation type ' + kind);
        for (let byte = Math.max(offset, start); byte < Math.min(offset + 4, end); ++byte) ignored.add(byte - start);
    }
    return ignored;
}
