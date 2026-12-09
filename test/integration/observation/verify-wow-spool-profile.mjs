import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';

const { PackageRoot, RepositoryRoot = repo } = fixtureOptions(['PackageRoot'], ['RepositoryRoot']);
const source = path.join(fs.realpathSync(PackageRoot), 'system32/WINSPOOL.EXE');
const manifest = JSON.parse(fs.readFileSync(path.join(RepositoryRoot, 'assets/winnt-guest-manifest.json'), 'utf8'));
const members = manifest.files.filter(row => row.path === 'WINNT/SYSTEM32/WINSPOOL.EXE');
assert.equal(members.length, 1);
const member = members[0], sha256 = hashFile(source);
assert.equal(sha256, member.sha256.toUpperCase(), 'Unrecognized XP WINSPOOL.EXE');
const bytes = fs.readFileSync(source);
const ne = bytes.readUInt32LE(0x3c);
assert.equal(bytes.length, member.bytes);
assert.equal(bytes.readUInt16LE(ne), 0x454e);
assert.equal(bytes.readUInt16LE(ne + 0x1e), 1, 'Unexpected module dependencies');
const modules = ne + bytes.readUInt16LE(ne + 0x28);
const names = ne + bytes.readUInt16LE(ne + 0x2a);
const name = names + bytes.readUInt16LE(modules);
const dependency = bytes.toString('ascii', name + 1, name + 1 + bytes.readUInt8(name));
assert.equal(dependency, 'KERNEL');
const segments = ne + bytes.readUInt16LE(ne + 0x22);
const code = bytes.readUInt16LE(segments) * 2 ** bytes.readUInt16LE(ne + 0x32);
for (const [offset, expected] of [[0x10, '6a0c68000068c401'], [0x1d, '6a1a68000068c501'], [0x2a, '6a1268000068c601']])
    assert.equal(bytes.subarray(code + offset, code + offset + 8).toString('hex'), expected, 'Original spool thunk ABI mismatch');
assert.equal(bytes.readUInt8(code + 0x41), 0xcc, 'Original ExtTextOut limitation changed');
console.log(JSON.stringify({ result: 'XP_WINSPOOL_NE_PROFILE_OK', source, sha256, bytes: bytes.length,
    role: 'Immutable original WOW16 printing facade', imports: [dependency],
    limitations: ['Original ExtTextOut export executes int 3'] }, null, 2));
