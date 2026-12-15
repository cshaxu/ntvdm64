// Binary comparison of the eight W9X images.
// JS is used to resolve PE directory RVAs and reject changes outside timestamps.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo } from '../../support/fixture-process.mjs';

const release = path.join(repo, 'assets/release');
const manifest = JSON.parse(fs.readFileSync(path.join(release, 'addon-manifest.json'), 'utf8'));
const targets = new Map([
    ['w9xcore.sys', 'w9xcore-sys'], ['w9xcore.386', 'w9xcore'],
    ['w9xfat.sys', 'w9xfat-sys'], ['w9xfat.dll', 'w9xfat-dll'],
    ['w9xlfn.386', 'w9xlfn'], ['w9xlfn.dll', 'w9xlfn-vdd'],
    ['w9xtimer.386', 'w9xtimer'], ['w9xtimer.dll', 'w9xtimer-vdd']
]);

function timestampOffsets(image) {
    assert.equal(image.readUInt16LE(0), 0x5a4d);
    const pe = image.readUInt32LE(60);
    assert.equal(image.readUInt32LE(pe), 0x4550);
    assert.equal(image.readUInt16LE(pe + 4), 0x14c);
    const optional = pe + 24;
    assert.equal(image.readUInt16LE(optional), 0x10b);
    assert(image.readUInt32LE(optional + 92) > 6);
    const debug = optional + 96 + 6 * 8;
    const rva = image.readUInt32LE(debug);
    assert(image.readUInt32LE(debug + 4) >= 28);
    const sections = optional + image.readUInt16LE(pe + 20);
    for (let i = 0; i < image.readUInt16LE(pe + 6); i++) {
        const entry = sections + 40 * i;
        const delta = rva - image.readUInt32LE(entry + 12);
        if (delta < 0 || delta + 28 > image.readUInt32LE(entry + 16)) continue;
        const stamp = image.readUInt32LE(entry + 20) + delta + 4;
        assert.equal(image.readUInt32LE(stamp), image.readUInt32LE(pe + 8));
        return [pe + 8, stamp];
    }
    assert.fail('Missing backed debug directory');
}

function equivalent(original, candidate, dll) {
    if (!dll || original.equals(candidate)) return original.equals(candidate);
    const offsets = timestampOffsets(original);
    assert.deepEqual(timestampOffsets(candidate), offsets);
    const copy = Buffer.from(candidate);
    for (const at of offsets) copy.writeUInt32LE(original.readUInt32LE(at), at);
    return copy.equals(original);
}

for (const row of manifest.drivers) {
    const name = row.file.toLowerCase();
    const target = targets.get(name);
    if (!target) continue;
    targets.delete(name);
    const file = path.join(release, row.file);
    const built = path.join(repo, 'build/.ninja/addon', target, row.file);
    assert.equal(hashFile(file), row.sha256.toUpperCase(), name);
    assert.equal(hashFile(path.join(repo, row.source)), row.sourceSha256.toUpperCase(), row.source);
    for (const input of row.sources ?? []) {
        const source = input.path ?? input.name;
        const base = source.includes('/') ? repo : path.dirname(path.join(repo, row.source));
        assert.equal(hashFile(path.join(base, source)), input.sha256.toUpperCase(), source);
    }
    const original = fs.readFileSync(file);
    const candidate = fs.readFileSync(built);
    const dll = name.endsWith('.dll');
    assert(equivalent(original, candidate, dll), name);
    const changed = Buffer.from(candidate);
    changed[changed.length - 1] ^= 1;
    assert(!equivalent(original, changed, dll), 'Undetected byte change in ' + name);
    console.log(name, original.length, original.equals(candidate) ? 'identical' : 'timestamps only', hashFile(built));
}
assert.equal(targets.size, 0, 'Missing ' + [...targets.keys()].join(', '));
