import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo } from '../../observation/fixture-process.mjs';

const source = path.join(repo, 'src/lib-win32/process-hook');
const manifest = fs.readFileSync(new URL('upstream-sha256.txt', import.meta.url), 'ascii').trimEnd();
const expected = new Set();
for (const line of manifest.split(/\r?\n/)) {
    const match = line.match(/^([0-9a-f]{64})  (.+)$/);
    assert(match, 'Invalid source manifest row: ' + line);
    const [, digest, name] = match;
    assert(!path.win32.isAbsolute(name) && !path.posix.isAbsolute(name) &&
        !name.includes(':') && !name.includes('\\') && !name.split('/').includes('..') && !expected.has(name),
        'Invalid manifest path: ' + name);
    expected.add(name);
    assert.equal(hashFile(path.join(source, name)), digest.toUpperCase(), 'Upstream source difference: ' + name);
}

const actual = fs.readdirSync(source, { recursive: true, withFileTypes: true })
    .filter(entry => entry.isFile())
    .map(entry => path.relative(source, path.join(entry.parentPath, entry.name)).replaceAll('\\', '/'));
assert.deepEqual(new Set(actual), expected, 'Unexpected upstream source inventory');
console.log('PASS ' + expected.size + ' byte-exact upstream files; no downstream source overrides');
