import { withFileVectors } from '../../../addon/tools-exe/cli.mjs';
import assert from 'node:assert/strict';
import { spawnSync } from '../../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashBytes, hashFile } from '../../../support/fixture-process.mjs';
import { systemRoot, shellLinkFields } from '../../../support/addon-format-evidence.mjs';

const [mode, ...arguments_] = process.argv.slice(2);
const cases = new Map([
    ['links9x', { run: links9x, required: ['Win95', 'Win98', 'WinMe'] }],
    ['multisz', { run: multisz, required: ['System'], optional: ['RootProof'] }],
]);
const spec = cases.get(mode);
assert(spec, 'Expected ' + [...cases.keys()].join(', '));
const options = fixtureOptions(['Bin', 'Out', ...spec.required], spec.optional, arguments_);
const binaries = fs.realpathSync(options.Bin);
const out = freshEvidence('Out', ['--out', options.Out]);
const at = name => path.join(out, name);
const read = file => fs.readFileSync(file);

function execute(image, args, { succeeds = true, exit, ...settings } = {}) {
    const result = spawnSync(image, args.map(String), { timeout: 60000, ...settings });
    if (result.error) throw result.error;
    assert(Number.isInteger(result.status) && result.status >= 0 && result.status <= 255,
        'Command did not exit normally: ' + image + ' (' + result.status + ')');
    const diagnostic = [image, ...args, result.status, result.stdout, result.stderr].join(' ');
    if (exit !== undefined) assert.equal(result.status, exit, diagnostic);
    else assert.equal(result.status === 0, succeeds, diagnostic);
    return result.stdout;
}

function tool(name, ...args) {
    return execute(path.join(binaries, name + '.exe'), args);
}

function links9x() {
    return withFileVectors('lnk', verifyLinks);
}

async function verifyLinks(bind) {
    const writable = new Set(), distinct = new Set();
    for (const system of ['Win95', 'Win98', 'WinMe']) {
        const inputs = fs.readdirSync(options[system], { recursive: true, withFileTypes: true })
            .filter(entry => entry.isFile() && /\.lnk$/i.test(entry.name))
            .map(entry => path.join(entry.parentPath, entry.name)).sort();
        assert(inputs.length, 'Missing original shortcuts for ' + system);
        const physical = new Set();
        for (const source of inputs) {
            const bytes = read(source), sha = hashBytes(bytes);
            distinct.add(sha);
            const copy = at(system + '-' + physical.size + '.lnk');
            const vector = bind(copy, bytes, 60000);
            const show = ['show', copy, '--codepage', '936'];
            const before = await vector.run(show);
            assert.equal(before.exit, 0, source);
            const fields = shellLinkFields(before.stdout);
            const { TARGET, WRITABLE } = fields;
            // Preserve the 95 drive relocation and use a short target for later PIDLs.
            const destination = system === 'Win95' ? TARGET.replace('C:\\', 'O:\\') : 'O:\\WINDOWS\\APP.EXE';
            const update = ['update', copy, '--target', destination, '--codepage', '936'];
            const exit = WRITABLE === '0' ? 1 : 0;
            assert.equal((await vector.run(update)).exit, exit, source);
            if (exit) assert.deepEqual(vector.read(), bytes, source);
            else {
                assert.equal(WRITABLE, '1');
                writable.add(sha);
                const after = await vector.run(show);
                assert.equal(after.exit, 0, source);
                const actual = shellLinkFields(after.stdout);
                assert.equal(actual.TARGET, destination);
                assert.equal(actual.PIDL, '1');
            }
            // Prove both real file transactions on each OS where that class exists.
            if (!physical.has(WRITABLE)) {
                physical.add(WRITABLE);
                fs.copyFileSync(source, copy, fs.constants.COPYFILE_EXCL);
                assert.deepEqual(shellLinkFields(tool('lnk', ...show)), fields);
                execute(path.join(binaries, 'lnk.exe'), update, { exit });
                assert.deepEqual(read(copy), vector.read(), source);
            }
            assert.deepEqual(read(source), bytes, source);
        }
        console.log('PASS', system, 'shortcuts', inputs.length, 'physical transactions', physical.size);
    }
    assert(distinct.size >= 20 && writable.size >= 20, 'Expected 20 distinct writable Win9x shortcuts');
}

function readRegistryRows(reg, hive, limit, onePage = false, options = []) {
    const rows = [];
    let cursor = 0;
    for (;;) {
        const page = execute(reg, ['list', hive, cursor, limit, ...options]).toString('ascii').trimEnd().split(/\r?\n/);
        assert(page.shift().startsWith('HIVE\t'), 'Missing registry identity');
        const [marker, next] = page.pop().split('\t');
        assert.equal(marker, 'NEXT');
        rows.push(...page.map(line => {
            const row = line.split('\t');
            assert.equal(row[0], 'ROW');
            assert.equal(row.length, 6);
            return row;
        }));
        if (onePage || next === 'END') return rows;
        const following = Number(next);
        assert(following === cursor + page.length && following > cursor, 'Registry pagination did not advance');
        cursor = following;
    }
}

function multisz() {
    const system = options.System;
    const reg = path.join(binaries, 'reg.exe');
    const rows = readRegistryRows(reg, system, 3, true);
    assert.equal(rows.length, 3);
    const values = [[7, 'O:\\OLD\\one\0O:\\OLD\\two\0\0'], [2, 'O:\\OLD\\three\0'], [3, 'O:\\OLD\\opaque\0']];
    const script = at('create.tsv');
    const lines = rows.map((row, i) => ['SET', row[1], row[2], values[i][0], row[5],
        Buffer.from(values[i][1], 'ascii').toString('hex')].join('\t'));
    fs.writeFileSync(script, ['HIVE\t' + hashFile(system).toLowerCase(), ...lines].join('\n') + '\n', 'ascii');
    const hive = at('fixture.dat'), migrated = at('migrated.dat');
    tool('reg', 'batch', system, hive, script);
    tool('winpath', 'replace-equal', hive, migrated, 'O:\\OLD', 'Q:\\NEW');
    const actual = readRegistryRows(reg, migrated, 3, true);
    assert.deepEqual(actual.map(row => Number(row[2])), [7, 2, 3]);
    assert.deepEqual(actual.map(row => Buffer.from(row[5], 'hex').toString('latin1')),
        ['Q:\\NEW\\one\0Q:\\NEW\\two\0\0', 'Q:\\NEW\\three\0', 'O:\\OLD\\opaque\0']);
    console.log('PASS WINPATH REG_MULTI_SZ and REG_EXPAND_SZ paths; binary data remains opaque');

    const rootHive = at('SYSTEM.DAT');
    fs.copyFileSync(system, rootHive);
    const before = hashFile(rootHive);
    const proof = options.RootProof && JSON.parse(options.RootProof);
    if (proof) assert.equal(proof.sha256, before);
    const expected = proof ? proof.root : systemRoot(readRegistryRows(reg, rootHive, 256));
    assert.equal(tool('winpath', 'discover', '95', out).toString('latin1').trimEnd(), 'OLD_ROOT=' + expected);
    assert.equal(hashFile(rootHive), before);
    execute(path.join(binaries, 'winpath.exe'), ['discover', '95', at('absent')], { succeeds: false });
    console.log('PASS Win95 registered-root discovery is read-only and rejects a missing hive');
}

await spec.run();
