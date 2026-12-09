import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { BuildRoot } = fixtureOptions(['BuildRoot']);
const root = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const release = path.join(repo, 'assets/release');
const cache = path.join(repo, 'build/.ninja/msvc-x86-release');
const worker = path.join(cache, 'worker'), wow = path.join(cache, 'wow32');
const tool = path.join(repo, 'build/.ninja/build-tools/prepare-wow-diagnostic.cmd');
const at = file => path.join(root, file);
const staged = (destination, leaf) => path.join(at(destination), 'WINNT/system32', leaf);
const cases = [];
async function run(name, args, success) {
    const command = cmdLine(tool, args);
    const result = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command],
        { stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt'), windowsVerbatimArguments: true, timeout: 60000 });
    cases.push({ name, command, ...result });
    assert.equal(result.exit === 0, success, 'Unexpected stage result: ' + name);
}
const manifestPath = path.join(release, 'release-manifest.json');
const manifestHash = hashFile(manifestPath);
const manifest = JSON.parse(fs.readFileSync(manifestPath, 'utf8'));
assert(manifest.length, 'Empty release manifest');
function verifyImages(destination) {
    for (const { Name, Sha256 } of manifest) {
        assert(Name && path.basename(Name) === Name, 'Invalid manifest image name');
        assert.equal(hashFile(staged(destination, Name)), Sha256.toUpperCase(), 'Published image changed: ' + Name);
    }
}
await run('normal', [at('package'), release, worker, wow], true);
verifyImages('package');
for (const [name, folder] of [['ntvdm.exe', worker], ['wow32.dll', wow]])
    assert.equal(hashFile(staged('package', name + '.map')), hashFile(path.join(folder, name + '.map')));
await run('release-only', [at('release-only'), release], true);
verifyImages('release-only');
assert(!fs.existsSync(staged('release-only', 'ntvdm.exe.map')));
const prepared = at('package/prepared.txt'), before = hashFile(prepared);
await run('existing', [at('package'), release, worker, wow], false);
assert.equal(hashFile(prepared), before);
await run('unsupported', [at('unsupported'), release, worker, wow, path.join(release, 'run16.exe')], false);
assert(!fs.existsSync(at('unsupported')));
fs.mkdirSync(at('invalid'));
fs.writeFileSync(at('invalid/' + 'release-manifest.json'), '[]');
await run('invalid-manifest', [at('rejected'), at('invalid'), worker, wow], false);
assert(!fs.existsSync(at('rejected/prepared.txt')));
fs.mkdirSync(at('mismatch'));
fs.copyFileSync(manifestPath, at('mismatch/release-manifest.json'), fs.constants.COPYFILE_EXCL);
for (const { Name } of manifest) fs.writeFileSync(at('mismatch/' + Name), 'wrong test image', { flag: 'wx' });
await run('mismatch', [at('bad-hash'), at('mismatch'), worker, wow], false);
assert(!fs.existsSync(at('bad-hash/WINNT')));
assert.equal(hashFile(manifestPath), manifestHash);
writeJson(at('result.json'), { result: 'pass', cases, images: manifest.length, manifestHash });
console.log('PASS staged release identities, MAP copies and four rejection controls');
