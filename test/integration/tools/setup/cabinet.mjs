import { addonPath } from '../../../support/release-path.mjs';
import { execFileSync } from '../../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { runOwned } from '../../../support/fixture-process.mjs';

function header(bytes) {
    assert(bytes.length >= 36 && bytes.toString('ascii', 0, 4) === 'MSCF', 'Invalid native cabinet output');
    const folders = bytes.readUInt16LE(26);
    const flags = bytes.readUInt16LE(30);
    assert(!(flags & 4), 'Reserved cabinet header');
    let table = 36;
    for (const bit of [1, 2]) {
        if (!(flags & bit)) continue;
        for (let count = 0; count < 2; ++count) {
            const end = bytes.indexOf(0, table);
            assert(end >= table, 'Truncated cabinet linkage');
            table = end + 1;
        }
    }
    assert(table + 8 * folders <= bytes.length, 'Truncated cabinet folder table');
    return { folders, flags, table };
}
function compressedFolder(bytes, table, index) {
    const row = table + index * 8;
    const start = bytes.readUInt32LE(row);
    const blocks = bytes.readUInt16LE(row + 4);
    let end = start;
    for (let block = 0; block < blocks; ++block) {
        assert(end + 8 <= bytes.length, 'Truncated data record');
        end += 8 + bytes.readUInt16LE(end + 4);
    }
    assert(end <= bytes.length, 'Truncated compressed folder');
    return { metadata: bytes.subarray(row + 4, row + 8), data: bytes.subarray(start, end) };
}

// The payload and its catalogue can add separate folders to one cabinet.
// A split folder must stay last so its continuation still uses the same bytes.
export function verifyOriginalStreams(source, target) {
    const original = fs.readFileSync(source);
    const adapted = fs.readFileSync(target);
    const old = header(original);
    const next = header(adapted);
    assert(original.subarray(30, old.table).equals(adapted.subarray(30, next.table)), 'Cabinet linkage changed: ' + source);
    const added = next.folders - old.folders;
    assert(added >= 0 && added <= 2, 'Unexpected folder count: ' + target);
    for (let i = 0; i < old.folders; ++i) {
        const expected = compressedFolder(original, old.table, i);
        const index = (old.flags & 2) && i === old.folders - 1 ? i + added : i;
        const actual = compressedFolder(adapted, next.table, index);
        assert(expected.metadata.equals(actual.metadata), 'Original compression metadata changed: ' + source);
        assert(expected.data.equals(actual.data), 'Original compressed bytes changed: ' + source);
    }
}

export async function verifyCabinetRejection(product, root) {
    const bin = name => addonPath(path.join(product, 'assets/release'),name);
    const script = path.join(product, 'tools/windows-setup');
    const dir = fs.mkdtempSync(path.join(root, 'cab-'));
    const input = path.join(dir, 'input');
    const media = path.join(dir, 'media');
    const cab = bin('CAB.EXE');
    async function reject(name) {
        try {
            execFileSync(process.env.ComSpec, ['/d','/c','APPLY.CMD'], {
                cwd:script, encoding:'utf8', input:media+'\r\n'
            });
        } catch (error) {
            assert.equal(error.status,4,name);
            assert(!fs.existsSync(path.join(media,'PATCH')));
            return error.stdout;
        }
        assert.fail('Accepted '+name+' cabinet');
    }
    fs.mkdirSync(input);
    fs.writeFileSync(path.join(input, 'mouse.drv'), Buffer.alloc(10));
    fs.writeFileSync(path.join(input, 'layout.inf'), '[SourceDisksFiles]\r\nmouse.drv=1,,10\r\n');
    const pack = async folder => assert.equal((await runOwned(cab, ['pack', input, folder], {capture:{}})).exit, 0);
    const draft = path.join(dir, 'draft');
    await pack(draft);
    const name = fs.readdirSync(draft).find(file => /\.cab$/i.test(file));
    assert(name, 'Synthetic cabinet missing');
    fs.writeFileSync(path.join(input, 'predrv.inf'), '[Setup.CABS.CRC]\r\n' + name + ',65536\r\n');
    await pack(media);
    fs.copyFileSync(path.join(process.env.NTVDM_TEMP,'fixtures/media/pwin98/SETUP.EXE'),path.join(media,'SETUP.EXE'));
    assert.match(await reject('stale'), /Source checksum mismatch/);
    fs.writeFileSync(path.join(media, name), 'Not a cabinet or signed catalogue');
    await reject('malformed');
    fs.rmSync(dir, {recursive:true, force:true});
}
