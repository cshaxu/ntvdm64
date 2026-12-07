import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, repo } from '../../observation/fixture-process.mjs';

const options = fixtureOptions(['Tool', 'Out']);
const tool = fs.realpathSync(options.Tool);
const out = freshEvidence('Out', ['--out', options.Out]);
const at = name => path.join(out, name);
const read = file => fs.readFileSync(file);
const cp936 = ['--codepage', '936'];
const policy = path.join(repo, 'tools/common/DRVCFG.CMD');
let count = 0;

function run(image, args, status, extra) {
    const result = spawnSync(image, args.map(String), { timeout: 30000, windowsHide: true, ...extra });
    if (result.error) throw result.error;
    assert.equal(result.status, status, [image, ...args, result.stderr].join(' '));
    return result.stdout;
}

function ini(args, status = 0) {
    ++count;
    return run(tool, args, status);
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
    for (const value of ['', 'wfwnet.drv']) {
        const target = at(name + (value ? '-network' : '-empty'));
        ini([source, target, 'set', 'BOOT', 'network.drv', value, '--codepage', 1252]);
        check(target, original.replace('old.drv', value));
        assert.equal(ini(['get', target, 'boot', 'network.drv', '--codepage', 1252]).toString(), value);
    }
    const listing = ini(['list', source, '--codepage', 1252]).toString();
    assert(listing.includes('1\tactive\t386Enh\tdevice\tone.386\n'));
    assert(listing.includes('2\tcommented\t386Enh\tdevice\ttwo.386\n'));

    const second = at(name + '-second');
    ini([source, second, 'set', '386Enh', 'device', 'new.386', '--occurrence', 2]);
    check(second, original.replace('two.386', 'new.386'));
    const uncomment = at(name + '-uncomment');
    ini([second, uncomment, 'uncomment', '386Enh', 'device', '--occurrence', 2]);
    check(uncomment, original.replace('; device=two.386', ' device=new.386'));
    const deleted = at(name + '-delete');
    ini([source, deleted, 'delete', '386Enh', 'device', '--occurrence', 1]);
    check(deleted, original.replace('device=one.386' + newline, ''));
    const appended = at(name + '-append');
    const appendedResult = original.replace('[386Enh]' + newline, '[386Enh]' + newline + 'device=*vmd' + newline);
    ini([source, appended, 'append', '386Enh', 'device', '*vmd']);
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
    assert.equal(ini(['get', source, 'boot', 'mouse.drv']).toString(), 'live.drv');
    assert.equal(ini(['get', source, 'boot', 'mouse.drv', '--occurrence', 1]).toString(), 'backup.drv');
    const replaced = at(name + '-set'), deleted = at(name + '-delete');
    ini([source, replaced, 'set', 'boot', 'mouse.drv', 'new.drv']);
    check(replaced, original.replace('live.drv', 'new.drv'));
    ini([source, deleted, 'delete', 'boot', 'mouse.drv']);
    check(deleted, comment);
    const onlyComment = fixture('comment-only-' + name, comment);
    ini(['get', onlyComment, 'boot', 'mouse.drv'], 2);
    for (const operation of ['set', 'delete']) {
        const candidate = at('comment-only-' + name + '-' + operation);
        const args = [onlyComment, candidate, operation, 'boot', 'mouse.drv'];
        if (operation === 'set') args.push('new.drv');
        ini(args, 2);
        assert(!fs.existsSync(candidate));
    }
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
for (const [name, bytes] of rejected) {
    const source = fixture(name, bytes);
    const target = at(name + '.candidate');
    ini([source, target, 'set', 's', 'x', 'new'], 2);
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

function drivers(source, name, action, selection, status = 0) {
    const output = at(name + '.ini');
    const args = [source, output, tool, action, 'O:\\fixture', selection];
    run(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(policy, args)], status,
        { windowsVerbatimArguments: true });
    return output;
}

const original = '; unrelated !%&\xe9\r\n[386Enh]\r\ndevice=other.386\r\n[tail]\nx=y';
const input = fixture('drivers', original);
const installed = drivers(input, 'drivers-installed', 'install', 'off=A.386;on=B.386');
const expected = original.replace('[386Enh]\r\n',
    '[386Enh]\r\n;device=O:\\fixture\\PATCH\\A.386\r\ndevice=O:\\fixture\\PATCH\\B.386\r\n');
check(installed, expected);
const selected = drivers(installed, 'drivers-selected', 'select', 'on=A.386;off=B.386');
check(selected, expected.replace(';device=O:\\fixture\\PATCH\\A.386', 'device=O:\\fixture\\PATCH\\A.386')
    .replace('device=O:\\fixture\\PATCH\\B.386', ';device=O:\\fixture\\PATCH\\B.386'));
check(drivers(selected, 'drivers-removed', 'remove', 'on=A.386;on=B.386'), original);
assert(!fs.existsSync(drivers(input, 'drivers-missing', 'select', 'on=A.386', 1)));

const badUtf8 = fixture('invalid-utf8', '[s]\nx=\xff\n');
ini(['get', badUtf8, 's', 'x', '--codepage', 65001], 2);
ini(['list', badUtf8, '--codepage', 65001], 2);
const duplicate = fixture('duplicate-drivers', '[386Enh]\r\ndevice=C:\\one\\A.386\r\ndevice=keep.386\r\n;device=C:\\two\\A.386\r\n');
check(drivers(duplicate, 'deduped', 'install', 'on=A.386'),
    '[386Enh]\r\ndevice=O:\\fixture\\PATCH\\A.386\r\ndevice=keep.386\r\n');
assert(!fs.existsSync(drivers(duplicate, 'duplicate-rejected', 'select', 'on=A.386', 1)));
assert(!fs.readdirSync(out).some(name => name.endsWith('.work')));
console.log('PASS ' + count + ' native INI checks plus driver installation, selection, removal and staging cleanup');
