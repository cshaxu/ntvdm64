import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { openNeImage } from './ne-image.mjs';

const [kind, ...args] = process.argv.slice(2);
assert(['segment', 'dialogs', 'scroll-metrics'].includes(kind), 'Use segment, dialogs, or scroll-metrics');
const hex = (value, width) => '0x' + value.toString(16).toUpperCase().padStart(width, '0');

async function inspectSegment(image, number, output) {
    const ne = openNeImage(image);
    const { source, bytes, header, word } = ne;
    const segment = ne.segment(number);
    const { offset, length, flags } = segment;
    assert(!(flags & 8), 'Iterated segment unsupported');
    const relocations = [];
    if (flags & 0x100) {
        const importTable = ne.table(42);
        const moduleTable = ne.table(40);
        const modules = Array.from({ length: word(header + 30) }, (_, index) =>
            ne.countedAscii(importTable + word(moduleTable + 2 * index)));
        const count = word(offset + length);
        let cursor = offset + length + 2;
        ne.span(cursor, count * 8);
        for (let index = 0; index < count; ++index, cursor += 8) {
            const relocKind = bytes[cursor];
            const type = bytes[cursor + 1];
            let site = word(cursor + 2);
            const a = word(cursor + 4);
            const b = word(cursor + 6);
            let target;
            switch (type & 3) {
                case 0: target = 'segment:' + (a & 255) + ':' + hex(b, 4); break;
                case 1:
                case 2:
                    assert(modules[a - 1], 'Unknown imported module');
                    target = modules[a - 1] + '!' + ((type & 3) === 1 ? 'ordinal:' + b : ne.countedAscii(importTable + b));
                    break;
                case 3: target = 'osfixup:' + a + '/' + b; break;
            }
            const sites = [];
            const seen = new Set();
            while (site !== 0xffff) {
                assert(site + 2 <= length && !seen.has(site), 'Invalid relocation chain');
                seen.add(site);
                sites.push(hex(site, 4));
                if (type & 4) break;
                site = word(offset + site);
            }
            relocations.push({ kind: relocKind, flags: type, target, sites });
        }
    }
    const remainder = bytes.length - offset - length;
    const disasm = ['-b', '16', '-e', String(offset), ...(remainder ? ['-k', length + ',' + remainder] : []), source];
    const tool = await runOwned('ndisasm.exe', disasm, { stdout: path.join(output, 'segment.asm'), timeout: 30000 });
    assert.equal(tool.exit, 0, 'Disassembler failed');
    writeJson(path.join(output, 'segment.json'), { source, sha256: hashFile(source), segment: number, ...segment, relocations,
        role: 'Static unrelocated 16-bit disassembly and relocation metadata' });
}

function inspectDialogs(image, output) {
    const ne = openNeImage(image);
    const { bytes, word, dword } = ne;
    const dialogs = [];
    for (const resource of ne.resources()) {
        if (resource.kind !== 0x8005) continue;
        const { offset, length, id } = resource;
        const end = offset + length;
        let cursor = offset;
        function field() {
            ne.span(cursor, 1, end);
            if (bytes[cursor] === 255) {
                ne.span(cursor, 3, end);
                const ordinal = word(cursor + 1);
                cursor += 3;
                return '#' + ordinal;
            }
            const stop = bytes.indexOf(0, cursor);
            assert(stop >= cursor && stop < end, 'Unterminated dialog field');
            const value = bytes.toString('ascii', cursor, stop);
            cursor = stop + 1;
            return value;
        }
        ne.span(cursor, 13, end);
        const style = dword(cursor);
        const count = bytes[cursor + 4];
        cursor += 13;
        field(); // Menu and class precede the dialog title.
        field();
        const title = field();
        if (style & 64) {
            ne.span(cursor, 2, end);
            cursor += 2;
            field();
        }
        const controls = [];
        for (let index = 0; index < count; ++index) {
            ne.span(cursor, 15, end);
            const controlId = word(cursor + 8);
            const controlStyle = dword(cursor + 10);
            cursor += 14;
            const name = bytes[cursor] >= 128 ? '#' + bytes[cursor++] : field();
            const text = field();
            ne.span(cursor, 1, end);
            const extra = bytes[cursor++];
            ne.span(cursor, extra, end);
            cursor += extra;
            controls.push({ id: controlId, class: name, style: hex(controlStyle, 8), text });
        }
        dialogs.push({ id, offset, length, title, style: hex(style, 8), controls });
    }
    writeJson(path.join(output, 'dialogs.json'), { source: ne.source, sha256: hashFile(ne.source), dialogs });
}

function inspectScroll(options) {
    const userSha256 = hashFile(options.UserImage);
    const driverSha256 = hashFile(options.DisplayDriver);
    assert.equal(userSha256, '98036967F8396B387DA431699A9D3BE95EB56FCD0118F529E1FC2F25105EFAC6', 'Unexpected USER identity');
    assert.equal(driverSha256, '53312ED013BDA513C74E33659F4EE7D1B4F2B1CF1A06AED672432A8FBC4A820A', 'Unexpected display driver identity');
    const user = openNeImage(options.UserImage);
    const driver = openNeImage(options.DisplayDriver);
    const userDataSegment = user.word(user.header + 14);
    const data = user.segment(userDataSegment);
    const start = data.offset + 0x1e2;
    user.span(start, 7, data.offset + data.length);
    const resourceType = user.bytes.toString('ascii', start, start + 6);
    assert(resourceType === 'OEMBIN' && user.bytes[start + 6] === 0, 'Unexpected USER resource type');
    const resources = [...driver.resources()].filter(row => row.typeName === resourceType && row.id === 0x8001);
    assert.equal(resources.length, 1, 'Expected one OEM metrics resource');
    const [{ offset, length }] = resources;
    assert(length >= 4, 'Invalid metrics resource extent');
    const verticalThumb = driver.word(offset);
    const horizontalThumb = driver.word(offset + 2);
    assert(verticalThumb === 17 && horizontalThumb === 17, 'Unexpected original VGA thumb dimensions');
    return { userSha256, driverSha256, userDataSegment, userTypeOffset: '01E2', resourceType, resourceId: 1,
        resourceOffset: offset, resourceLength: length, verticalThumb, horizontalThumb };
}

if (kind === 'scroll-metrics') {
    console.log(JSON.stringify(inspectScroll(fixtureOptions(['UserImage', 'DisplayDriver'], [], args)), null, 2));
} else {
    const { Image, OutputRoot, Segment } = fixtureOptions(kind === 'segment' ? ['Image', 'OutputRoot', 'Segment'] : ['Image', 'OutputRoot'], [], args);
    const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
    const exitFile = path.join(output, kind === 'segment' ? 'exit-code.txt' : 'exit.txt');
    try {
        if (kind === 'segment') await inspectSegment(Image, Number(Segment), output);
        else inspectDialogs(Image, output);
        fs.writeFileSync(exitFile, '0\n');
    } catch (error) {
        fs.writeFileSync(path.join(output, 'failure.txt'), error.stack + '\n');
        fs.writeFileSync(exitFile, '1\n');
        throw error;
    }
}
