import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile } from './fixture-process.mjs';
import { guestArchive, readVerifiedGuestArchiveMember } from './guest-archive.mjs';
import { readObservationCsv } from './performance-evidence.mjs';

const configurable = new Set(['system.ini', 'system32/autoexec.nt', 'system32/config.nt']);
const opticalPath = 'system32/vcdex.dll';

function readJson(file) {
    return JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
}

function isFile(file) {
    return fs.statSync(file, { throwIfNoEntry: false })?.isFile() ?? false;
}

function verifyArchive(manifest) {
    assert.equal(hashFile(guestArchive), manifest.archive_sha256.toUpperCase(), 'Guest archive hash mismatch');
    const rows = [...manifest.files, ...(manifest.archive_only ?? [])];
    const declared = new Map(rows.map(row => [row.path.toLowerCase(), row]));
    assert.equal(declared.size, rows.length, 'Duplicate archive manifest path');
    const listing = execFileSync('tar.exe', ['-tf', guestArchive], { encoding: 'utf8', windowsHide: true, timeout: 15000 });
    const members = listing.split(/\r?\n/).filter(member => member && !member.endsWith('/'));
    const keys = new Set(members.map(member => member.toLowerCase()));
    assert(members.length === declared.size && keys.size === members.length &&
        [...keys].every(key => declared.has(key)), 'Guest archive membership mismatch');
    for (const member of members) readVerifiedGuestArchiveMember(member, declared.get(member.toLowerCase()));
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

try {
    const [packageRoot, manifestFile, ...receipts] = process.argv.slice(2);
    assert(packageRoot && manifestFile, 'Usage: verify-guest-media.mjs PACKAGE_ROOT MANIFEST [PACKAGE_RECEIPT ...]');
    const root = fs.realpathSync(packageRoot);
    const manifest = readJson(manifestFile);
    assert(manifest.schema === 'ntvdm64.guest-archive.v1' && Array.isArray(manifest.files) && manifest.files.length,
        'Invalid or empty guest manifest');
    verifyArchive(manifest);

    const productFile = path.join(root, 'product-system32-manifest.json');
    const product = isFile(productFile) ? readJson(productFile) : [];
    const optical = product.filter(row => row.Name?.toLowerCase() === 'vcdex.dll');
    assert(optical.length <= 1, 'Duplicate VCDEX host records');
    if (optical.length) assert.equal(optical[0].RelativePath.replaceAll('\\', '/').toLowerCase(), opticalPath, 'Invalid VCDEX host path');

    const guestHashes = readGuestReceipts(receipts);
    const seen = new Set();
    const failures = [];
    let checked = 0;
    for (const entry of manifest.files) {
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
            if (hashFile(target) !== expected.toUpperCase()) failures.push('hash mismatch: ' + relative);
            else ++checked;
        }
    }
    for (const [key, digest] of guestHashes) {
        if (seen.has(key)) continue;
        const target = path.join(root, key);
        if (!isFile(target) || hashFile(target) !== digest) failures.push('missing or mismatched receipt file: ' + key);
        else ++checked;
    }
    assert(!failures.length, failures.join('\n'));
    console.log('PASS guest media: ' + checked + ' archive/declared host identities; configuration excluded');
} catch (error) {
    console.error('FAIL guest media: ' + error.message);
    process.exitCode = 1;
}
