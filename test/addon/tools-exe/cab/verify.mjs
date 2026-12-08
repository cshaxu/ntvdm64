import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../observation/fixture-process.mjs';

const { Cab, Output } = fixtureOptions(['Output'], ['Cab']);
const cab = fs.realpathSync(Cab ?? path.join(repo, 'build/.ninja/addon/cab/cab.exe'));
const out = freshEvidence('Output', ['--output', Output]);
const loc = name => path.join(out, name);
const input = loc('input');
fs.mkdirSync(input);
let state = 2718;
for (const file of ['alpha.bin', 'beta.dat', 'gamma.txt']) {
    const contents = Buffer.alloc(180000);
    for (let index = 0; index < contents.length; ++index) {
        state ^= state << 13;
        state ^= state >>> 17;
        state ^= state << 5;
        contents[index] = state;
    }
    fs.writeFileSync(path.join(input, file), contents);
}
const replacement = loc('replacement.txt');
fs.writeFileSync(replacement, 'generic replacement fixture');
const steps = [];
async function run(name, args, success = true) {
    const result = await runOwned(cab, args, { timeout: 30000, stdout: loc(name + '.log'), stderr: loc(name + '.err') });
    steps.push({ name, exit: result.exit, expectedSuccess: success });
    assert.equal(result.exit === 0, success, 'Unexpected CAB exit: ' + name + ' (' + result.exit + ')');
}
function sameFiles(root, namesToSources) {
    for (const [name, source] of Object.entries(namesToSources)) {
        assert.equal(hashFile(path.join(root, 'files', name)), hashFile(source), 'Unexpected bytes: ' + name);
    }
}
const originals = Object.fromEntries(fs.readdirSync(input).map(name => [name, path.join(input, name)]));
const packed = loc('packed/sample01.cab');
await run('pack', ['pack', input, loc('packed'), '--prefix', 'sample', '--cab-size', '65536']);
const cabinets = fs.readdirSync(loc('packed')).filter(name => /\.cab$/i.test(name)).length;
assert(cabinets >= 3, 'Continuation was not exercised');
await run('list', ['list', packed]);
await run('extract', ['extract', packed, loc('extracted')]);
sameFiles(loc('extracted'), originals);
const combined = ['--replace', 'alpha.bin', replacement, '--replace', 'gamma.txt', replacement];
await run('repack', ['repack', packed, loc('repacked'), ...combined]);
await run('extract-repacked', ['extract', loc('repacked/sample01.cab'), loc('re-extracted')]);
sameFiles(loc('re-extracted'), { 'alpha.bin': replacement, 'gamma.txt': replacement, 'beta.dat': originals['beta.dat'] });
await run('local-spanning-refusal', ['replace', packed, loc('local-span'), '--replace', 'alpha.bin', replacement], false);

const small = loc('small-input');
fs.mkdirSync(small);
for (const name of ['one.dat', 'two.dat', 'three.dat']) fs.writeFileSync(path.join(small, name), ('payload-' + name).repeat(2000));
const local = loc('local-source/data01.cab');
await run('local-source', ['pack', small, loc('local-source')]);
await run('local-change', ['replace', local, loc('local-change'), '--replace', 'one.dat', replacement, '--replace', 'three.dat', replacement]);
await run('local-extract', ['extract', loc('local-change/data01.cab'), loc('local-extract')]);
sameFiles(loc('local-extract'), { 'one.dat': replacement, 'three.dat': replacement, 'two.dat': path.join(small, 'two.dat') });
await run('local-identity', ['replace', local, loc('local-identity'), '--replace', 'one.dat', path.join(small, 'one.dat')]);
assert.equal(hashFile(local), hashFile(loc('local-identity/data01.cab')), 'A no-op changed the cabinet');
fs.writeFileSync(loc('invalid.cab'), Buffer.from([1, 2, 3, 4]));
fs.mkdirSync(loc('nested/child'), { recursive: true });
for (const [name, arguments_] of [
    ['local-missing', ['replace', local, loc('local-missing'), '--replace', 'missing.dat', replacement]],
    ['local-duplicate', ['replace', local, loc('local-duplicate'), '--replace', 'one.dat', replacement, '--replace', 'one.dat', replacement]],
    ['existing-output', ['extract', packed, loc('extracted')]],
    ['missing-member', ['repack', packed, loc('missing'), '--replace', 'absent.txt', replacement]],
    ['duplicate-replacement', ['repack', packed, loc('duplicate'), '--replace', 'alpha.bin', replacement, '--replace', 'alpha.bin', replacement]],
    ['bad-option', ['pack', input, loc('bad'), '--layout', 'irrelevant']],
    ['bad-capacity', ['pack', input, loc('small'), '--cab-size', '0']],
    ['duplicate-output', ['pack', input, loc('packed')]],
    ['invalid-cabinet', ['list', loc('invalid.cab')]],
    ['nested-directory', ['pack', loc('nested'), loc('nested-output')]]
]) await run(name, arguments_, false);
fs.mkdirSync(loc('large'));
const oversize = loc('large/oversize.bin');
fs.writeFileSync(oversize, Buffer.alloc(0), { flag: 'wx' });
try {
    execFileSync(path.join(process.env.SystemRoot, 'System32/fsutil.exe'), ['sparse', 'setflag', oversize],
        { windowsHide: true, timeout: 15000 });
    fs.truncateSync(oversize, 2147483648);
    await run('oversize-input', ['pack', loc('large'), loc('oversize-output')], false);
} finally {
    fs.unlinkSync(oversize);
}
sameFiles(loc('extracted'), originals);
writeJson(loc('result.json'), { passed: true, cabinets, toolSha256: hashFile(cab), steps });
console.log('PASS generic cabinet operations (' + steps.length + ' commands)');
