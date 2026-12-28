import { checkedPath } from '../../../support/output-path.mjs';
import { cmake } from '../../../support/cmake.mjs';
import assert from 'node:assert/strict';
import { spawnSync } from '../../../support/integration-process.mjs';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repo = fileURLToPath(new URL('../../../../', import.meta.url));
const [root] = process.argv.slice(2);
assert(root, 'Usage: verify-migrated-generators.mjs NEW_WORK_DIRECTORY');
const out = checkedPath(root, { buildOnly: true });
fs.mkdirSync(out);
const tool = name => path.join(repo, 'tools/build/native', name);
const sha = file => createHash('sha256').update(fs.readFileSync(file)).digest('hex');
function run(command, args, expected) {
    const result = spawnSync(command, args, { encoding: 'utf8', timeout: 30000 });
    if (result.error) throw result.error;
    assert.equal(result.status, expected, result.stdout + result.stderr);
    return result.stdout;
}

const rom = path.join(repo, 'src/mvdm-guest/softpc.new/roms/v7vga.rom');
const font = path.join(out, 'native_pc_font.h');
const generation = path.join(repo, 'tools/build/NativePcFont.cmake');
const fontArgs = input => ['-DROM=' + input, '-DOUTPUT=' + font, '-P', generation];
const expectedFont = 'b295271c7d37d9d409b77fb9e01d429fba8091f428ad7746a6a5073963790d83';
run(cmake, fontArgs(rom), 0);
assert.equal(sha(font), expectedFont);
const glyphs = [...fs.readFileSync(font, 'utf8').matchAll(/0x([a-f0-9]{2})/g)].map(x => parseInt(x[1], 16));
const bytes = fs.readFileSync(rom);
assert.deepEqual(Buffer.from(glyphs), Buffer.concat([bytes.subarray(0x2230, 0x3030), bytes.subarray(0x3990, 0x4990)]));
const changed = path.join(out, 'changed.rom');
const altered = Buffer.from(bytes);
altered[0x2230] ^= 1;
fs.writeFileSync(changed, altered);
run(cmake, fontArgs(changed), 1);
assert.equal(sha(font), expectedFont);
console.log('PASS pinned font, independent glyph readback and rejected altered input');

const cvidc = path.join(out, 'cvidc_cpu_binding.inc');
run(cmake, ['-DOUTPUT=' + cvidc, '-DBASE=' + path.join(repo, 'src/mvdm-host/softpc.new/base'), '-P', tool('cvidc.cmake')], 0);
const expected = {
    'cvidc_accessor_cases.inc': 'f69b1244cd763084239d4775c76a6d5414009ddac7b1ad2c02bf926616cf3a49',
    'cvidc_cpu_binding.inc': '2b931486dcec083ea014511cd80e8aaad6fb81dbc9c08bdb20f0d6a39af45266',
    'v7_selected_plane.h': '4b29b95ae0c805b0383a73f42306e60cbe16177b7f3d46a67bdc48b50bc0f856'
};
for (const [name, digest] of Object.entries(expected)) assert.equal(sha(path.join(out, name)), digest);
assert(!fs.existsSync(path.join(out, 'cvidc_selected_providers.inc')), 'Duplicate CPU/SAS declarations');
const invalidBase = path.join(out, 'missing-source');
run(cmake, ['-DOUTPUT=' + cvidc, '-DBASE=' + invalidBase, '-P', tool('cvidc.cmake')], 1);
assert.equal(sha(cvidc), expected['cvidc_cpu_binding.inc']);
console.log('PASS three original C-VID outputs and missing-input rejection');

const worker = path.join(repo, 'build/.ninja/msvc-x86-release/worker');
const map = path.join(worker, 'ntvdm.exe.map');
const object = path.join(worker, 'obj/dpmi/dpmiint.obj');
const testTib = (m, obj, expectedExit) => run(cmake, ['-DMAP=' + m, '-DOBJECT=' + obj, '-P', tool('verify-vdm-tib.cmake')], expectedExit);
assert.match(testTib(map, object, 0), /owner=dpmiint.obj bytes=1652/);
const badObject = path.join(out, 'truncated.obj');
fs.writeFileSync(badObject, fs.readFileSync(object).subarray(0, 20));
testTib(map, badObject, 1);
const badMap = path.join(out, 'wrong-owner.map');
const mapSource = fs.readFileSync(map, 'latin1');
const wrongOwner = mapSource.replace(/^.*\b_VdmTib\s.*dpmiint\.obj.*$/m, row => row.replace('dpmiint.obj', 'wrong.obj'));
assert.notEqual(wrongOwner, mapSource);
fs.writeFileSync(badMap, wrongOwner, 'latin1');
testTib(badMap, object, 1);
console.log('PASS actual TIB owner, truncated COFF and wrong linked owner controls');
