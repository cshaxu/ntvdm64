import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile } from '../../../support/fixture-process.mjs';

export function inventory(dir, inspect = hashFile) {
    const result = {};
    for (const entry of fs.readdirSync(dir, { recursive: true, withFileTypes: true })) {
        const file = path.join(entry.parentPath, entry.name);
        const key = path.relative(dir, file).toLowerCase();
        result[key] = entry.isDirectory() ? '/' : inspect(file,key);
    }
    return result;
}

// Compare exact bytes where Setup may edit the copy. Elsewhere the same
// unmodified file must survive, including when the kit directory is renamed.
export function identity(file) {
    const {ino,size,mtimeNs,ctimeNs} = fs.statSync(file,{bigint:true});
    return {ino,size,mtimeNs,ctimeNs};
}

export function patchInventory(edits) {
    const changed = new Set([...edits,...edits.map(file=>file+'.bak')]);
    return dir=>inventory(dir,(file,key)=>changed.has(key) || key.startsWith('patch'+path.sep)
        ? fs.readFileSync(file) : identity(file));
}

export function verifyReplacements(before, after, edits, additions) {
    const expected = {...before,patch:'/'};
    for (const file of edits) {
        assert(!before[file].equals(after[file]),file);
        expected[file+'.bak'] = before[file];
        expected[file] = after[file];
    }
    for (const file of additions)
        expected[path.join('patch',path.basename(file).toLowerCase())] = fs.readFileSync(file);
    // Optional recovery notes belong under PATCH. No staged cabinets may remain.
    for (const key of Object.keys(after))
        if (path.dirname(key)==='patch' && key.endsWith('.txt')) expected[key] = after[key];
    assert.deepEqual(after,expected);
}
