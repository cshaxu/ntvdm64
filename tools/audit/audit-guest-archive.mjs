import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { createHash } from 'node:crypto';
import { buildOwnedPath, fixtureOptions, hashFile, repo } from '../../test/support/fixture-process.mjs';
import { guestArchive, listGuestArchiveMembers, readGuestArchiveMember } from '../../test/integration/observation/guest-archive.mjs';

function image(bytes) {
    const result = { format: 'DOS/data', module: null, imports: [] };
    if (bytes.length < 64 || bytes.readUInt16LE(0) !== 0x5a4d) return result;
    const header = bytes.readUInt32LE(60);
    if (header + 64 > bytes.length) return result;
    if (bytes.readUInt16LE(header) !== 0x454e) {
        if (bytes.readUInt32LE(header) === 0x4550) result.format = 'PE';
        return result;
    }
    const word = offset => bytes.readUInt16LE(header + offset);
    function name(offset) {
        const end = offset + 1 + bytes[offset];
        assert(end <= bytes.length, 'NE name exceeds file');
        const value = bytes.subarray(offset + 1, end);
        assert(value.every(byte => byte < 128), 'Non-ASCII NE name');
        return value.toString('ascii').toUpperCase();
    }
    const refs = header + word(40);
    const names = header + word(42);
    result.format = 'NE';
    result.module = name(header + word(38));
    result.imports = Array.from({ length: word(30) }, (_, index) => name(names + bytes.readUInt16LE(refs + 2 * index)));
    return result;
}

function entry(name, bytes) {
    return { path: name, bytes: bytes.length, sha256: createHash('sha256').update(bytes).digest('hex'), ...image(bytes) };
}

const { Output } = fixtureOptions(['Output']);
const output = buildOwnedPath(Output);
assert(!fs.existsSync(output), 'Expected a fresh build-owned evidence file');
const packaged = listGuestArchiveMembers().map(name => entry(name, readGuestArchiveMember(name)));
const extensions = new Set(['.dll', '.exe', '.drv', '.fon']);
const candidates = [];
function collect(tree) {
    for (const file of fs.readdirSync(tree, { withFileTypes: true })) {
        const name = path.join(tree, file.name);
        if (file.isDirectory()) collect(name);
        else if (file.isFile() && extensions.has(path.extname(name).toLowerCase()))
            candidates.push(entry(name, fs.readFileSync(name)));
    }
}
for (const tree of ['wow16', 'bin86']) {
    const source = path.join(repo, 'src/mvdm-guest', tree);
    if (fs.existsSync(source)) collect(source);
}
for (const name of ['WINMINE.EXE', 'SOL.EXE', 'WRITE.EXE', 'TASKMAN.EXE', 'WINVER.EXE', 'EDIT.COM', 'QBASIC.EXE',
    'WINMINE.HLP', 'SOL.HLP', 'WRITE.HLP', 'EDIT.HLP', 'QBASIC.HLP']) {
    const file = path.join('O:/winnt', name);
    if (fs.statSync(file, { throwIfNoEntry: false })?.isFile()) candidates.push(entry(file, fs.readFileSync(file)));
}
const modules = new Set(packaged.map(row => row.module).filter(Boolean));
const missing = [...new Set(packaged.flatMap(row => row.imports).filter(name => !modules.has(name)))].sort();
fs.writeFileSync(output, JSON.stringify({ archive_sha256: hashFile(guestArchive).toLowerCase(), packaged,
    missing_static_modules: missing, candidates }, null, 2) + '\n', { flag: 'wx' });
console.log(JSON.stringify({ missing_static_modules: missing, packaged: packaged.length, candidates: candidates.length }));
