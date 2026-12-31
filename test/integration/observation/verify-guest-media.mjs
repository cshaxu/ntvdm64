import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes } from '../../support/fixture-process.mjs';
import { guestMedia, verifiedGuestMembers, verifiedGuestInventory } from '../../support/guest-archive.mjs';
import { readObservationCsv } from './performance-evidence.mjs';

const configurable = new Set(['system.ini', 'system32/autoexec.nt', 'system32/config.nt']);
const opticalPath = 'system32/vcdex.dll';

function readJson(file) {
    return JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
}

function isFile(file) {
    return fs.statSync(file, { throwIfNoEntry: false })?.isFile() ?? false;
}

function readGuestReceipts(receipts) {
    const hashes = new Map();
    for (const file of receipts) {
        for (const row of readObservationCsv(file)) {
            if (row.role !== 'guest') continue;
            const key = row.path.replaceAll('\\', '/').toLowerCase();
            assert(/^system32\/[^/:]+$/.test(key) && !/\/\.\.?$/.test(key) && !hashes.has(key),
                'Invalid or duplicate guest receipt path: ' + key);
            hashes.set(key, row.sha256.toUpperCase());
        }
        assert(hashes.size, 'Empty guest receipt');
    }
    return hashes;
}

export function verifyGuestMedia(packageRoot, receipts, admitted, inputs) {
    function sample(file, member) {
        const bytes = fs.readFileSync(file);
        const value = hashBytes(bytes);
        if (inputs?.has(member)) inputs.set(member, {bytes, sha256:value});
        admitted?.set(fs.realpathSync.native(file), {digest:value.toLowerCase()});
        return value;
    }
    const root = fs.realpathSync(packageRoot);
    if (process.env.NTVDM_TEST_MEDIA) verifiedGuestMembers(admitted);
    else verifiedGuestInventory(admitted);

    const productFile = ['product-system32-manifest.json', 'system32/release-manifest.json']
        .map(name => path.join(root, name)).find(isFile);
    const product = productFile ? readJson(productFile) : [];
    const optical = product.filter(row => row.Name?.toLowerCase() === 'vcdex.dll');
    assert(optical.length <= 1, 'Duplicate VCDEX host records');
    if (optical.length) assert.equal(optical[0].RelativePath.replaceAll('\\', '/').toLowerCase(), opticalPath, 'Invalid VCDEX host path');

    const guestHashes = readGuestReceipts(receipts);
    const seen = new Set();
    const failures = [];
    let checked = 0;
    for (const entry of guestMedia.files) {
        const [parent, ...parts] = entry.path.split('/');
        assert(parent.toLowerCase() === 'winnt' && parts.length &&
            parts.every(part => part && !/[\\:]/.test(part) && part !== '.' && part !== '..'),
            'Invalid guest manifest path: ' + entry.path);
        const relative = parts.join('/');
        const key = relative.toLowerCase();
        assert(!seen.has(key), 'Duplicate guest manifest path: ' + entry.path);
        seen.add(key);
        const target = path.join(root, ...parts);
        if (!isFile(target)) failures.push('missing: ' + relative);
        else if (!configurable.has(key)) {
            // VCDEX is built by the host package. The archive takes precedence over historical receipts.
            const expected = key === opticalPath && optical.length ? optical[0].Sha256 : entry.sha256;
            if (sample(target, entry.path) !== expected.toUpperCase()) failures.push('hash mismatch: ' + relative);
            else ++checked;
        }
    }
    // Raw extractions include archive-only files. A staged package may omit them.
    for (const entry of guestMedia.archive_only) {
        const target = path.join(root, ...entry.path.split('/').slice(1));
        if (fs.existsSync(target) && (!isFile(target) || sample(target) !== entry.sha256.toUpperCase()))
            failures.push('archive-only identity mismatch: ' + entry.path);
    }
    for (const [key, digest] of guestHashes) {
        if (seen.has(key)) continue;
        const target = path.join(root, key);
        if (!isFile(target) || sample(target) !== digest) failures.push('missing or mismatched receipt file: ' + key);
        else ++checked;
    }
    if (inputs) for (const [name, input] of inputs) assert(input, 'Unresolved unit input ' + name);
    assert(!failures.length, failures.join('\n'));
    return 'PASS guest media: ' + checked + ' archive/declared host identities; configuration excluded';
}
