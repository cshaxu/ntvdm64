import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

const { NativeBuild, X86Build, LogRoot } = fixtureOptions(['NativeBuild', 'X86Build', 'LogRoot']);
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const roots = new Map([['x64', fs.realpathSync(NativeBuild)], ['x86', fs.realpathSync(X86Build)]]);
const results = [];
async function run(arch, name, args = []) {
    const image = path.join(roots.get(arch), name + '.exe');
    const log = path.join(out, arch + '-' + name + '.txt');
    const hash = hashFile(image);
    const result = await runOwned(image, args, { cwd: repo, stdout: log, timeout: 60000 });
    assert.equal(hashFile(image), hash, 'Fixture image changed: ' + image);
    results.push({ name, arch, image, hash, exit: result.exit });
    assert.equal(result.exit, 0, 'Fixture failed: ' + log);
}

try {
    for (const arch of roots.keys())
        for (const name of ['native-capture-test', 'frontend-scope-lifetime-test', 'rtl-x86-fixture'])
            await run(arch, name);
    await run('x64', 'application-search-test', [path.join(out, 'search-fixture')]);
    const windows = process.env.WINDIR;
    assert(windows, 'Missing WINDIR');
    await run('x64', 'run16-image-classification-test', [
        'System32/notepad.exe', 'SysWOW64/cmd.exe', 'System32/kernel32.dll', 'System32/cmd.exe'
    ].map(file => path.join(windows, file)));
} finally {
    writeJson(path.join(out, 'results.json'), results);
}
console.log('PASS native launcher capture, environment, scope, search, and image classification');
