import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile } from '../../observation/fixture-process.mjs';

const [mode, ...args] = process.argv.slice(2);
const checks = new Map([
    ['hash', [hashBuckets, 'Regdat']], ['large', [largeHive, 'System']],
    ['space', [freeSpace, 'System']], ['shared', [sharedStrings]]
]);
assert(checks.has(mode), 'Expected hash, large, space or shared');
const [check, ...required] = checks.get(mode);
const options = fixtureOptions(['Reg', 'Out', ...required], [], args);
const reg = fs.realpathSync(options.Reg);
const output = freshEvidence('Out', ['--out', options.Out]);
const at = name => path.join(output, name);
const read = file => fs.readFileSync(file);

function run(...values) {
    return execFileSync(reg, values.map(String), { encoding: 'ascii', timeout: 30000, windowsHide: true });
}

function list(file, limit, ...extra) {
    return run('list', file, 0, limit, ...extra).trimEnd().split(/\r?\n/).map(line => line.split('\t'));
}

function batch(source, destination, changes, ...extra) {
    const script = destination.replace(/\.dat$/, '.tsv');
    const rows = changes.map(([row, value]) => ['SET', row[1], row[2], row[2], row[5], value.toString('hex')].join('\t'));
    fs.writeFileSync(script, ['HIVE\t' + hashFile(source).toLowerCase(), ...rows].join('\n') + '\n', 'ascii');
    run('batch', source, destination, script, ...extra);
}

function updateChecksum(data, start, size, sumOffset) {
    data.writeUInt32LE(0, sumOffset);
    let sum = 0;
    for (let offset = start; offset < start + size; offset += 4) sum += data.readUInt32LE(offset);
    data.writeUInt32LE(-sum >>> 0, sumOffset);
}

function hashBuckets() {
    const source = options.Regdat;
    const first = list(source, 1, '--codepage', 932)[1];
    const names = [
        ['long', Buffer.from('prefix-' + 'a'.repeat(39) + '-tail'), 932],
        ['dbcs932', Buffer.from('433a5c815c5c66696c652e657865', 'hex'), 932],
        ['dbcs936', Buffer.from('433a5cd6d0cec45c66696c652e657865', 'hex'), 936]
    ];
    for (const [label, value, codepage] of names) {
        const result = at(label + '.dat');
        batch(source, result, [[first, value]], '--codepage', codepage);
        const data = read(result);
        const stringNode = data.readUInt16LE(32 + Number(first[1]) * 8 + 6);
        const hashes = data.readUInt16LE(28);
        let actual;
        for (let bucket = 1; bucket <= hashes; ++bucket) {
            const seen = new Set();
            let current = data.readUInt16LE(32 + bucket * 8);
            while (current !== bucket) {
                assert(!seen.has(current), 'Hash chain did not return to its bucket');
                seen.add(current);
                if (current === stringNode) actual = bucket;
                current = data.readUInt16LE(32 + current * 8);
            }
        }
        let total = 0;
        const signed = byte => byte > 127 ? byte - 256 : byte;
        const prefix = value.subarray(0, 39);
        for (let index = 0; index < prefix.length; ++index) {
            const byte = prefix[index];
            const lead = codepage === 932 ? (byte >= 0x81 && byte <= 0x9f) || (byte >= 0xe0 && byte <= 0xfc) :
                byte >= 0x81 && byte <= 0xfe;
            if (lead) {
                total += signed(byte);
                if (index + 1 < prefix.length) total += signed(prefix[++index]);
            } else total += signed(byte >= 0x61 && byte <= 0x7a ? byte - 32 : byte);
        }
        assert.equal(actual, (total & 0xffff) % hashes + 1, label);
        list(result, 1, '--codepage', codepage);
        console.log('PASS SHCC ' + label + ' 39-byte and signed-byte bucket round trip');
    }
}

function largeHive() {
    const original = read(options.System);
    const count = original.readUInt16LE(16), blockSize = 65536;
    const data = Buffer.alloc(original.length + blockSize * 256);
    original.copy(data);
    for (let index = 0; index < 256; ++index) {
        const start = original.length + index * blockSize;
        data.write('RGDB', start, 'ascii');
        data.writeUInt32LE(blockSize, start + 4);
        data.writeUInt32LE(blockSize - 32, start + 8);
        data.writeUInt16LE(count + index, start + 14);
        data.writeUInt32LE(32, start + 16);
    }
    data.writeUInt16LE(count + 256, 16);
    if (data.readUInt32LE(18) & 4) updateChecksum(data, 0, 32, 12);
    assert(data.length > 16 * 1024 * 1024);
    const source = at('large.dat'), candidate = at('copy.dat');
    fs.writeFileSync(source, data);
    const rows = list(source, 2);
    assert.equal(rows.length, 4);
    assert.deepEqual(rows.at(-1), ['NEXT', '2']);
    batch(source, candidate, []);
    assert.equal(hashFile(candidate), hashFile(source));
    console.log('PASS ' + data.length + ' byte CREG, bounded two-row page and exact no-op copy');
}

