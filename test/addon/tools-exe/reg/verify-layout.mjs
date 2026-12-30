import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile } from '../../../support/fixture-process.mjs';
import { systemRoot } from '../../../support/addon-format-evidence.mjs';
import { cliCases, cliOptions } from '../cli.mjs';

export async function registry(argv, remaining) {
    const capturedTool = cliOptions();
    const [mode, ...args] = argv;
    const checks = new Map([
        ['space', [freeSpace, 'System']], ['shared', [sharedStrings]], ['creg', [smallCreg]],
        ['batch', [verifyTransactions, 'Win95']],
        ['malformed', [verifyMalformed, 'System']]
    ]);
    assert(checks.has(mode), 'Expected space, shared, creg, batch or malformed');
    const [check, ...required] = checks.get(mode);
    const options = fixtureOptions(['Reg', 'Out', ...required], [], args);
    const reg = fs.realpathSync(options.Reg);
    const output = freshEvidence('Out', ['--out', options.Out]);
    const at = name => path.join(output, name);
    const read = file => fs.readFileSync(file);

    function run(...values) {
        return execFileSync(reg, values.map(String), { encoding: 'ascii', timeout: remaining(30000), ...capturedTool });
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

    function hashBuckets(source) {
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

    function fixture(table, heap, buckets = 1) {
        const data = Buffer.alloc(32 + table.length * 8 + heap.length);
        data.write('SHCC3.10', 'ascii');
        [32, 32, table.length, 32 + table.length * 8, heap.length].forEach((word, i) => data.writeUInt32LE(word, 8 + i * 4));
        data.writeUInt16LE(buckets, 28);
        table.forEach((node, i) => node.forEach((word, j) => data.writeUInt16LE(word, 32 + i * 8 + j * 2)));
        heap.copy(data, 32 + table.length * 8);
        return data;
    }

    // Cross both 17- and 29-row page boundaries. Two keys share a value,
    // so changing either must leave the other key's value intact.
    function pagedHive() {
        const buckets = 13, count = 31;
        const table = Array.from({length: buckets + 1}, (_, i) => [i,0,0,0]);
        const heap = [];
        function string(text, refs = 1) {
            const bytes = Buffer.from(text);
            const bucket = 1 + bytes.reduce((sum, byte) => sum + byte, 0) % buckets;
            const id = table.length;
            table.push([table[bucket][0], refs, bytes.length, heap.length + 2]);
            table[bucket][0] = id;
            heap.push(id * 2 + 1, 0, ...bytes);
            return id;
        }
        const common = string('SHARED', 2);
        for (let i = count - 1; i >= 0; --i) {
            const name = string('K' + i), value = i < 2 ? common : string('V' + i);
            table[0][1] = table.push([table[0][1], 0, name, value]) - 1;
        }
        return fixture(table, Buffer.from(heap), buckets);
    }

    async function sharedStrings() {
        const nodes = [[0,2,0,0], [4,0,0,0], [3,0,4,6], [0,0,5,6], [5,1,1,2], [6,1,1,5], [1,2,6,8]];
        function rows(file) {
            const listing = list(file, 10);
            assert.deepEqual(listing.at(-1), ['NEXT', 'END']);
            return listing.slice(1, -1);
        }
        const values = entries => entries.map(row => Buffer.from(row[5], 'hex').toString());
        const namedValues = entries => entries.map(row => [Buffer.from(row[3], 'hex').toString(), Buffer.from(row[5], 'hex').toString()]);
        const source = at('source.dat'), split = at('split.dat'), merged = at('merged.dat'), cleared = at('cleared.dat');
        const before = fixture(nodes, Buffer.from('\x09\0a\x0b\0b\x0d\0common'));
        fs.writeFileSync(source, before);
        const initial = rows(source);
        assert.deepEqual(namedValues(initial), [['a', 'common'], ['b', 'common']]);
        batch(source, split, [[initial[0], Buffer.from('changed')]]);
        const separated = rows(split);
        assert.deepEqual(values(separated), ['changed', 'common']);
        assert.equal(read(split).readUInt32LE(16), 8);
        batch(split, merged, [[separated[1], Buffer.from('changed')]]);
        const joined = rows(merged);
        assert.deepEqual(values(joined), ['changed', 'changed']);
        assert.equal(read(merged).readUInt16LE(30), 6);
        batch(merged, cleared, [[joined[0], Buffer.alloc(0)]]);
        assert.deepEqual(namedValues(rows(cleared)), [['b', 'changed']]);
        assert.deepEqual(read(source), before);

        assert.equal(spawnSync(reg, ['flags', source], {timeout: remaining(), ...capturedTool}).status, 1, 'SHCC has no CREG flags');
        const root = at('root.dat'), rootEdited = at('root-edited.dat');
        const rootData = Buffer.from(before);
        rootData.writeUInt16LE(6, 38);
        rootData.writeUInt16LE(3, 82);
        fs.writeFileSync(root, rootData);
        const first = rows(root)[0];
        assert.equal(first[1], '0');
        assert.equal(first[3], '');
        batch(root, rootEdited, [[first, Buffer.from('root only')]]);
        assert.deepEqual(values(rows(rootEdited)), ['root only', 'common', 'common']);

        const large = at('large.dat'), compact = at('compact.dat');
        nodes[6] = [1,2,60000,8];
        fs.writeFileSync(large, fixture(nodes, Buffer.from('\x09\0a\x0b\0b\x0d\0' + 'a'.repeat(60000))));
        batch(large, compact, rows(large).map((row, i) => [row, Buffer.alloc(4000, i === 0 ? 'x' : 'y')]));
        assert.deepEqual(values(rows(compact)), ['x'.repeat(4000), 'y'.repeat(4000)]);
        assert(fs.statSync(compact).size < 9000);

        const owner = at('bad-owner.dat');
        const bad = Buffer.from(before);
        bad[32 + nodes.length * 8] ^= 2;
        fs.writeFileSync(owner, bad);
        assert.throws(() => list(owner, 1), error => error.status === 1);
        console.log('PASS SHCC shared values, node-table growth, string reuse, free chain and owner validation');
        const paged = at('paged.dat');
        fs.writeFileSync(paged, pagedHive());
        hashBuckets(paged);
        verifyTransactions(paged);
        return verifyMalformed(paged);
    }

    async function verifyFlags(data) {
        const source = at('flags.dat'), output = at('flags-new.dat'), restored = at('restored.dat');
        const original = Buffer.from(data);
        original.writeUInt16LE(0x0060, 18);
        fs.writeFileSync(source, original);
        assert.equal(run('flags', source).trim(), 'CREG flags: 0x0060');
        run('flags', source, output, '--clear', '0x40');
        const expected = Buffer.from(original);
        expected[18] = 0x20;
        assert.deepEqual(read(output), expected);
        run('flags', output, restored, '--set', '0X40');
        assert.deepEqual(read(restored), original);
        assert.equal(spawnSync(reg, ['flags', source, output, '--set', '0x80'], {timeout: remaining(), ...capturedTool}).status, 1);
        assert.deepEqual(read(output), expected);
        assert.deepEqual(read(source), original);

        const refused = at('invalid-flags.dat');
        const invalid = ['0x04', '0x44', '0x10000', '-1', '0x', '0x1z', '40'].map(mask => ['--clear', mask]);
        invalid.push(['--reset', '0x40'], ['--set', '0x4']);
        const vectors = invalid.map((args, index) => ({ args: ['flags', source, refused, ...args], direct: index === 0 }));
        const driverSha256 = await cliCases(reg, vectors, remaining, 90000);
        const cases = vectors.map(({args, direct, result: {exit, elapsedMs}}) => {
            assert.equal(exit, 64, args.join(' '));
            return { flags: args.slice(3), direct, exit, elapsedMs };
        });
        original.writeUInt16LE(0x0064, 18);
        updateChecksum(original, 0, 32, 12);
        fs.writeFileSync(source, original);
        const checked = at('checked.dat');
        run('flags', source, checked, '--set', '0x8000');
        expected.writeUInt16LE(0x8064, 18);
        updateChecksum(expected, 0, 32, 12);
        assert.deepEqual(read(checked), expected);
        assert.equal(run('flags', checked).trim(), 'CREG flags: 0x8064');
        original[12] ^= 1;
        fs.writeFileSync(source, original);
        assert.equal(spawnSync(reg, ['flags', source, refused, '--set', '0x10'], {timeout: remaining(), ...capturedTool}).status, 1);
        assert(!fs.existsSync(refused));
        console.log('PASS CREG header flags, checksum, protected bits and output preservation');
        return { driverSha256, cases };
    }

    async function smallCreg() {
        const block = 120, blockSize = 256, entry = block + 32;
        const data = Buffer.alloc(block + blockSize);
        data.write('CREG');
        data.writeUInt16LE(1, 6);
        data.writeUInt32LE(block, 8);
        data.writeUInt16LE(1, 16);
        data.write('RGKN', 32);
        data.writeUInt32LE(block - 32, 36);
        data.writeUInt32LE(32, 40);
        // Root navigation node and its one child, the Demo key in block zero.
        data.writeUInt32LE(0xffffffff, 76);
        data.writeUInt32LE(60, 80);
        data.writeUInt32LE(0xffffffff, 84);
        data.writeUInt32LE(0xffffffff, 88);
        data.writeUInt32LE(32, 104);
        data.writeUInt32LE(0xffffffff, 108);
        data.writeUInt32LE(0xffffffff, 112);
        data.write('RGDB', block);
        data.writeUInt32LE(blockSize, block + 4);
        data.writeUInt32LE(4, block + 12);
        data.writeUInt16LE(4, entry + 12);
        data.writeUInt16LE(2, entry + 14);
        data.write('Demo', entry + 20);
        let pos = entry + 24;
        for (const [name, type, bytes] of [['Text', 1, Buffer.from('old\0')], ['Raw', 3, Buffer.from([0, 255])]]) {
            data.writeUInt32LE(type, pos);
            data.writeUInt16LE(name.length, pos + 8);
            data.writeUInt16LE(bytes.length, pos + 10);
            data.write(name, pos + 12);
            bytes.copy(data, pos + 12 + name.length);
            pos += 12 + name.length + bytes.length;
        }
        data.writeUInt32LE(pos - entry, entry);
        data.writeUInt32LE(pos - entry, entry + 8);
        const free = data.length - pos;
        data.writeUInt32LE(free, pos);
        data.writeUInt16LE(0xffff, pos + 4);
        data.writeUInt32LE(free, block + 8);
        data.writeUInt32LE(blockSize - free, block + 16);
        updateChecksum(data, block, blockSize, block + 28);

        const flags = await verifyFlags(data);
        const source = at('demo.dat'), candidate = at('changed.dat'), refused = at('refused.dat');
        fs.writeFileSync(source, data);
        const rows = list(source, 10);
        assert.deepEqual(rows.at(-1), ['NEXT', 'END']);
        const fields = row => [row[2], Buffer.from(row[3], 'hex').toString(), Buffer.from(row[4], 'hex').toString(), row[5]];
        assert.deepEqual(rows.slice(1, -1).map(fields),
            [['1', 'Demo', 'Text', '6f6c6400'], ['3', 'Demo', 'Raw', '00ff']]);
        assert.deepEqual(list(source, 1).at(-1), ['NEXT', '1']);
        assert.deepEqual(run('list', source, 1, 1).trimEnd().split(/\r?\n/)[1].split('\t'), rows[2]);
        const replacement = Buffer.from('longer value\0');
        batch(source, candidate, [[rows[1], replacement]]);
        assert.deepEqual(list(candidate, 10).slice(1, -1).map(fields),
            [['1', 'Demo', 'Text', replacement.toString('hex')], ['3', 'Demo', 'Raw', '00ff']]);
        assert.equal(read(candidate).length, data.length);
        assert.deepEqual(read(source), data);
        const changes = at('stale.tsv');
        fs.writeFileSync(changes, 'HIVE\t' + '0'.repeat(64) + '\n');
        assert.throws(() => run('batch', source, refused, changes), error => error.status === 1);
        assert(!fs.existsSync(refused));
        assert.deepEqual(read(source), data);
        console.log('PASS synthetic CREG navigation, typed values, pagination, batch update and stale identity refusal');
        return { flags };
    }

    function verifyTransactions(shcc) {
        const parse = (file, start, size) => run('list', file, start, size).trimEnd().split(/\r?\n/)
            .map(line => line.split('\t'));
        function pages(file, limit) {
            const hash = hashFile(file).toLowerCase();
            const results = [];
            const seen = new Set();
            let cursor = 0;
            let identity;
            while (true) {
                const [header, ...records] = parse(file, cursor, limit);
                assert(header.length === 3 && header[0] === 'HIVE' && header[1] === hash, 'Invalid hive identity');
                if (identity) assert.deepEqual(header, identity);
                identity = header;
                const footer = records.pop();
                assert(footer?.length === 2 && footer[0] === 'NEXT' && records.length <= limit, 'Invalid page boundary');
                for (const row of records) {
                    assert(row.length === 6 && row[0] === 'ROW' && !seen.has(row[1]), 'Invalid or duplicate hive row');
                    seen.add(row[1]);
                    results.push(row);
                }
                if (footer[1] === 'END') break;
                const next = Number(footer[1]);
                assert(next === cursor + records.length && next > cursor, 'Non-advancing page cursor');
                cursor = next;
            }
            return results;
        }

        const key = row => JSON.stringify(row.slice(2));
        const frequency = rows => {
            const counts = new Map();
            for (const row of rows) counts.set(key(row), (counts.get(key(row)) ?? 0) + 1);
            return counts;
        };
        const expectsFailure = (callback, status = 1) => assert.throws(callback, error => error.status === status);
        const sources = shcc ? [['shcc', shcc]] : [];
        if (options.Win95) for (const hive of ['system', 'user'])
            sources.push([hive, path.join(options.Win95, hive.toUpperCase() + '.DAT')]);
        let rootProof;
        for (const [label, source] of sources) {
            const rows = pages(source, 256);
            assert.deepEqual(pages(source, 17), rows);
            assert(rows.length && rows.every(row => row[3]), 'Missing registry key');
            const before = hashFile(source);
            if (label === 'system') rootProof = { sha256: before, root: systemRoot(rows) };
            const updates = [];
            if (label === 'shcc') {
                const groups = new Map();
                for (const row of rows) {
                    if (!groups.has(row[5])) groups.set(row[5], []);
                    groups.get(row[5]).push(row);
                }
                const [first, alias] = [...groups.values()].find(group => group.length >= 2);
                updates.push([first, Buffer.from('Q:\\long path\\program.exe %1')]);
                updates.push([rows.find(row => row !== first && row !== alias), Buffer.from('Other independent value')]);
            } else {
                updates.push([rows.find(row => row[2] === '1'), Buffer.from('Q:\\longer root\\test.exe')]);
                updates.push([rows.find(row => row[2] !== '1'), Buffer.from('\x00\x01\xfe\xffbinary', 'latin1')]);
            }
            const candidate = at(label + '.dat');
            batch(source, candidate, updates);
            const expected = frequency(rows);
            for (const [row, data] of updates) {
                const existing = key(row);
                const updated = key([...row.slice(0, 5), data.toString('hex')]);
                const count = expected.get(existing) - 1;
                if (count) expected.set(existing, count);
                else expected.delete(existing);
                expected.set(updated, (expected.get(updated) ?? 0) + 1);
            }
            assert.deepEqual(frequency(pages(candidate, 29)), expected);
            const candidateBefore = hashFile(candidate);
            expectsFailure(() => run('batch', source, candidate, candidate.replace(/\.dat$/, '.tsv')));
            assert.equal(hashFile(candidate), candidateBefore);

            const changes = at(label + '-bad.tsv');
            const [first, replacement] = updates[0];
            const line = (row, newType = row[2]) =>
                ['SET', row[1], row[2], newType, row[5], replacement.toString('hex')].join('\t');
            for (const [name, hash, lines] of [
                ['stale', '0'.repeat(64), [line(first)]],
                ['duplicate', before, [line(first), line(first)]],
                ['mismatch', before, [line([...first.slice(0, 5), first[5] + '21'])]]
            ]) {
                fs.writeFileSync(changes, ['HIVE\t' + hash.toLowerCase(), ...lines].join('\n') + '\n');
                const refused = at(label + '-' + name + '.dat');
                expectsFailure(() => run('batch', source, refused, changes));
                assert(!fs.existsSync(refused), 'Failed batch produced a candidate');
            }
            expectsFailure(() => run('list', source, rows.length + 1, 10));
            expectsFailure(() => run('list', source, 0, 0), 64);
            const noop = at(label + '-noop.dat');
            batch(source, noop, []);
            assert.equal(hashFile(noop), before);

            const selected = rows[0];
            const type = selected[2] === '3' ? '4' : '3';
            const data = Buffer.from('typed').toString('hex');
            fs.writeFileSync(changes, 'HIVE\t' + before.toLowerCase() + '\n' +
                ['SET', selected[1], selected[2], type, selected[5], data].join('\t') + '\n');
            const typed = at(label + '-typed.dat');
            if (label === 'shcc') {
                expectsFailure(() => run('batch', source, typed, changes));
                assert(!fs.existsSync(typed));
            } else {
                run('batch', source, typed, changes);
                assert(pages(typed, 256).some(row => row[2] === type && row[3] === selected[3] &&
                    row[4] === selected[4] && row[5] === data), 'Typed change missing');
            }
            assert.equal(hashFile(source), before);
            console.log('PASS ' + label + ' ' + rows.length + ' values; pagination, batch and rejection cases');
        }
        return rootProof;
    }

    async function verifyMalformed(shcc) {
        const spawn = (tool, args) => {
            const result = spawnSync(tool, args, { timeout: remaining(10000), ...capturedTool });
            if (result.error) throw result.error;
            return result;
        };
        let entropy = 20261203;
        const next = limit => {
            entropy = (entropy * 48271) % 2147483647;
            return entropy % limit;
        };
        for (const [label, source] of [['shcc', shcc], ['creg', options.System]]) {
            if (!source) {
                // Keep CREG's original deterministic corpus when SHCC ran in the medium suite.
                if (label === 'shcc') for (let i = 0; i < 20 + 15 * (1 + 2 + 3 + 4) * 2; ++i) next(1);
                continue;
            }
            const original = fs.readFileSync(source);
            const file = shcc || at(label + '.dat');
            const listing = () => spawn(reg, ['list', file, '0', '1']);
            if (!shcc) fs.writeFileSync(file, original);
            assert.equal(listing().status, 0, 'Valid small input failed: ' + label);
            const vectors = [];
            for (let index = 0; index < 80; ++index) {
                const bytes = Buffer.from(original);
                if (index >= 20) {
                    for (let flip = 0; flip < 1 + index % 4; ++flip) bytes[next(bytes.length)] ^= 1 << next(8);
                }
                const input = index < 20 ? bytes.subarray(0, next(bytes.length)) : bytes;
                if (shcc) {
                    vectors.push({args: ['list', ':vector', '0', '1'], input});
                    continue;
                }
                fs.writeFileSync(file, input);
                const result = listing();
                assert([0, 1].includes(result.status), label + ' input ' + index + ' returned ' + result.status);
            }
            if (shcc) {
                const valid = {args: ['list', ':vector', '0', '1'], input: original};
                const driverSha256 = await cliCases(reg, [valid, ...vectors], remaining);
                assert.equal(valid.result.exit, 0, 'SHCC vector reader must accept intact input');
                for (const [i, {result}] of vectors.entries()) assert([0, 1].includes(result.exit), 'SHCC input ' + i);
                return { driverSha256, malformed: vectors.length };
            }
            console.log('PASS ' + label + ' valid input and 80 malformed inputs');
        }
    }

    return check();
}

if (import.meta.main) await registry(process.argv.slice(2), ms => ms);
