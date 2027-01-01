import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes } from '../../support/fixture-process.mjs';
import { guestMedia, verifiedGuestMembers, verifiedGuestInventory } from '../../support/guest-archive.mjs';
import { readObservationCsv } from './performance-evidence.mjs';

const configurable = new Set(['system.ini', 'system32/autoexec.nt', 'system32/config.nt']);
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

export function verifyGuestMedia(packageRoot, receipts, admitted) {
    function sample(file) {
        const bytes = fs.readFileSync(file);
        const value = hashBytes(bytes);

        admitted?.set(fs.realpathSync.native(file), {digest:value.toLowerCase()});
        return value;
    }
    const root = fs.realpathSync(packageRoot);
    if (process.env.NTVDM_TEST_MEDIA) verifiedGuestMembers(admitted);
    else verifiedGuestInventory(admitted);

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
            if (sample(target) !== entry.sha256.toUpperCase()) failures.push('hash mismatch: ' + relative);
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

    assert(!failures.length, failures.join('\n'));
    return 'PASS guest media: ' + checked + ' archive identities; configuration excluded';
}