function freeSpace() {
    const original = read(options.System);
    const block = original.readUInt32LE(8);
    const oldSize = original.readUInt32LE(block + 4);
    const end = block + oldSize;
    let entry = block + 32, last;
    while (entry < end && original.readUInt32LE(entry)) {
        last = entry;
        entry += original.readUInt32LE(entry);
    }
    assert(entry === end && last !== undefined && original.readUInt16LE(last + 4) === 0xffff && oldSize < 65536);
    const growth = 65536 - oldSize;
    const data = Buffer.concat([original.subarray(0, end), Buffer.alloc(growth), original.subarray(end)]);
    data.writeUInt32LE(data.readUInt32LE(last) + growth, last);
    data.writeUInt32LE(65536, block + 4);
    data.writeUInt32LE(data.readUInt32LE(block + 8) + growth, block + 8);
    if (data.readUInt32LE(block + 12) & 4) updateChecksum(data, block, 65536, block + 28);
    const source = at('full-block.dat'), candidate = at('new.dat'), smaller = at('smaller.dat');
    fs.writeFileSync(source, data);
    const row = list(source, 1)[1];
    const replacement = Buffer.from('new-value-' + 'x'.repeat(1024));
    batch(source, candidate, [[row, replacement]]);
    const written = read(candidate);
    assert.equal(written.length, data.length);
    assert.equal(written.readUInt32LE(block + 4), 65536);
    assert.equal(list(candidate, 1)[1][5], replacement.toString('hex'));
    batch(source, smaller, [[row, Buffer.alloc(0)]]);
    const reduced = read(smaller);
    let free;
    for (let start = block + 32; start < block + 65536;) {
        const length = reduced.readUInt32LE(start);
        if (!length) break;
        if (reduced.readUInt16LE(start + 4) === 0xffff) free = [start, length];
        start += length;
    }
    assert(free && free[0] + free[1] === block + 65536);
    assert.equal(reduced.readUInt32LE(block + 8), free[1]);
    console.log('PASS CREG full-size block reuses and extends its trailing free entry');
}

function sharedStrings() {
    const nodes = [[0,2,0,0], [4,0,0,0], [3,0,4,6], [0,0,5,6], [5,1,1,2], [6,1,1,5], [1,2,6,8]];
    function fixture(table, heap) {
        const data = Buffer.alloc(32 + table.length * 8 + heap.length);
        data.write('SHCC3.10', 'ascii');
        [32, 32, table.length, 32 + table.length * 8, heap.length].forEach((word, i) => data.writeUInt32LE(word, 8 + i * 4));
        data.writeUInt16LE(1, 28);
        table.forEach((node, i) => node.forEach((word, j) => data.writeUInt16LE(word, 32 + i * 8 + j * 2)));
        heap.copy(data, 32 + table.length * 8);
        return data;
    }
    function rows(file) {
        const listing = list(file, 10);
        assert.deepEqual(listing.at(-1), ['NEXT', 'END']);
        return listing.slice(1, -1);
    }
    const values = file => rows(file).map(row => Buffer.from(row[5], 'hex').toString());
    const namedValues = file => rows(file).map(row => [Buffer.from(row[3], 'hex').toString(), Buffer.from(row[5], 'hex').toString()]);
    const source = at('source.dat'), split = at('split.dat'), merged = at('merged.dat'), cleared = at('cleared.dat');
    const before = fixture(nodes, Buffer.from('\x09\0a\x0b\0b\x0d\0common'));
    fs.writeFileSync(source, before);
    assert.deepEqual(namedValues(source), [['a', 'common'], ['b', 'common']]);
    batch(source, split, [[rows(source)[0], Buffer.from('changed')]]);
    assert.deepEqual(values(split), ['changed', 'common']);
    assert.equal(read(split).readUInt32LE(16), 8);
    batch(split, merged, [[rows(split)[1], Buffer.from('changed')]]);
    assert.deepEqual(values(merged), ['changed', 'changed']);
    assert.equal(read(merged).readUInt16LE(30), 6);
    batch(merged, cleared, [[rows(merged)[0], Buffer.alloc(0)]]);
    assert.deepEqual(namedValues(cleared), [['b', 'changed']]);
    assert.deepEqual(read(source), before);

    const root = at('root.dat'), rootEdited = at('root-edited.dat');
    const rootData = Buffer.from(before);
    rootData.writeUInt16LE(6, 38);
    rootData.writeUInt16LE(3, 82);
    fs.writeFileSync(root, rootData);
    const first = rows(root)[0];
    assert.equal(first[1], '0');
    assert.equal(first[3], '');
    batch(root, rootEdited, [[first, Buffer.from('root only')]]);
    assert.deepEqual(values(rootEdited), ['root only', 'common', 'common']);

    const large = at('large.dat'), compact = at('compact.dat');
    nodes[6] = [1,2,60000,8];
    fs.writeFileSync(large, fixture(nodes, Buffer.from('\x09\0a\x0b\0b\x0d\0' + 'a'.repeat(60000))));
    batch(large, compact, rows(large).map((row, i) => [row, Buffer.alloc(4000, i === 0 ? 'x' : 'y')]));
    assert.deepEqual(values(compact), ['x'.repeat(4000), 'y'.repeat(4000)]);
    assert(fs.statSync(compact).size < 9000);

    const owner = at('bad-owner.dat');
    const bad = Buffer.from(before);
    bad[32 + nodes.length * 8] ^= 2;
    fs.writeFileSync(owner, bad);
    assert.throws(() => list(owner, 1), error => error.status === 1);
    console.log('PASS SHCC shared values, node-table growth, string reuse, free chain and owner validation');
}

check();
