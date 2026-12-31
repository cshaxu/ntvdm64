import fs from 'node:fs';
import assert from 'node:assert/strict';

export function machine(file) {
    // Only the image headers are needed for CPU selection.
    const fd = fs.openSync(file, 'r');
    try {
        const page = Buffer.alloc(4096);
        const header = page.subarray(0, fs.readSync(fd, page));
        try {
            return readPe(header).machine;
        } catch (error) {
            if (!(error instanceof RangeError)) throw error;
            return readPe(Buffer.concat([header, fs.readFileSync(fd)])).machine;
        }
    } finally {
        fs.closeSync(fd);
    }
}

export function readPe(bytes) {
    assert.equal(bytes.readUInt16LE(0), 0x5a4d, 'Not an MZ image');
    const pe = bytes.readUInt32LE(0x3c);
    assert.equal(bytes.readUInt32LE(pe), 0x4550, 'Not a PE image');
    const machine = bytes.readUInt16LE(pe + 4);
    const optional = pe + 24;
    const magic = bytes.readUInt16LE(optional);
    assert(magic === 0x10b || magic === 0x20b, 'Unknown PE optional header');
    const pe32 = magic === 0x10b;
    const directories = optional + (pe32 ? 96 : 112);
    const sectionTable = optional + bytes.readUInt16LE(pe + 20);
    assert(directories <= sectionTable, 'Truncated PE optional header');
    const count = bytes.readUInt32LE(directories - 4);
    const imageBase = pe32 ? BigInt(bytes.readUInt32LE(optional + 28)) : bytes.readBigUInt64LE(optional + 24);

    const sections = Array.from({ length: bytes.readUInt16LE(pe + 6) }, (_, index) => {
        const section = sectionTable + index * 40;
        return { virtual: bytes.readUInt32LE(section + 12), length: bytes.readUInt32LE(section + 16),
            raw: bytes.readUInt32LE(section + 20), flags: bytes.readUInt32LE(section + 36) };
    });
    function locate(rva, length) {
        const section = sections.find(row => rva >= row.virtual && rva - row.virtual < row.length);
        assert(section, 'RVA outside file-backed section: 0x' + rva.toString(16));
        const delta = rva - section.virtual;
        const offset = section.raw + delta;
        const end = Math.min(section.raw + section.length, bytes.length);
        assert(length <= end - offset, 'PE data exceeds file-backed section');
        return { offset, end };
    }
    function asciiName(rva, skip = 0) {
        const { offset, end } = locate(rva, skip + 1);
        const start = offset + skip;
        const zero = bytes.indexOf(0, start);
        assert(zero > start && zero < end, 'Unterminated or empty PE name');
        const name = bytes.subarray(start, zero);
        assert(name.every(byte => byte <= 0x7f), 'Non-ASCII PE name');
        return name.toString('ascii');
    }
    function directory(index) {
        const start = directories + index * 8;
        assert(index < count && start + 8 <= sectionTable, 'Missing PE data directory ' + index);
        const rva = bytes.readUInt32LE(start);
        const size = bytes.readUInt32LE(start + 4);
        assert(rva && size, 'Empty PE data directory ' + index);
        return { rva, size };
    }
    return { bytes, machine, pe32, imageBase, sections, locate, asciiName, directory };
}

export function namedExports(pe) {
    const { bytes, locate, asciiName } = pe;
    const { rva, size } = pe.directory(0);
    assert(size >= 40, 'Truncated PE export directory');
    const header = locate(rva, 40).offset;
    const base = bytes.readUInt32LE(header + 16);
    const functions = bytes.readUInt32LE(header + 20);
    const count = bytes.readUInt32LE(header + 24);
    const exports = new Map();
    if (!count) return exports;
    const addresses = locate(bytes.readUInt32LE(header + 28), functions * 4).offset;
    const names = locate(bytes.readUInt32LE(header + 32), count * 4).offset;
    const ordinals = locate(bytes.readUInt32LE(header + 36), count * 2).offset;
    for (let index = 0; index < count; ++index) {
        const name = asciiName(bytes.readUInt32LE(names + index * 4));
        const slot = bytes.readUInt16LE(ordinals + index * 2);
        assert(slot < functions && !exports.has(name), 'Invalid or duplicate PE export: ' + name);
        const address = bytes.readUInt32LE(addresses + slot * 4);
        assert(address, 'Missing PE export address: ' + name);
        exports.set(name, { ordinal: base + slot, rva: address });
    }
    return exports;
}

export function namedImports32(pe) {
    assert(pe.pe32, 'Expected PE32 input');
    const { bytes, locate, asciiName } = pe;
    const { rva, size } = pe.directory(1);
    const bindings = [];
    for (let offset = 0; offset + 20 <= size; offset += 20) {
        const start = locate(rva + offset, 20).offset;
        if (bytes.subarray(start, start + 20).every(byte => byte === 0)) return bindings;
        const module = asciiName(bytes.readUInt32LE(start + 12));
        const first = bytes.readUInt32LE(start) || bytes.readUInt32LE(start + 16);
        const table = locate(first, 4);
        const imports = [];
        let slot = table.offset;
        while (slot + 4 <= table.end && bytes.readUInt32LE(slot)) {
            const name = bytes.readUInt32LE(slot);
            assert(!(name & 0x80000000), 'Ordinal import is outside the named Win95 binding contract: ' + module);
            imports.push(asciiName(name, 2));
            slot += 4;
        }
        assert(slot + 4 <= table.end, 'Unterminated PE import table: ' + module);
        bindings.push({ module, imports });
    }
    throw new Error('Unterminated PE import directory');
}

// Windows uses RT_MANIFEST, CREATEPROCESS_MANIFEST_RESOURCE_ID for an EXE.
// Check the linked resource, including the language leaf, not a build flag.
export function verifyHostManifest(bytes, image) {
    const pe = readPe(bytes);
    const message = image + ': expected embedded asInvoker manifest without UI access';
    assert.equal(pe.machine, 0x14c, image);
    const { rva, size } = pe.directory(2);
    const base = pe.locate(rva, size).offset;
    function entries(offset) {
        const dir = base + offset;
        const count = bytes.readUInt16LE(dir + 12) + bytes.readUInt16LE(dir + 14);
        return Array.from({ length: count }, (_, i) => dir + 16 + i * 8);
    }
    let offset = 0;
    for (const id of [24, 1]) {
        const entry = entries(offset).find(pos => bytes.readUInt32LE(pos) === id);
        assert(entry, message);
        const next = bytes.readUInt32LE(entry + 4);
        assert(next & 0x80000000, message);
        offset = next & 0x7fffffff;
    }
    const languages = entries(offset);
    assert(languages.length, message);
    for (const entry of languages) {
        const data = base + bytes.readUInt32LE(entry + 4);
        const length = bytes.readUInt32LE(data + 4);
        const start = pe.locate(bytes.readUInt32LE(data), length).offset;
        const xml = bytes.toString('utf8', start, start + length).replace(/<!--[\s\S]*?-->/g, '');
        const level = xml.match(/<requestedExecutionLevel\b[^>]*>/g);
        assert.equal(level?.length, 1, message);
        assert.match(level[0], /\blevel\s*=\s*['"]asInvoker['"]/, message);
        assert.match(level[0], /\buiAccess\s*=\s*['"]false['"]/, message);
    }
}
