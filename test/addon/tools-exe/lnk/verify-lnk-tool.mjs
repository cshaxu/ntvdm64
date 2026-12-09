import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, writeJson } from '../../../support/fixture-process.mjs';

const { Lnk, Output, Originals } = fixtureOptions(['Lnk', 'Output'], ['Originals']);
const out = freshEvidence('Output', ['--output', Output]);
const tool = fs.realpathSync(Lnk);
const at = name => path.join(out, name);
const checks = [];
function run(args, success = true) {
    const result = spawnSync(tool, args, { encoding: 'utf8', timeout: 15000, windowsHide: true });
    if (result.error) throw result.error;
    assert(result.status !== null && (result.status === 0) === success,
        args.join(' ') + ' returned ' + result.status + '\n' + result.stderr);
    return result.stdout;
}
function show(file) {
    return Object.fromEntries(run(['show', file, '--codepage', '936']).replace(/\r?\n$/, '').split(/\r?\n/).map(line => {
        const split = line.indexOf('=');
        assert(split >= 0, 'Invalid LNK output: ' + line);
        return [line.slice(0, split), line.slice(split + 1)];
    }));
}
const assertBytes = (file, before) => assert(fs.readFileSync(file).equals(before), 'Unexpected write: ' + file);
const link = at('sample.lnk');
const app = 'C:\\WINDOWS\\NOTEPAD.EXE';
run(['create', link, '--target', app, '--directory', 'C:\\WINDOWS', '--description', '记事本',
    '--arguments', 'hello world.txt', '--icon', app, '--icon-index', '-2', '--show', '3', '--hotkey', '0x241', '--codepage', '936']);
const before = fs.readFileSync(link);
assert.equal(show(link).DESCRIPTION, '记事本');
run(['create', link, '--target', 'O:\\OTHER.EXE'], false);
assertBytes(link, before);
checks.push('CP936 create, metadata and no-overwrite');

const target = 'O:\\LONGROOT\\TOOLS\\WORDPAD.EXE';
run(['update', link, '--target', target, '--directory', 'O:\\LONGROOT\\TOOLS', '--codepage', '936']);
const info = show(link);
for (const [key, value] of Object.entries({ TARGET: target, PIDL: '1', RELATIVE: '', ARGUMENTS: 'hello world.txt',
    DESCRIPTION: '记事本', ICON_INDEX: '-2', SHOW: '3', HOTKEY: '577' })) assert.equal(info[key], value, key);
checks.push('Variable-length relocation preserves metadata');

const good = fs.readFileSync(link);
const base = Buffer.from('C:\\WINDOWS\0'), suffix = Buffer.from('NOTEPAD.EXE\0');
const linkInfo = Buffer.alloc(45);
[45 + base.length + suffix.length, 28, 1, 28, 45, 0, 45 + base.length, 17, 3, 0, 16]
    .forEach((value, index) => linkInfo.writeUInt32LE(value, index * 4));
const idEnd = 78 + good.readUInt16LE(76);
const split = at('split-path.lnk');
fs.writeFileSync(split, Buffer.concat([good.subarray(0, idEnd), linkInfo, base, suffix,
    good.subarray(idEnd + good.readUInt32LE(idEnd))]));
assert.equal(show(split).TARGET, app);
checks.push('Local-base and path-suffix combination');

for (const [index, bad] of [good.subarray(0, 30), Buffer.from('junk'),
    Buffer.concat([good.subarray(0, 76), Buffer.from([255, 255]), good.subarray(78)])].entries()) {
    const file = at('bad-' + index + '.lnk');
    fs.writeFileSync(file, bad);
    run(['show', file, '--codepage', '936'], false);
    run(['update', file, '--target', target, '--codepage', '936'], false);
    assertBytes(file, bad);
}
checks.push('Malformed header and offset rejection without writes');

const opaque = at('opaque.lnk');
const block = Buffer.alloc(12);
block.writeUInt32LE(8, 0);
block.writeUInt32LE(0xa000beef, 4);
const payload = Buffer.concat([good.subarray(0, -4), block]);
fs.writeFileSync(opaque, payload);
assert.equal(show(opaque).WRITABLE, '0');
run(['update', opaque, '--target', target, '--codepage', '936'], false);
assertBytes(opaque, payload);
checks.push('Unknown extra block is read-only');

const lossy = at('unrepresentable.lnk');
run(['create', lossy, '--target', app, '--description', '😀', '--codepage', '936'], false);
assert(!fs.existsSync(lossy));
checks.push('Lossy encoding rejected');

const originals = [];
if (Originals) {
    const inputs = fs.readdirSync(Originals, { recursive: true, withFileTypes: true })
        .filter(entry => entry.isFile() && /\.lnk$/i.test(entry.name))
        .map(entry => path.join(entry.parentPath, entry.name)).sort();
    assert(inputs.length >= 20, 'Expected at least 20 original Win95 shortcuts');
    for (const source of inputs) {
        const copy = at('original-' + originals.length + '.lnk');
        fs.copyFileSync(source, copy, fs.constants.COPYFILE_EXCL);
        const sha256 = hashFile(source).toLowerCase();
        const metadata = show(copy);
        if (metadata.TARGET) {
            run(['update', copy, '--target', metadata.TARGET.replace('C:\\', 'O:\\'), '--codepage', '936']);
            assert.equal(show(copy).PIDL, '1');
        }
        assert.equal(hashFile(source).toLowerCase(), sha256, 'Original link changed: ' + source);
        originals.push({ source, sha256 });
    }
    checks.push('Original Win95 links parsed and canonicalized');
}
const summary = { passed: true, checks, originalLinks: originals.length };
writeJson(at('result.json'), { ...summary, originals });
console.log(JSON.stringify(summary));
