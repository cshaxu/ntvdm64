import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { capturedTool, hashFile, repo } from './fixture-process.mjs';
import { guestMedia, testMedia } from './test-media.mjs';

export { guestMedia };
assert.equal(guestMedia.schema, 'ntvdm64.guest-archive.v2');
export const guestArchive = path.join(repo, 'assets/WINNT.zip');
const commandMember = 'WINNT/SYSTEM32/COMMAND.COM';
const openNtCommandHash = '908A77AC617C2D741F0AA1B73F73973DCF29ADC91F092E5BCB02173C8C732C43';

export function verifiedGuestCommandBanner(command, requireXp = false) {
    const hash = hashFile(command);
    const rows = guestMedia.files.filter(row => row.path === commandMember);
    assert.equal(rows.length, 1, 'Guest manifest must declare exactly one COMMAND.COM');
    if (hash === rows[0].sha256.toUpperCase()) return 'Microsoft(R) Windows DOS';
    if (!requireXp && hash === openNtCommandHash) return 'Microsoft(R) Windows NT DOS';
    throw new Error('Unexpected package COMMAND.COM identity: ' + command + ' (SHA256 ' + hash + ')');
}

function listGuestArchiveMembers() {
    const result = spawnSync('tar.exe', ['-tf', guestArchive],
        { encoding: 'utf8', ...capturedTool, timeout: 15000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Could not list guest archive members');
    return result.stdout.split(/\r?\n/).filter(member => member && !member.endsWith('/'));
}

export function readGuestArchiveMember(member) {
    const name = member === '*' ? 'WINNT' : member.split('/')[0];
    assert(name === 'WINNT' || Object.hasOwn(guestMedia.tests, name), 'Unknown guest archive: ' + name);
    const file = path.join(repo, 'assets', name + '.zip');
    if (name !== 'WINNT') assert.equal(hashFile(file), guestMedia.tests[name].toUpperCase());
    const extracted = spawnSync('tar.exe', ['-xOf', file, '--', member],
        { ...capturedTool, maxBuffer: 32 * 1024 * 1024, timeout: 15000 });
    if (extracted.error) throw extracted.error;
    assert.equal(extracted.status, 0, 'Could not extract declared guest: ' + member);
    return extracted.stdout;
}

// The digest authenticates the compressed bytes even for files replaced
// during publication. Compare the declared names against the actual ZIP.
export function verifiedGuestMembers() {
    assert.equal(hashFile(guestArchive), guestMedia.archive_sha256.toUpperCase(), 'Guest archive hash mismatch');
    const rows = [...guestMedia.files, ...guestMedia.archive_only];
    const names = listGuestArchiveMembers();
    assert.equal(names.length, rows.length);
    const entries = new Map(rows.map(row => [row.path, row]));
    assert.equal(new Set(rows.map(row => row.path.toLowerCase())).size, rows.length, 'Duplicate guest manifest path');
    assert.equal(new Set(names).size, names.length, 'Duplicate ZIP member');
    return names.map(name => {
        assert(entries.has(name), 'Unexpected guest: ' + name);
        return entries.get(name);
    });
}

// Standalone archive auditors also inspect the original bytes of every entry.
export function verifiedGuestInventory() {
    const rows = verifiedGuestMembers();
    const contents = readGuestArchiveMember('*');
    let offset = 0;
    const result = new Map();
    for (const row of rows) {
        const name = row.path;
        const end = offset + row.bytes;
        result.set(name, verifyBytes(name, row, contents.subarray(offset, end)));
        offset = end;
    }
    assert.equal(offset, contents.length);
    return result;
}

function verifyBytes(member, row, bytes) {
    const sha256 = createHash('sha256').update(bytes).digest('hex').toUpperCase();
    assert(sha256 === row.sha256.toUpperCase() && bytes.length === row.bytes, 'Guest identity mismatch: ' + member);
    return { bytes, sha256 };
}

export function archiveReader(verified) {
    const declared = guestMedia;
    assert.equal(hashFile(guestArchive), declared.archive_sha256.toUpperCase(), 'Guest archive hash mismatch');
    const rows = [...declared.files, ...declared.archive_only, ...declared.test_files];
    return member => {
        const matches = rows.filter(row => row.path === member);
        assert.equal(matches.length, 1, 'Missing or duplicate declared guest: ' + member);
        // Reuse extraction only within a caller-owned batch. Each destination
        // still has its own verified archive and manifest.
        const [archive, ...relative] = member.split('/');
        const archiveKey = (archive === 'WINNT' ? declared.archive_sha256 : declared.tests[archive]) + ':' + member;
        const data = verified?.get(archiveKey) ?? (process.env.NTVDM_TEST_MEDIA ?
            fs.readFileSync(path.join(testMedia(archive), ...relative)) : readGuestArchiveMember(member));
        const { bytes, sha256 } = verifyBytes(member, matches[0], data);
        verified?.set(archiveKey, bytes);
        return { bytes, sha256, source: 'assets/' + archive + '.zip:' + member };
    };
}

export function verifiedGuestArchiveMember(member) {
    return archiveReader()(member);
}

export function copyVerifiedGuestArchiveMembers(destination, members, verified) {
    const read = archiveReader(verified);
    fs.mkdirSync(destination, { recursive: true });
    const root = fs.realpathSync(destination);
    const destinations = new Set();
    assert(members.length > 0, 'Expected declared guest members');
    const files = members.map(([member, target]) => {
        const parts = target.split(/[\\/]/);
        assert(parts.every(part => part && !/[:*?"<>\x00-\x1f|]/.test(part) && !/[ .]$/.test(part)),
            'Guest target outside fixture root or ambiguous: ' + target);
        const file = path.join(root, ...parts);
        const key = file.toLowerCase();
        assert(!destinations.has(key), 'Duplicate guest target: ' + target);
        destinations.add(key);
        let current = root;
        for (const part of parts) {
            current = path.join(current, part);
            const stat = fs.lstatSync(current, { throwIfNoEntry: false });
            assert(!stat || (!stat.isSymbolicLink() && fs.realpathSync(current).toLowerCase() === current.toLowerCase()),
                'Linked guest target: ' + target);
        }
        return { ...read(member), target, path: file };
    });
    return files.map(({ bytes, ...row }) => {
        fs.mkdirSync(path.dirname(row.path), { recursive: true });
        fs.writeFileSync(row.path, bytes);
        return row;
    });
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const [operation, target, ...args] = process.argv.slice(2);
    if (operation === 'banner' && target && args.length === 1 && /^[01]$/.test(args[0])) {
        console.log(verifiedGuestCommandBanner(target, args[0] === '1'));
    } else if (operation === 'copy' && target && args.length >= 2 && args.length % 2 === 0) {
        const members = [];
        for (let index = 0; index < args.length; index += 2) members.push([args[index], args[index + 1]]);
        const result = copyVerifiedGuestArchiveMembers(target, members);
        console.log(JSON.stringify(result.length === 1 ? result[0] : result, null, 2));
    } else {
        throw new Error('Expected banner FILE XP_FLAG or copy DEST MEMBER FILE [MEMBER FILE ...]');
    }
}
