import { checksum, groupFixture } from './records.mjs';
import { execFileSync } from 'node:child_process';
import assert from 'node:assert/strict';
import { toolFiles } from './files.mjs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';
import { cliCases, cliOptions } from './cli.mjs';
import { shellLinkFields, shellLinkPrefix } from '../../support/addon-format-evidence.mjs';

export async function formats(argv, remaining, files = toolFiles(false)) {
    const { fs, freshEvidence, spawnSync } = files;
    const capturedTool = cliOptions();
    const [mode, ...args] = argv;
    const cases = new Map([['grp', groups], ['lnk', links], ['pif', pifs]]);
    assert(cases.has(mode), 'Expected grp, lnk or pif');
    const check = cases.get(mode);
    const options = fixtureOptions(['Tool', 'Out'], [], args);
    const exe = fs.realpathSync(options.Tool);
    const out = freshEvidence('Out', ['--out', options.Out]);
    const at = name => path.join(out, name);
    const read = file => fs.readFileSync(file);

    function run(argv, expected = true) {
        const result = spawnSync(exe, argv.map(String), { ...capturedTool, timeout: remaining(20000) });
        if (result.error) throw result.error;
        assert(Number.isInteger(result.status) && result.status >= 0 && result.status <= 255,
            'Tool did not exit normally: ' + argv.join(' '));
        const diagnostic = [result.status, ...argv, result.stderr].join(' ');
        assert.equal(result.status === 0, expected, diagnostic);
        return result.stdout;
    }

    function tag(...words) {
        const bytes = Buffer.alloc(words.length * 2);
        words.forEach((word, index) => bytes.writeUInt16LE(word, index * 2));
        return bytes;
    }

    let driverSha256;
    const command = (...args) => ({ args: args.map(String) });
    const rejected = (...args) => ({ ...command(...args), reject: true });
    async function batch(vectors) {
        driverSha256 = await cliCases(exe, vectors, remaining, 20000, files);
        return vectors.map(({ args, result, reject }) => {
            const { exit, stderr, stdout } = result;
            assert(exit >= 0 && exit <= 255 && (exit === 0) === !reject,
                [exit, ...args, stderr].join(' '));
            return stdout;
        });
    }

    async function groups() {
        const source = groupFixture();
        const file = at('test.grp');
        fs.writeFileSync(file, source);
        const [slotsBefore, name, , updated, originalProgram] = await batch([
            command('count', file), command('get', file, 1, 'name'),
            command('set', file, 1, 'name', 'Updated Name'), command('get', file, 1, 'name'),
            command('get', file, 1, 'program')
        ]);
        const count = Number(slotsBefore);
        assert(count > 0);
        assert(name.trim());
        assert.equal(updated.trim(), 'Updated Name');
        const program = originalProgram.trim();
        const before = read(file);
        run(['set', file, 1, 'program', program]);
        assert.deepEqual(read(file), before);
        const [, changedProgram] = await batch([
            command('set', file, 1, 'program', 'C:\\NEW\\EXAMPLE.EXE'), command('get', file, 1, 'program')
        ]);
        assert.equal(changedProgram.trim(), 'C:\\NEW\\EXAMPLE.EXE');
        const after = read(file);
        assert.equal(checksum(after), 0);
        assert(after.readUInt16LE(6) > before.readUInt16LE(6));
        assert.equal(after.readUInt16LE(6), after.length, 'Tagless group acquired extra data');
        for (const [index, key] of [[count + 1, 'program'], [1, 'bogus']]) {
            run(['set', file, index, key, 'x'], false);
            assert.deepEqual(read(file), after);
        }
        const occupied = file + '.grp-tmp';
        fs.writeFileSync(occupied, 'owner');
        run(['set', file, 1, 'program', 'x'], false);
        assert.deepEqual(read(file), after);
        assert.equal(read(occupied).toString(), 'owner');

        assert.equal(source.readUInt16LE(6), source.length, 'Expected a tagless fixture');
        const directory = Buffer.from('C:\\OLD\\WORK\0');
        const unknown = Buffer.concat([tag(0x8123, 0, 9), Buffer.from('XYZ')]);
        const signature = Buffer.concat([tag(0x8000, 0xffff, 10), Buffer.from('PMCC')]);
        const tagged = Buffer.concat([source, signature, tag(0x8101, 0, 6 + directory.length), directory, unknown, tag(0xffff, 0xffff, 0)]);
        tagged.writeUInt16LE(0, 4);
        tagged.writeUInt16LE((-checksum(tagged)) & 65535, 4);
        const tags = at('tags.grp');
        fs.writeFileSync(tags, tagged);
        const [oldDir, , newDir, , newProgram] = await batch([
            command('get', tags, 1, 'directory'), command('set', tags, 1, 'directory', 'D:\\NEW'), command('get', tags, 1, 'directory'),
            command('set', tags, 1, 'program', 'D:\\LONGER\\WINFILE.EXE'), command('get', tags, 1, 'program')
        ]);
        assert.equal(oldDir.trim(), 'C:\\OLD\\WORK');
        assert.equal(newDir.trim(), 'D:\\NEW');
        assert.equal(newProgram.trim(), 'D:\\LONGER\\WINFILE.EXE');
        const changed = read(tags);
        const start = changed.readUInt16LE(6);
        assert(start > source.length);
        assert.deepEqual(changed.subarray(start, start + signature.length), signature);
        assert(changed.includes(unknown));
        assert.equal(checksum(changed), 0);

        const malformed = Buffer.from(source);
        malformed.writeUInt16LE(0xffff, malformed.readUInt16LE(0x22) + 20);
        const invalid = at('bad-command.grp');
        fs.writeFileSync(invalid, malformed);
        const badMagic = at('bad-magic.grp');
        fs.writeFileSync(badMagic, Buffer.from(changed).fill(0, 0, 1));
        await batch([rejected('show', badMagic), rejected('get', invalid, 1, 'program'), rejected('set', invalid, 1, 'program', 'x')]);
        assert.deepEqual(read(invalid), malformed);

        const empty = Buffer.from(source);
        empty.fill(0, 0x22, 0x22 + 2 * count);
        const emptyFile = at('empty.grp');
        fs.writeFileSync(emptyFile, empty);
        const [slots, show, ...fields] = await batch([
            command('count', emptyFile), command('show', emptyFile),
            ...['name', 'program', 'icon', 'directory'].flatMap(key => [
                command('get', emptyFile, 1, key), rejected('set', emptyFile, 1, key, 'x')
            ])
        ]);
        assert.equal(Number(slots), count);
        assert.equal(show.length, 0);
        for (let i = 0; i < fields.length; i += 2) assert.equal(fields[i].trim(), '');
        assert.deepEqual(read(emptyFile), empty);
        if (count > 1) {
            const sparse = Buffer.from(source);
            sparse.writeUInt16LE(0, 0x22);
            const sparseFile = at('sparse.grp');
            fs.writeFileSync(sparseFile, sparse);
            const [size, first, second, expected] = await batch([
                command('count', sparseFile), command('get', sparseFile, 1, 'program'),
                command('get', sparseFile, 2, 'program'), command('get', file, 2, 'program')
            ]);
            assert.equal(Number(size), count);
            assert.equal(first.trim(), '');
            assert.equal(second, expected);
            assert.deepEqual(read(sparseFile), sparse);
        }
        console.log('PASS GRP fields, tags, malformed pointers, empty/sparse slots, checksum and no-op identity');
    }

    async function linkRecords() {
        const show = file => shellLinkFields(run(['show', file, '--codepage', '936']));
        const assertBytes = (file, before) => assert(read(file).equals(before), 'Unexpected write: ' + file);
        const link = at('sample.lnk');
        const app = 'C:\\WINDOWS\\NOTEPAD.EXE';
        const [, created] = await batch([
            command('create', link, '--target', app, '--directory', 'C:\\WINDOWS', '--description', '记事本',
                '--arguments', 'hello world.txt', '--icon', app, '--icon-index', '-2', '--show', '3', '--hotkey', '0x241', '--codepage', '936'),
            command('show', link, '--codepage', '936')
        ]);
        const before = read(link);
        assert.equal(shellLinkFields(created).DESCRIPTION, '记事本');
        run(['create', link, '--target', 'O:\\OTHER.EXE'], false);
        assertBytes(link, before);
        console.log('PASS CP936 create, metadata and no-overwrite');

        const target = 'O:\\LONGROOT\\TOOLS\\WORDPAD.EXE';
        const [, moved] = await batch([
            command('update', link, '--target', target, '--directory', 'O:\\LONGROOT\\TOOLS', '--codepage', '936'),
            command('show', link, '--codepage', '936')
        ]);
        const info = shellLinkFields(moved);
        for (const [key, value] of Object.entries({ TARGET: target, PIDL: '1', RELATIVE: '', ARGUMENTS: 'hello world.txt',
            DESCRIPTION: '记事本', ICON_INDEX: '-2', SHOW: '3', HOTKEY: '577' })) assert.equal(info[key], value, key);
        console.log('PASS Variable-length relocation preserves metadata');

        const good = read(link);
        const base = Buffer.from('C:\\WINDOWS\0'), suffix = Buffer.from('NOTEPAD.EXE\0');
        const linkInfo = Buffer.alloc(45);
        [45 + base.length + suffix.length, 28, 1, 28, 45, 0, 45 + base.length, 17, 3, 0, 16]
            .forEach((value, index) => linkInfo.writeUInt32LE(value, index * 4));
        const idEnd = 78 + good.readUInt16LE(76);
        const split = at('split-path.lnk');
        fs.writeFileSync(split, Buffer.concat([good.subarray(0, idEnd), linkInfo, base, suffix,
            good.subarray(idEnd + good.readUInt32LE(idEnd))]));
        assert.equal(show(split).TARGET, app);
        console.log('PASS Local-base and path-suffix combination');

        const broken = [good.subarray(0, 30), Buffer.from('junk'),
            Buffer.concat([good.subarray(0, 76), Buffer.from([255, 255]), good.subarray(78)])];
        const files = broken.map((bad, index) => {
            const file = at('bad-' + index + '.lnk');
            fs.writeFileSync(file, bad);
            return file;
        });
        await batch(files.flatMap(file => [
            rejected('show', file, '--codepage', '936'),
            rejected('update', file, '--target', target, '--codepage', '936')
        ]));
        files.forEach((file, index) => assertBytes(file, broken[index]));
        console.log('PASS Malformed header and offset rejection without writes');

        const opaque = at('opaque.lnk');
        const block = Buffer.alloc(12);
        block.writeUInt32LE(8, 0);
        block.writeUInt32LE(0xa000beef, 4);
        const payload = Buffer.concat([good.subarray(0, -4), block]);
        fs.writeFileSync(opaque, payload);
        const lossy = at('unrepresentable.lnk');
        const [opaqueInfo] = await batch([
            command('show', opaque, '--codepage', '936'),
            rejected('update', opaque, '--target', target, '--codepage', '936'),
            rejected('create', lossy, '--target', app, '--description', '😀', '--codepage', '936')
        ]);
        assert.equal(shellLinkFields(opaqueInfo).WRITABLE, '0');
        assertBytes(opaque, payload);
        console.log('PASS Unknown extra block is read-only');
        assert(!fs.existsSync(lossy));
        console.log('PASS Lossy encoding rejected');
    }

    async function links() {
        await linkRecords();
        const link = at('test.lnk');
        run(['create', link, '--target', 'C:\\OLD\\APP.EXE', '--directory', 'C:\\OLD', '--description', 'before']);
        const before = read(link);
        run(['update', link, '--description', 'after']);
        const after = read(link);
        assert.deepEqual(shellLinkPrefix(after), shellLinkPrefix(before));
        assert(after.includes('after') && !after.includes('before'));
        run(['update', link, '--target', 'D:\\NEW\\APP.EXE']);
        const payload = read(link);
        assert(!shellLinkPrefix(payload).equals(shellLinkPrefix(after)));
        console.log('PASS unchanged target structure on unrelated edit; target edit rebuilds identity');
    }

    async function pifs() {
        const oem = files.memory ? '866' : systemOem();
        function systemOem() {
            const record = execFileSync(path.join(process.env.SystemRoot, 'System32/reg.exe'),
                ['query', 'HKLM\\SYSTEM\\CurrentControlSet\\Control\\Nls\\CodePage', '/v', 'OEMCP'], { encoding: 'ascii', ...capturedTool, timeout: remaining() });
            const match = /^\s+OEMCP\s+REG_SZ\s+(\d+)\s*$/m.exec(record);
            assert(match, 'Missing Windows OEM code page');
            return match[1];
        }
        const title = new Map([['932', '中'], ['936', '中'], ['949', '中'], ['950', '中'], ['866', 'Ж'], ['857', 'ü'],
            ['869', 'Ω'], ['874', 'ก'], ['720', 'م'], ['737', 'Ω'], ['775', 'ä'], ['862', 'א'], ['864', 'م']]).get(oem) ?? 'é';
        const defaults = name => ['--title', name, '--program', 'C:\\APP.EXE', '--directory', 'C:\\',
            '--arguments', '', '--config', '', '--autoexec', ''];
        const file = at('ENC.PIF'), explicit = at('OEM.PIF'), chinese = at('C936.PIF');
        const [,, initialTitle] = await batch([
            command('create', file, ...defaults(title)), command('create', explicit, ...defaults(title), '--codepage', oem),
            command('show', file)
        ]);
        assert.deepEqual(read(file), read(explicit), 'Default encoding must match the configured OEM code page');
        assert(initialTitle.split(/\r?\n/).includes('TITLE=' + title));
        if (oem !== '65001') {
            const before = read(file);
            run(['update', file, '--title', '🙂'], false);
            assert.deepEqual(read(file), before);
        }
        const cp936 = ['--codepage', 936];
        const [, args, , initial, , updated] = await batch([
            command('update', file, '--arguments', '--codepage'), command('show', file),
            command('create', chinese, ...defaults('中文'), ...cp936), command('show', chinese, ...cp936),
            command('update', chinese, '--title', '修改', ...cp936), command('show', chinese, ...cp936)
        ]);
        assert(args.split(/\r?\n/).includes('ARGUMENTS=--codepage'));
        assert(initial.split(/\r?\n/).includes('TITLE=中文'));
        assert(updated.split(/\r?\n/).includes('TITLE=修改'));
        const before = read(chinese);
        run(['update', chinese, '--title', '🙂', ...cp936], false);
        assert.deepEqual(read(chinese), before);
        console.log('PASS PIF OEM code page ' + oem + ' and CP936 roundtrip, literal option value and unrepresentable write rejection');
    }

    await check();
    return { driverSha256 };
}

if (import.meta.main) await formats(process.argv.slice(2), ms => ms);
