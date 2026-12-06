import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, repo } from '../../test/observation/fixture-process.mjs';

const { NinjaExecutable = 'ninja' } = fixtureOptions([], ['NinjaExecutable']);
const native = path.join(repo, 'build/.ninja');
const products = [
    ['msvc-x86-release/worker', 'ntvdm.exe', 'VCDEX.DLL', 'VDMREDIR.dll', 'NTVDMD.DLL', 'VJOY.DLL', 'nthook32.dll'],
    ['msvc-x86-release/wow32', 'wow32.dll'], ['msvc-x64-release/launcher', 'run16.exe'],
    ['msvc-x64-release/frontend', 'ntcon.exe'], ['msvc-x64-release/worker', 'ntvwm.exe'],
    ['msvc-x64-release/monitor', 'ntmon.exe'], ['msvc-x64-release/service', 'ntsrv.exe'],
    ['msvc-x64-release/hook', 'nthook64.dll']
];
const worker = path.join(native, 'msvc-x86-release/worker/generated');
const files = new Set(['softpc-embedded-roms.rc', 'ntvdm-wow32-provider.def'].map(name => path.join(worker, name)));
let intermediates = 0;
for (const architecture of ['msvc-x86-release', 'msvc-x64-release']) {
    const directory = path.join(native, architecture);
    for (const entry of fs.readdirSync(directory, { recursive: true, withFileTypes: true })) {
        if (!entry.isFile() || !/\.(obj|lib|res)$/i.test(entry.name)) continue;
        files.add(path.join(entry.parentPath, entry.name));
        ++intermediates;
    }
}
assert(intermediates, 'Missing production intermediates');
for (const [directory, ...names] of products) {
    for (const name of names) {
        const file = path.join(native, directory, name);
        const pe = fs.readFileSync(file);
        const offset = pe.readUInt32LE(0x3c);
        assert.equal(pe.readUInt32LE(offset), 0x4550, 'Missing PE signature: ' + name);
        assert.equal(pe.readUInt16LE(offset + 4), directory.startsWith('msvc-x86-') ? 0x14c : 0x8664,
            'Wrong PE architecture: ' + name);
        files.add(file);
    }
}
const fingerprint = file => [hashFile(file), fs.statSync(file, { bigint: true }).mtimeNs];
const before = new Map([...files].map(file => [file, fingerprint(file)]));
for (let iteration = 0; iteration < 2; ++iteration) {
    const built = spawnSync(process.env.ComSpec || 'cmd.exe', ['/d', '/c', 'tools\\build.cmd'], { cwd: repo, stdio: 'inherit' });
    if (built.error) throw built.error;
    assert.equal(built.status, 0, 'CMD production build failed');
    for (const [file, wanted] of before) assert.deepEqual(fingerprint(file), wanted, 'Unchanged file rewritten: ' + file);
    for (const [directory, ...names] of products) {
        const plan = spawnSync(NinjaExecutable, ['-C', path.join(native, directory), '-n', ...names], {
            cwd: repo, encoding: 'utf8', windowsHide: true
        });
        if (plan.error) throw plan.error;
        assert.equal(plan.status, 0, plan.stderr);
        assert.match(plan.stdout, /ninja: no work to do\./i, 'Prebuilt product graph is not a no-op: ' + directory);
    }
}
console.log('PASS thirteen PE architectures, two CMD no-op builds and eight no-op Ninja graphs');
