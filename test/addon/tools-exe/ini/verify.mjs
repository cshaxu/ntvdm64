import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile } from '../../../support/fixture-process.mjs';
import { cliCases, cliOptions } from '../cli.mjs';

export async function iniChecks(argv, remaining) {
    const capturedTool = cliOptions();
    const options = fixtureOptions(['Tool', 'Out'], [], argv);
    const tool = fs.realpathSync(options.Tool);
    const out = freshEvidence('Out', ['--out', options.Out]);
    const at = name => path.join(out, name);
    const read = file => fs.readFileSync(file);
    const cp936 = ['--codepage', '936'];
    let count = 0;

    function ini(args, status = 0) {
        const result = spawnSync(tool, args.map(String), { timeout: remaining(30000), ...capturedTool });
        if (result.error) throw result.error;
        assert.equal(result.status, status, [tool, ...args, result.stderr].join(' '));
        ++count;
        return result.stdout;
    }

    let driverSha256;
    async function batch(commands) {
        const vectors = commands.map(({args, status = 0}) => ({args: args.map(String), status}));
        driverSha256 = await cliCases(tool, vectors, remaining, 30000);
        for (const {args, result, status} of vectors)
            assert.equal(result.exit, status, [tool, ...args, result.stderr].join(' '));
        count += vectors.length;
        return vectors.map(({result}) => result.stdout);
    }

    function check(file, expected, encoding = 'latin1') {
        assert.deepEqual(read(file), Buffer.from(expected, encoding), file);
    }

    function fixture(name, content, encoding = 'latin1') {
        const file = at(name + '.ini');
        fs.writeFileSync(file, content, encoding);
        return file;
    }

    for (const newline of ['\r\n', '\n', '\r']) {
        const original = ['; untouched \xe9 !%&<>', '[boot]', '  network.drv \t= old.drv  ; keep',
            'other=unchanged', '[386Enh]', 'device=one.386', '; device=two.386', '[tail]', 'z=last'].join(newline);
        const name = 'newline-' + Buffer.from(newline).toString('hex');
        const source = fixture(name, original);
        const edits = ['', 'wfwnet.drv'].map(value =>
            ({value, target: at(name + (value ? '-network' : '-empty'))}));
        const second = at(name + '-second'), uncomment = at(name + '-uncomment');
        const deleted = at(name + '-delete'), appended = at(name + '-append');
        const appendedResult = original.replace('[386Enh]' + newline, '[386Enh]' + newline + 'device=*vmd' + newline);
        const replies = await batch([
            ...edits.flatMap(({value, target}) => [
                {args: [source, target, 'set', 'BOOT', 'network.drv', value, '--codepage', 1252]},
                {args: ['get', target, 'boot', 'network.drv', '--codepage', 1252]}
            ]),
            {args: ['list', source, '--codepage', 1252]},
            {args: [source, second, 'set', '386Enh', 'device', 'new.386', '--occurrence', 2]},
            {args: [second, uncomment, 'uncomment', '386Enh', 'device', '--occurrence', 2]},
            {args: [source, deleted, 'delete', '386Enh', 'device', '--occurrence', 1]},
            {args: [source, appended, 'append', '386Enh', 'device', '*vmd']}
        ]);
        for (const [index, {value, target}] of edits.entries()) {
            check(target, original.replace('old.drv', value));
            assert.equal(replies[index * 2 + 1], value);
        }
        const listing = replies[edits.length * 2];
        assert(listing.includes('1\tactive\t386Enh\tdevice\tone.386\n'));
        assert(listing.includes('2\tcommented\t386Enh\tdevice\ttwo.386\n'));
        check(second, original.replace('two.386', 'new.386'));
        check(uncomment, original.replace('; device=two.386', ' device=new.386'));
        check(deleted, original.replace('device=one.386' + newline, ''));
        check(appended, appendedResult);
        check(source, original);
        ini([source, appended, 'set', 'boot', 'network.drv', 'new'], 1);
        check(appended, appendedResult);
    }

    for (const marker of [';', '#']) {
        const name = Buffer.from(marker).toString('hex');
        const comment = '[boot]\r\n' + marker + 'mouse.drv=backup.drv\r\n';
        const original = comment + 'mouse.drv=live.drv\r\n';
        const source = fixture('active-' + name, original);
        const replaced = at(name + '-set'), deleted = at(name + '-delete');
        const set = at('comment-only-' + name + '-set'), remove = at('comment-only-' + name + '-delete');
        const [active, backup] = await batch([
            {args: ['get', source, 'boot', 'mouse.drv']},
            {args: ['get', source, 'boot', 'mouse.drv', '--occurrence', 1]},
            {args: [source, replaced, 'set', 'boot', 'mouse.drv', 'new.drv']},
            {args: [source, deleted, 'delete', 'boot', 'mouse.drv']}
        ]);
        assert.equal(active, 'live.drv');
        assert.equal(backup, 'backup.drv');
        check(replaced, original.replace('live.drv', 'new.drv'));
        check(deleted, comment);
        await batch([
            {args: ['get', deleted, 'boot', 'mouse.drv'], status: 2},
            {args: [deleted, set, 'set', 'boot', 'mouse.drv', 'new.drv'], status: 2},
            {args: [deleted, remove, 'delete', 'boot', 'mouse.drv'], status: 2}
        ]);
        assert(!fs.existsSync(set));
        assert(!fs.existsSync(remove));
        check(deleted, comment);
        check(source, original);
    }

    const rejected = [
        ['nul', '[s]\nx=\0'],
        ['duplicate', '[s]\nx=a\n[S]\nx=b'],
        ['repeated-key', '[s]\nx=a\nx=b'],
        ['missing-key', '[s]\ny=1'],
        ['missing-section', '[t]\nx=1'],
        ['utf16', Buffer.from('\ufeff[s]\nx=1', 'utf16le')]
    ];
    await batch(rejected.map(([name, bytes]) => ({
        args: [fixture(name, bytes), at(name + '.candidate'), 'set', 's', 'x', 'new'], status: 2
    })));
    for (const [name, bytes] of rejected) {
        const source = at(name + '.ini');
        const target = at(name + '.candidate');
        assert(!fs.existsSync(target));
        check(source, bytes);
    }

    const flags = fixture('flags', '[s]\nx=old\n');
    const flagsResult = at('flags-result.ini');
    ini([flags, flagsResult, 'set', 's', 'x', '--codepage']);
    assert.equal(ini(['get', flagsResult, 's', 'x']).toString(), '--codepage');

    const gbk = hex => Buffer.from(hex, 'hex').toString('latin1');
    const oldValue = gbk('d4add6b5'), newValue = gbk('d0c2d6b5');
    const chineseText = '[' + gbk('b4b0bfda') + ']\r\n' + gbk('c3fbb3c6') + '=' + oldValue + '\r\n' + gbk('c2b7beb6') +
        '=C:\\' + gbk('bec9c4bfc2bc') + '\\' + gbk('cec4bcfe') + '.exe ; ' + gbk('d7a2cacd') + '\r\n';
    const chineseSource = fixture('中文', chineseText);
    const edited = at('中文-output.ini');
    ini([chineseSource, edited, 'set', '窗口', '名称', '新值', ...cp936]);
    check(edited, chineseText.replace(oldValue, newValue));
    assert.equal(ini(['get', edited, '窗口', '路径', ...cp936]).toString(), 'C:\\旧目录\\文件.exe');
    ini([chineseSource, at('unrepresentable.ini'), 'set', '窗口', '名称', '🙂', ...cp936], 2);
    assert(!fs.existsSync(at('unrepresentable.ini')));

    const utf8 = fixture('utf8', '\ufeff[s]\nx=原值\n', 'utf8');
    ini([utf8, at('utf8-result.ini'), 'set', 's', 'x', '新值']);
    check(at('utf8-result.ini'), '\ufeff[s]\nx=新值\n', 'utf8');
    const preamble = fixture('preamble', '\ufeffx=one\n[s]\ny=2', 'utf8');
    ini([preamble, at('preamble-result.ini'), 'append', '', 'z', 'two']);
    check(at('preamble-result.ini'), '\ufeffz=two\r\nx=one\n[s]\ny=2', 'utf8');

    const left = Buffer.from([0x81, 0x41]), right = Buffer.from([0x81, 0x61]);
    const decode = new TextDecoder('shift_jis');
    const a = left.toString('latin1'), b = right.toString('latin1');
    const cp932 = fixture('cp932', '[' + a + ']\nx=one\n[' + b + ']\nx=two\n[s]\n' + a + '=first\n' + b + '=second\n');
    assert.equal(ini(['get', cp932, decode.decode(left), 'x', '--codepage', 932]).toString(), 'one');
    assert.equal(ini(['get', cp932, decode.decode(right), 'x', '--codepage', 932]).toString(), 'two');
    const listed = ini(['list', cp932, '--codepage', 932]).toString();
    assert(listed.includes('1\tactive\ts\t' + decode.decode(left) + '\tfirst\n'));
    assert(listed.includes('1\tactive\ts\t' + decode.decode(right) + '\tsecond\n'));

    for (const verb of ['replace-root', 'replace-text', 'drop-file', 'install-files', 'select-files', 'remove-files'])
        ini([chineseSource, edited, verb, 's', 'x', 'v'], 2);
    check(edited, chineseText.replace(oldValue, newValue));

    const badUtf8 = fixture('invalid-utf8', '[s]\nx=\xff\n');
    ini(['get', badUtf8, 's', 'x', '--codepage', 65001], 2);
    ini(['list', badUtf8, '--codepage', 65001], 2);
    const comma = ['--comma-section', 'Items'];
    const sourceText = '[other]\r\nx,9\r\n[Items]\n; x,7\n x ,  8  ; keep\n[tail]\ny=2';
    const table = fixture('comma', sourceText);
    assert.equal(ini(['list', table, ...comma]).toString(),
        '1\tcommented\tItems\tx\t7\n2\tactive\tItems\tx\t8\n');
    ini([table, at('comma-result.ini'), 'set', 'items', 'x', '1000', ...comma]);
    check(at('comma-result.ini'), sourceText.replace('  8', '  1000'));
    assert.equal(ini(['list', table, '--comma-section', 'unused']).length, 0);
    ini(['list', fixture('bad-comma', '[Items]\nx=2'), ...comma], 2);
    console.log('PASS ' + count + ' native INI checks');
    return {driverSha256, moduleSha256: hashFile(path.resolve(path.dirname(tool), '..', 'ini-vector.dll'))};
}
