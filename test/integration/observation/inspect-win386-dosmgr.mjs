import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, writeJson } from '../../support/fixture-process.mjs';

const { Image, Output, Ndisasm, Module = 'DOSMGR' } = fixtureOptions(['Image', 'Output', 'Ndisasm'], ['Module']);
assert(['DOSMGR', 'VKD', 'VMD', 'WIN386'].includes(Module), 'Unknown W3 module');
const image = fs.readFileSync(Image);
const word = offset => image.readUInt16LE(offset);
const dword = offset => image.readUInt32LE(offset);
const text = (offset, length) => image.toString('ascii', offset, offset + length);
const hex = value => '0x' + value.toString(16);
const start = dword(0x3c);
assert.equal(text(start, 2), 'W3', 'Expected W3 image');
const entries = Array.from({ length: word(start + 4) }, (_, index) => start + 16 + index * 16);
const row = entries.find(offset => text(offset, 8).trim() === Module);
assert(row !== undefined, 'Module is missing: ' + Module);
const moduleOffset = dword(row + 8);
assert.equal(text(moduleOffset, 2), 'LE', 'Expected LE module: ' + Module);
const pageSize = dword(moduleOffset + 0x28);
const objects = moduleOffset + dword(moduleOffset + 0x40);
const count = dword(moduleOffset + 0x44);
const pageTable = moduleOffset + dword(moduleOffset + 0x48);
const dataBase = dword(moduleOffset + 0x80);
assert(pageSize && count <= Math.floor((image.length - objects) / 24), 'Invalid LE layout');

const output = freshEvidence('Output', ['--output', Output]);
const payloads = [];
const rows = [];
for (let index = 0; index < count; ++index) {
    const offset = objects + index * 24;
    const size = dword(offset);
    const base = dword(offset + 4);
    const flags = dword(offset + 8);
    const first = dword(offset + 12);
    const pages = dword(offset + 16);
    assert(pages === 0 || first > 0, 'Invalid LE page index');
    const mappings = [];
    const bytes = [];
    for (let page = 0; page < pages; ++page) {
        const entry = pageTable + 4 * (first - 1 + page);
        assert.equal(image.readUInt8(entry + 3), 0, 'Unsupported LE page type');
        const number = image.readUIntBE(entry, 3);
        const start = dataBase + (number - 1) * pageSize;
        assert(number && start < image.length, 'LE page outside image');
        mappings.push({ object_offset: page * pageSize, file_offset: start });
        bytes.push(image.subarray(start, start + pageSize));
    }
    const data = Buffer.concat(bytes).subarray(0, size);
    payloads.push(data);
    const object = index + 1;
    const binary = path.join(output, 'object-' + object + '.bin');
    const bits = flags & 0x2000 ? 32 : 16;
    fs.writeFileSync(binary, data);
    const listing = execFileSync(Ndisasm, ['-b', String(bits), binary],
        { windowsHide: true, timeout: 30000, maxBuffer: 32 * 1024 * 1024 });
    fs.writeFileSync(path.join(output, 'object-' + object + '.asm'), listing);
    const needle = 'Unsupported MS-DOS';
    const found = data.indexOf(needle);
    rows.push({ object, size, base, flags: hex(flags), bits, pages: mappings,
        strings: found >= 0 ? [{ text: needle, offset: found }] : [] });
}
const result = { image: Image, sha256: hashFile(Image).toLowerCase(), module: Module,
    module_offset: moduleOffset, data_base: dataBase, objects: rows };

if (Module === 'VKD') {
    const entry = moduleOffset + dword(moduleOffset + 0x5c);
    assert.equal(word(entry), 0x0301, 'Expected one 32-bit DDB export');
    const object = word(entry + 2), offset = dword(entry + 5);
    const data = payloads[object - 1];
    assert(data && offset + 56 <= data.length && data.toString('ascii', offset + 12, offset + 20) === 'VKD     ',
        'Invalid VKD DDB extent/name');
    result.ddb = { object, offset, sdk_version: data.readUInt16LE(offset + 4), device_id: data.readUInt16LE(offset + 6),
        service_count: data.readUInt32LE(offset + 52), pm_api_unrelocated: data.readUInt32LE(offset + 32) };
}

const fixupPages = moduleOffset + dword(moduleOffset + 0x68);
const fixupRecords = moduleOffset + dword(moduleOffset + 0x6c);
const pageCount = dword(moduleOffset + 0x14);
const references = [];
for (let page = 0; page < pageCount; ++page) {
    let cursor = fixupRecords + dword(fixupPages + 4 * page);
    const end = fixupRecords + dword(fixupPages + 4 * (page + 1));
    assert(cursor <= end && end <= image.length, 'Invalid LE fixup page bounds');
    while (cursor < end) {
        const sourceType = image.readUInt8(cursor++);
        const flags = image.readUInt8(cursor++);
        assert(!(flags & 3), 'Unsupported LE fixup ' + hex(sourceType) + '/' + hex(flags));
        const list = Boolean(sourceType & 0x20);
        const count = list ? image.readUInt8(cursor++) : 1;
        const firstSource = list ? undefined : image.readInt16LE(cursor);
        if (!list) cursor += 2;
        const target = flags & 0x40 ? word(cursor) : image.readUInt8(cursor);
        cursor += flags & 0x40 ? 2 : 1;
        const targetOffset = flags & 0x10 ? dword(cursor) : word(cursor);
        cursor += flags & 0x10 ? 4 : 2;
        if (flags & 4) cursor += flags & 0x20 ? 4 : 2;
        assert(cursor + (list ? 2 * count : 0) <= end, 'Truncated LE fixup');
        if (target === 2 && targetOffset >= 0x33e0 && targetOffset <= 0x3450) {
            for (let index = 0; index < count; ++index) {
                references.push({ source_page: page + 1,
                    source_offset: list ? image.readInt16LE(cursor + 2 * index) : firstSource,
                    target_object: target, target_offset: hex(targetOffset) });
            }
        }
        if (list) cursor += 2 * count;
    }
}
result.error_string_references = references;
writeJson(path.join(output, 'layout.json'), result);
console.log(JSON.stringify(result, null, 2));
