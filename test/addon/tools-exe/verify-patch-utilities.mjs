import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

export async function utilities(argv, remaining) {
    const { Suite, BuildRoot, Pif, Hash, ReleaseRoot, Szdd } = fixtureOptions(['Suite', 'BuildRoot'], ['Pif', 'Hash', 'ReleaseRoot', 'Szdd'], argv);
    assert(['pif-hash', 'pif-root', 'szdd', 'all'].includes(Suite), 'Unknown patch utility suite');
    const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
    const release = fs.realpathSync(ReleaseRoot ?? path.join(repo, 'assets/release'));
    const pif = fs.realpathSync(Pif ?? path.join(release, 'PIF.EXE'));
    const hash = fs.realpathSync(Hash ?? path.join(release, 'HASH.EXE'));
    const results = [];

    async function run(name, executable, args, reject = false) {
        const capture = {};
        const run = await runOwned(executable, args, { capture, timeout: remaining(30000) });
        assert.equal(run.exit === 0, !reject, 'Unexpected exit for ' + name + ': ' + capture.stderr);
        results.push({ name, exit: run.exit });
        return capture.stdout.trim();
    }
    async function view(name, file, expected) {
        const lines = (await run(name, pif, ['show', file])).split(/\r?\n/);
        for (const field of expected) assert(lines.includes(field), 'Missing ' + field);
    }
    function pifFields(title, program = 'COMMAND.COM', directory = 'C:\\DOS', args = '/P', profile = 'C:\\PATCH') {
        return ['--title', title, '--program', directory + '\\' + program, '--directory', directory, '--arguments', args,
            '--config', profile + '\\CONFIG.NT', '--autoexec', profile + '\\AUTOEXEC.NT'];
    }
    async function rejectUnchanged(name, image, args) {
        const before = hashFile(image);
        await run(name, pif, args, true);
        assert.equal(hashFile(image), before, 'Rejected operation changed ' + path.basename(image));
    }

    if (Suite === 'pif-hash' || Suite === 'all') {
        const sample = path.join(root, 'sample.pif');
        const closer = path.join(root, 'close.pif');
        const legacy = path.join(root, 'legacy.pif');
        await run('pif-create', pif, ['create', sample, ...pifFields('Sample')]);
        await view('pif-show', sample, ['TITLE=Sample', 'STANDARD.MAXMEM_KB=0', 'W386.MAX_XMS_KB=1024', 'NT31.FLAGS=0x00000000']);
        await run('pif-close-create', pif, ['create', closer, ...pifFields('Setup', 'SETUP.EXE', 'C:\\DOS', ''),
            '--close-on-exit', '--w386-max-xms', '65535', '--w386-flags', '0x1003', '--nt31-flags', '1']);
        await view('pif-close-show', closer, ['STANDARD.MS_FLAGS=0x10', 'STANDARD.CLOSE_ON_EXIT=YES',
            'W386.MAX_XMS_KB=65535', 'W386.FLAGS=0x00001003', 'NT31.FLAGS=0x00000001']);
        await run('pif-update', pif, ['update', sample, '--title', 'Edited', '--arguments', '/C VER',
            '--close-on-exit', '--w386-max-xms', '2048', '--w386-flags', '0x20', '--nt31-flags', '0x4']);
        await view('pif-updated-show', sample, ['TITLE=Edited', 'ARGUMENTS=/C VER', 'STANDARD.CLOSE_ON_EXIT=YES',
            'W386.MAX_XMS_KB=2048', 'W386.FLAGS=0x00000020', 'NT31.FLAGS=0x00000004']);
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
        bytes[10] ^= 1;
        fs.writeFileSync(tampered, bytes);
        await run('pif-invalid', pif, ['show', invalid], true);
        await run('pif-tampered', pif, ['show', tampered], true);
        const legacyBytes = fs.readFileSync(sample);
        legacyBytes[1] = 0;
        fs.writeFileSync(legacy, legacyBytes);
        await run('pif-legacy-show', pif, ['show', legacy]);
        await run('pif-legacy-update', pif, ['update', legacy, '--title', 'Legacy']);
        assert.equal(fs.readFileSync(legacy)[1], 0);
        const digest = await run('hash', hash, [sample]);
        assert.match(digest, /^[0-9A-F]{64}$/);
        assert.equal(digest, hashFile(sample));
        const vector = path.join(root, 'crc.bin');
        fs.writeFileSync(vector, '123456789');
        assert.equal(await run('crc32', hash, ['--crc32', vector]), 'CBF43926');
        fs.writeFileSync(vector, Buffer.alloc(0));
        assert.equal(await run('crc32-empty', hash, ['--crc32', vector]), '00000000');
        await run('hash-missing', hash, [path.join(root, 'absent.bin')], true);
        if (ReleaseRoot || Suite === 'all') {
            const { schema, utilities } = JSON.parse(fs.readFileSync(path.join(release, 'addon-manifest.json'), 'utf8'));
            assert.equal(schema, 1);
            for (const id of ['pif', 'hash']) assert.equal(utilities.filter(item => item.id === id).length, 1);
            for (const utility of utilities) {
                assert.equal(utility.architecture, 'amd64');
                assert.equal(hashFile(path.join(release, utility.file)), utility.sha256.toUpperCase());
            }
        }
        const memoryArgs = ['--min-memory', '128', '--max-memory', '640'];
        const titles = ['VM identity A', 'VM reuse', 'Prompt probe B', 'Guest DOS', 'Scheduling prompt'];
        let last;
        for (const [index, title] of titles.entries()) {
            const plain = path.join(root, 'plain-' + index + '.pif');
            const memory = path.join(root, 'memory-' + index + '.pif');
            const updated = path.join(root, 'updated-' + index + '.pif');
            const fields = ['--title', title, '--program', 'O:\\tmp\\FIXTURE\\PATCH\\A.COM', '--directory', 'O:\\tmp\\FIXTURE\\PATCH',
                '--arguments', '', '--config', '', '--autoexec', '', '--close-on-exit', '--w386-flags', '0x21002'];
            await run('pif-memory-plain-' + index, pif, ['create', plain, ...fields]);
            const expected = fs.readFileSync(plain);
            const zeroChecksum = expected[1] === 0;
            const standardEnd = expected.indexOf('MICROSOFT PIFEX');
            const header = expected.indexOf('WINDOWS 386 3.0');
            assert(standardEnd > 0 && header > 0);
            const body = expected.readUInt16LE(header + 18);
            for (const offset of [32, body]) expected.writeUInt16LE(640, offset);
            for (const offset of [34, body + 2]) expected.writeUInt16LE(128, offset);
            expected[1] = expected.subarray(2, standardEnd).reduce((sum, value) => (sum + value) & 255, 0);
            await run('pif-memory-create-' + index, pif, ['create', memory, ...fields, ...memoryArgs]);
            assert.deepEqual(fs.readFileSync(memory), expected);
            fs.copyFileSync(plain, updated);
            await run('pif-memory-update-' + index, pif, ['update', updated, ...memoryArgs]);
            if (zeroChecksum) expected[1] = 0;
            assert.deepEqual(fs.readFileSync(updated), expected);
            await view('pif-memory-show-' + index, memory, ['STANDARD.MAXMEM_KB=640', 'STANDARD.MINMEM_KB=128',
                'W386.MAXMEM_KB=640', 'W386.MINMEM_KB=128']);
            last = memory;
        }
        for (const [index, args] of [['--min-memory', '65536'], ['--max-memory', '-1'], ['--min-memory','bad'], ['--max-memory']].entries()) {
            await rejectUnchanged('pif-memory-invalid-' + index, last, ['update', last, ...args]);
        }
        await run('pif-legacy-memory', pif, ['update', legacy, ...memoryArgs]);
        assert.equal(fs.readFileSync(legacy)[1], 0);
    }
    if (Suite === 'pif-root' || Suite === 'all') {
        const file = path.join(root, 'root.pif');
        await run('pif-create-root', pif, ['create', file, ...pifFields('Root', 'WIN.COM', 'C:\\OLD', '/S', 'C:\\OLD')]);
        await run('pif-update-root', pif, ['update', file, '--program', 'C:\\NEW\\WIN.COM', '--directory', 'C:\\NEW',
            '--config', 'C:\\NEW\\CONFIG.NT', '--autoexec', 'C:\\NEW\\AUTOEXEC.NT']);
        await view('pif-show-root', file, ['PROGRAM=C:\\NEW\\WIN.COM', 'DIRECTORY=C:\\NEW', 'CONFIG=C:\\NEW\\CONFIG.NT',
            'AUTOEXEC=C:\\NEW\\AUTOEXEC.NT']);
        await rejectUnchanged('pif-show-bad-option', file, ['show', file, '--unknown']);
        for (const [index, args] of [['--progam', 'bad'], ['--program'], ['--program', 'one', '--program', 'two']].entries()) {
            await rejectUnchanged('pif-update-bad-option-' + index, file, ['update', file, ...args]);
        }
    }
    if (Suite === 'szdd' || Suite === 'all') {
        const szdd = fs.realpathSync(Szdd ?? path.join(release, 'SZDD.EXE'));
        const expand = path.join(process.env.SystemRoot, 'System32/expand.exe');
        for (const length of [0, 1, 7, 8, 9, 1025]) {
            const file = path.join(root, length + '.bin');
            const packed = path.join(root, length + '.bi_');
            const expanded = path.join(root, length + '.expanded');
            fs.writeFileSync(file, Buffer.from(Array.from({length}, (_, index) => (index * 37) % 256)));
            await run('szdd-' + length, szdd, [file, packed]);
            await run('expand-' + length, expand, [packed, expanded]);
            assert.equal(hashFile(expanded), hashFile(file));
            const before = hashFile(packed);
            await run('szdd-existing-' + length, szdd, [file, packed], true);
            assert.equal(hashFile(packed), before);
        }
        const missing = path.join(root, 'missing.bi_');
        await run('szdd-missing', szdd, [path.join(root, 'absent.bin'), missing], true);
        assert(!fs.existsSync(missing));
    }
    writeJson(path.join(root, 'result.json'), { suite: Suite, cases: results });
    console.log('PASS patch utility ' + Suite);
}
