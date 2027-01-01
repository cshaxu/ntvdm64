import assert from 'node:assert/strict';
import { toolFiles } from './files.mjs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../support/fixture-process.mjs';
import { cli, cliCases } from './cli.mjs';

export async function utilities(argv, remaining, files = toolFiles(false)) {
    const { fs, freshEvidence, hashFile } = files;
    const invoke = cli(remaining, 30000, files);
    const { Suite, BuildRoot, Pif, Hash, ReleaseRoot, Szdd } = fixtureOptions(['Suite', 'BuildRoot'], ['Pif', 'Hash', 'ReleaseRoot', 'Szdd'], argv);
    assert(['pif-hash', 'pif-root', 'szdd', 'all'].includes(Suite), 'Unknown patch utility suite');
    const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
    const release = fs.realpathSync(ReleaseRoot ?? path.join(repo, 'assets/release/addon.tools'));
    const pif = fs.realpathSync(Pif ?? path.join(release, 'PIF.EXE'));
    const hash = fs.realpathSync(Hash ?? path.join(release, 'HASH.EXE'));
    const results = [];
    const drivers = {};

    async function matrix(executable, vectors) {
        drivers[path.basename(executable)] = await cliCases(executable, vectors, remaining, 30000, files);
        for (const { name, direct, reject, expected, result: { exit, stdout, stderr, elapsedMs } } of vectors) {
            assert.equal(exit === 0, !reject, 'Unexpected exit for ' + name + ': ' + stderr);
            if (expected) checkFields(stdout, expected);
            results.push({ name, direct, exit, elapsedMs });
        }
    }

    async function run(name, executable, args, reject = false) {
        const { exit, stdout, stderr } = await invoke(executable, args);
        assert.equal(exit === 0, !reject, 'Unexpected exit for ' + name + ': ' + stderr);
        results.push({ name, exit });
        return stdout.trim();
    }
    function checkFields(text, expected) {
        const lines = text.split(/\r?\n/);
        for (const field of expected) assert(lines.includes(field), 'Missing ' + field);
    }
    function pifFields(title, program = 'COMMAND.COM', directory = 'C:\\DOS', args = '/P', profile = 'C:\\PATCH') {
        return ['--title', title, '--program', directory + '\\' + program, '--directory', directory, '--arguments', args,
            '--config', profile + '\\CONFIG.NT', '--autoexec', profile + '\\AUTOEXEC.NT'];
    }
    async function rejectUpdates(file, prefix, options) {
        const before = hashFile(file);
        const vectors = options.map((args, index) => {
            const copy = path.join(root, prefix + index + '.pif');
            fs.copyFileSync(file, copy, fs.constants.COPYFILE_EXCL);
            return { name: prefix + index, args: ['update', copy, ...args], reject: true, direct: index === 0 };
        });
        await matrix(pif, vectors);
        for (const {args: [, copy]} of vectors) assert.equal(hashFile(copy), before, copy);
    }

    if (Suite === 'pif-hash' || Suite === 'all') {
        const memoryArgs = ['--min-memory', '128', '--max-memory', '640'];
        const titles = ['VM identity A', 'VM reuse', 'Prompt probe B', 'Guest DOS', 'Scheduling prompt'];
        const samples = titles.map((title, index) => {
            const plain = path.join(root, 'plain-' + index + '.pif');
            const memory = path.join(root, 'memory-' + index + '.pif');
            const fields = ['--title', title, '--program', 'O:\\tmp\\FIXTURE\\PATCH\\A.COM', '--directory', 'O:\\tmp\\FIXTURE\\PATCH',
                '--arguments', '', '--config', '', '--autoexec', '', '--close-on-exit', '--w386-flags', '0x21002'];
            return { plain, memory, fields, index, direct: index === 0 };
        });
        const sample = path.join(root, 'sample.pif');
        const closer = path.join(root, 'close.pif');
        const legacy = path.join(root, 'legacy.pif');
        await matrix(pif, [
            { name: 'pif-create', args: ['create', sample, ...pifFields('Sample')] },
            { name: 'pif-show', args: ['show', sample], expected: ['TITLE=Sample', 'STANDARD.MAXMEM_KB=0', 'W386.MAX_XMS_KB=1024', 'NT31.FLAGS=0x00000000'] },
            { name: 'pif-close-create', args: ['create', closer, ...pifFields('Setup', 'SETUP.EXE', 'C:\\DOS', ''),
                '--close-on-exit', '--w386-max-xms', '65535', '--w386-flags', '0x1003', '--nt31-flags', '1'] },
            { name: 'pif-close-show', args: ['show', closer], expected: ['STANDARD.MS_FLAGS=0x10', 'STANDARD.CLOSE_ON_EXIT=YES',
                'W386.MAX_XMS_KB=65535', 'W386.FLAGS=0x00001003', 'NT31.FLAGS=0x00000001'] },
            { name: 'pif-update', args: ['update', sample, '--title', 'Edited', '--arguments', '/C VER',
                '--close-on-exit', '--w386-max-xms', '2048', '--w386-flags', '0x20', '--nt31-flags', '0x4'] },
            { name: 'pif-updated-show', args: ['show', sample], expected: ['TITLE=Edited', 'ARGUMENTS=/C VER', 'STANDARD.CLOSE_ON_EXIT=YES',
                'W386.MAX_XMS_KB=2048', 'W386.FLAGS=0x00000020', 'NT31.FLAGS=0x00000004'] },
            ...samples.flatMap(({plain, memory, fields, index, direct}) => [
                { name: 'pif-memory-plain-' + index, args: ['create', plain, ...fields], direct },
                { name: 'pif-memory-create-' + index, args: ['create', memory, ...fields, ...memoryArgs], direct }
            ])
        ]);
        const invalid = path.join(root, 'invalid.pif');
        const tampered = path.join(root, 'tampered.pif');
        fs.writeFileSync(invalid, 'not a pif');
        const bytes = fs.readFileSync(sample);
        // Verify on-disk offsets independently of PIF.EXE's own reader.
        const nt = 369 + 3 * 22 + 104;
        assert.equal(bytes.length, nt + 142);
        assert.equal(bytes.readUInt16LE(369 + 2 * 22 + 18), nt);
        assert.equal(bytes.readUInt16LE(nt + 140), 1);
        for (const [offset, name] of [[12, 'CONFIG.NT'], [76, 'AUTOEXEC.NT']])
            assert.equal(bytes.toString('ascii', nt + offset, bytes.indexOf(0, nt + offset)), 'C:\\PATCH\\' + name);
        const corrupted = Buffer.from(bytes);
        corrupted[10] ^= 1;
        fs.writeFileSync(tampered, corrupted);
        bytes[1] = 0;
        fs.writeFileSync(legacy, bytes);
        await matrix(pif, [
            { name: 'pif-invalid', args: ['show', invalid], reject: true },
            { name: 'pif-tampered', args: ['show', tampered], reject: true },
            { name: 'pif-legacy-show', args: ['show', legacy] },
            { name: 'pif-legacy-update', args: ['update', legacy, '--title', 'Legacy'] }
        ]);
        assert.equal(fs.readFileSync(legacy)[1], 0);
        for (const sample of samples) {
            const { plain, memory } = sample;
            const expected = fs.readFileSync(plain);
            const zeroChecksum = expected[1] === 0;
            const standardEnd = expected.indexOf('MICROSOFT PIFEX');
            const header = expected.indexOf('WINDOWS 386 3.0');
            assert(standardEnd > 0 && header > 0);
            const body = expected.readUInt16LE(header + 18);
            for (const offset of [32, body]) expected.writeUInt16LE(640, offset);
            for (const offset of [34, body + 2]) expected.writeUInt16LE(128, offset);
            expected[1] = expected.subarray(2, standardEnd).reduce((sum, value) => (sum + value) & 255, 0);
            assert.deepEqual(fs.readFileSync(memory), expected);
            if (zeroChecksum) expected[1] = 0;
            sample.expected = expected;
        }
        const checks = samples.flatMap(({plain, memory, index, direct}) => [
            { name: 'pif-memory-update-' + index, args: ['update', plain, ...memoryArgs], direct },
            { name: 'pif-memory-show-' + index, args: ['show', memory], direct }
        ]);
        await matrix(pif, [...checks,
            { name: 'pif-legacy-memory', args: ['update', legacy, ...memoryArgs] }
        ]);
        assert.equal(fs.readFileSync(legacy)[1], 0);
        for (const {plain, index, expected} of samples) {
            assert.deepEqual(fs.readFileSync(plain), expected);
            checkFields(checks[index * 2 + 1].result.stdout, ['STANDARD.MAXMEM_KB=640', 'STANDARD.MINMEM_KB=128',
                'W386.MAXMEM_KB=640', 'W386.MINMEM_KB=128']);
        }
        await rejectUpdates(samples.at(-1).memory, 'pif-memory-invalid-', [['--min-memory', '65536'], ['--max-memory', '-1'], ['--min-memory','bad'], ['--max-memory']]);
        const vector = path.join(root, 'crc.bin'), empty = path.join(root, 'empty.bin');
        fs.writeFileSync(vector, '123456789');
        fs.writeFileSync(empty, Buffer.alloc(0));
        const hashes = [
            { name: 'hash', args: [sample] },
            { name: 'crc32', args: ['--crc32', vector] },
            { name: 'crc32-empty', args: ['--crc32', empty] },
            { name: 'hash-missing', args: [path.join(root, 'absent.bin')], reject: true }
        ];
        await matrix(hash, hashes);
        const [digest, crc, zero] = hashes.map(v => v.result.stdout.trim());
        assert.match(digest, /^[0-9A-F]{64}$/);
        assert.equal(digest, hashFile(sample));
        assert.equal(crc, 'CBF43926');
        assert.equal(zero, '00000000');
        if (ReleaseRoot || Suite === 'all') {
            const { schema, utilities } = JSON.parse(fs.readFileSync(path.join(release, 'manifest.json'), 'utf8'));
            assert.equal(schema, 1);
            for (const id of ['pif', 'hash']) assert.equal(utilities.filter(item => item.id === id).length, 1);
            for (const utility of utilities) {
                assert.equal(utility.architecture, 'amd64');
                assert.equal(hashFile(path.join(release, utility.file)), utility.sha256.toUpperCase());
            }
        }
    }
    if (Suite === 'pif-root' || Suite === 'all') {
        const file = path.join(root, 'root.pif');
        await matrix(pif, [
            { name: 'pif-create-root', args: ['create', file, ...pifFields('Root', 'WIN.COM', 'C:\\OLD', '/S', 'C:\\OLD')] },
            { name: 'pif-update-root', args: ['update', file, '--program', 'C:\\NEW\\WIN.COM', '--directory', 'C:\\NEW',
                '--config', 'C:\\NEW\\CONFIG.NT', '--autoexec', 'C:\\NEW\\AUTOEXEC.NT'] },
            { name: 'pif-show-root', args: ['show', file], expected: ['PROGRAM=C:\\NEW\\WIN.COM', 'DIRECTORY=C:\\NEW', 'CONFIG=C:\\NEW\\CONFIG.NT',
                'AUTOEXEC=C:\\NEW\\AUTOEXEC.NT'] }
        ]);
        const before = hashFile(file);
        await run('pif-show-bad-option', pif, ['show', file, '--unknown'], true);
        assert.equal(hashFile(file), before);
        await rejectUpdates(file, 'pif-update-bad-option-', [['--progam', 'bad'], ['--program'], ['--program', 'one', '--program', 'two']]);
    }
    if (Suite === 'szdd' || Suite === 'all') {
        const szdd = fs.realpathSync(Szdd ?? path.join(release, 'SZDD.EXE'));
        const expand = path.join(process.env.SystemRoot, 'System32/expand.exe');
        const samples = [0, 1, 7, 8, 9, 1025].map(length => {
            const file = path.join(root, length + '.bin');
            const packed = path.join(root, length + '.bi_');
            fs.writeFileSync(file, Buffer.from(Array.from({length}, (_, index) => (index * 37) % 256)));
            return { length, args: [file, packed], direct: length === 9 };
        });
        await matrix(szdd, samples.map(sample => ({ ...sample, name: 'szdd-' + sample.length })));
        for (const sample of samples) {
            const {length, args: [file, packed]} = sample;
            const expanded = path.join(root, length + '.expanded');
            if (files.memory) {
                const bytes = fs.readFileSync(packed);
                assert.equal(bytes.subarray(0,10).toString('hex'),'535a444488f02733416e');
                assert.equal(bytes.readUInt32LE(10), length);
                const source = fs.readFileSync(file);
                let at = 14;
                for (let i=0; i<length; i+=8) {
                    const n = Math.min(8,length-i);
                    assert.equal(bytes[at++], (1 << n)-1);
                    assert.deepEqual(bytes.subarray(at,at+n), source.subarray(i,i+n));
                    at += n;
                }
                assert.equal(at,bytes.length);
            } else {
                await run('expand-' + length, expand, [packed, expanded]);
                assert.equal(hashFile(expanded), hashFile(file));
            }
            sample.before = hashFile(packed);
        }
        await matrix(szdd, samples.map(sample => ({ ...sample, name: 'szdd-existing-' + sample.length, reject: true })));
        for (const {args: [, packed], before} of samples) assert.equal(hashFile(packed), before);
        const missing = path.join(root, 'missing.bi_');
        await run('szdd-missing', szdd, [path.join(root, 'absent.bin'), missing], true);
        assert(!fs.existsSync(missing));
    }
    console.log('PASS patch utility ' + Suite);
    return { suite: Suite, cases: results, drivers };
}
