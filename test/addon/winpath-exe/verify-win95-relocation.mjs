import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../observation/fixture-process.mjs';

const { InstallSource, OutputRoot, AddonRoot, RegisteredRoot } = fixtureOptions(
    ['InstallSource', 'OutputRoot'], ['AddonRoot', 'RegisteredRoot']);
const source = fs.realpathSync(InstallSource);
const oldRoot = RegisteredRoot ?? source;
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const tool = fs.realpathSync(path.join(AddonRoot ?? path.join(repo, 'assets/release'), 'WINPATH.EXE'));
assert.match(oldRoot, /^[a-z]:\\[\x20-\x7e]+$/i);
const target = 'Z:\\' + 'q'.repeat(oldRoot.length - 3);
assert.notEqual(target.toLowerCase(), oldRoot.toLowerCase());
const cases = [];
async function call(name, args, success) {
    const log = path.join(out, name + '.log');
    const result = await runOwned(tool, args, { stdout: log, timeout: 30000 });
    assert.equal(result.exit === 0, success, 'Unexpected tool result: ' + log);
    cases.push({ name, exit: result.exit });
    return fs.readFileSync(log, 'utf8');
}
if (RegisteredRoot) {
    const discovery = await call('discover', ['discover', '95', source], true);
    assert.deepEqual(Array.from(discovery.matchAll(/^OLD_ROOT=([^\r\n]+)/gm), row => row[1].toLowerCase()),
        [oldRoot.toLowerCase()]);
}

const hives = [];
for (const name of ['SYSTEM.DAT', 'USER.DAT']) {
    const input = path.join(source, name), output = path.join(out, name);
    const original = hashFile(input);
    const replace = (label, from, to, before, after, success = true) =>
        call(name + '-' + label, ['replace-equal', from, to, before, after], success);
    await replace('forward', input, output, oldRoot, target);
    assert.equal(fs.statSync(output).size, fs.statSync(input).size);
    const relocated = hashFile(output);
    assert.notEqual(relocated, original, 'No registered paths matched: ' + name);
    await replace('canonical', input, output + '.canonical', oldRoot, oldRoot);
    await replace('reverse', output, output + '.reverse', target, oldRoot);
    assert.equal(hashFile(output + '.reverse'), hashFile(output + '.canonical'));
    await replace('noop', input, output + '.noop', 'Z:\\not-a-root', 'Z:\\not-a-roox');
    assert.equal(hashFile(output + '.noop'), original);
    await replace('existing', input, output, oldRoot, target, false);
    assert.equal(hashFile(output), relocated);
    await replace('unequal', input, output + '.unequal', oldRoot, target + 'x', false);
    assert(!fs.existsSync(output + '.unequal'));
    fs.writeFileSync(output + '.truncated', fs.readFileSync(input).subarray(0, 48));
    await replace('truncated', output + '.truncated', output + '.invalid', oldRoot, target, false);
    assert(!fs.existsSync(output + '.invalid'));
    assert.equal(hashFile(input), original);
    hives.push({ name, original, relocated });
}
const input = path.join(out, 'text.input'), output = path.join(out, 'text.output');
const text = ';!%&<>\r\n\r\npath=o:\\old\\SYSTEM\nother=O:\\OLDSUFFIX\r\n\xff\0o:\\OLD';
fs.writeFileSync(input, text, 'latin1');
await call('literal-text', ['replace-text', input, output, 'O:\\OLD', 'Q:\\LongerRoot'], true);
assert(fs.readFileSync(output).equals(Buffer.from(text.replace(/O:\\OLD/gi, 'Q:\\LongerRoot'), 'latin1')));
const invalid = path.join(out, 'hive-as-text');
await call('hive-as-text', ['replace-text', path.join(source, 'SYSTEM.DAT'), invalid, oldRoot, target], false);
assert(!fs.existsSync(invalid));
for (const hive of hives) assert.equal(hashFile(path.join(source, hive.name)), hive.original);
writeJson(path.join(out, 'result.json'), { result: 'pass', cases, hives });
console.log('PASS Win95 hive and literal relocation and refusal controls');
