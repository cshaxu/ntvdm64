import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../observation/fixture-process.mjs';

const { X86, X64, BuildRoot } = fixtureOptions(['X86', 'X64', 'BuildRoot']);
const output = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const sources = { x86: fs.realpathSync(X86), x64: fs.realpathSync(X64) };
const copies = {};
const inputs = [];
for (const [arch, source] of Object.entries(sources)) {
    const directory = path.join(output, arch);
    fs.mkdirSync(directory);
    const image = path.join(directory, 'nthook-install-test.exe');
    fs.copyFileSync(source, image, fs.constants.COPYFILE_EXCL);
    const sha256 = hashFile(source);
    assert.equal(hashFile(image), sha256);
    inputs.push({ arch, source, sha256 });
    copies[arch] = image;
}
writeJson(path.join(output, 'inputs.json'), inputs);

for (const [from, image] of Object.entries(copies)) {
    const cwd = path.dirname(image);
    for (const [to, target] of Object.entries(copies)) {
        for (const name of ['nthook32.dll', 'nthook64.dll']) {
            assert(!fs.existsSync(path.join(cwd, name)), 'Unexpected Hook DLL: ' + name);
        }
        const stem = path.join(output, from + '-to-' + to);
        const args = ['missing-dll', target];
        const result = await runOwned(image, args, {
            cwd, stdout: stem + '.stdout', stderr: stem + '.stderr', timeout: 120000
        });
        writeJson(stem + '.process.json', { image, args, ...result });
        assert.equal(result.exit, 0, 'Fixture failed: ' + stem);
        assert.match(fs.readFileSync(stem + '.stdout', 'utf8'), /MISSING_HOOK_DLL_PAYLOAD_PASS/);
    }
}
console.log('PASS all four width pairs with neither Hook DLL beside the fixture');
