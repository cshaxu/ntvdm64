// Compare the VDMBOOT long-name and timer drivers with their published images.
// JS is used to resolve PE directory RVAs and reject changes outside timestamps.
import assert from 'node:assert/strict';
import { inputProofKey, invalidateProof, loadProof, saveProof, toolIdentity } from '../../support/proof.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes, hashFile, repo } from '../../support/fixture-process.mjs';

const release = path.join(repo, 'assets/release');
const manifestFile = path.join(release,'addon-manifest.json');
const targets = new Map([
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

// A standalone L5 consumes only the qualification of the same physical
// build and release. File replacement invalidates it even at equal size.
const domain = 'w9x-driver-baseline';
export function requireBaseline(build = false) {
    if (build) invalidateProof(domain);
    const manifest = JSON.parse(fs.readFileSync(manifestFile, 'utf8'));
    const inputs = [manifestFile,import.meta.filename];
    const pending = new Set(targets.keys());
    for (const row of manifest.drivers) {
        const name = row.file.toLowerCase();
        const target = targets.get(name);
        if (!target) continue;
        assert(pending.delete(name),name);
        const file = path.join(release, row.file);
        const built = path.join(repo, 'build/.ninja/addon', target, row.file);
        inputs.push(file,built,path.join(repo,row.source));
        if(build) assert.equal(hashFile(path.join(repo, row.source)), row.sourceSha256.toUpperCase(), row.source);
        for (const input of row.sources ?? []) {
            const source = input.path ?? input.name;
            const base = source.includes('/') ? repo : path.dirname(path.join(repo, row.source));
            inputs.push(path.join(base,source));
            if(build) assert.equal(hashFile(path.join(base, source)), input.sha256.toUpperCase(), source);
        }
        if(build) verifyImage(row,file,built);
    }
    assert.equal(pending.size,0,'Missing '+[...pending].join(', '));
    const key=inputProofKey(domain,inputs.map(toolIdentity),[]);
    if(build) saveProof(key,true);
    else assert.equal(loadProof(key),true,'Rebuild Windows 9x test inputs');
}

function verifyImage(row,file,built) {
    const name=row.file.toLowerCase();
    const original=fs.readFileSync(file);
    assert.equal(hashBytes(original), row.sha256.toUpperCase(), name);
    const candidate = fs.readFileSync(built);
    const dll = name.endsWith('.dll');
    assert(equivalent(original, candidate, dll), name);
    const changed = Buffer.from(candidate);
    changed[changed.length - 1] ^= 1;
    assert(!equivalent(original, changed, dll), 'Undetected byte change in ' + name);
    console.log(name, original.length, original.equals(candidate) ? 'identical' : 'timestamps only', hashBytes(candidate));
}
