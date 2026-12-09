import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { BuildRoot } = fixtureOptions(['BuildRoot']);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const at = name => path.join(out, name);
const provider = path.join(repo, 'build/.ninja/msvc-x86-release/wow32');
const build = await buildFixture(['x86', 'wow-native-references'], { stdout: at('build.log') });
assert.equal(build.exit, 0, 'Native reference compilation failed');
const image = at('probe.exe');
fs.copyFileSync(path.join(provider, 'native-query.exe'), image, fs.constants.COPYFILE_EXCL);
const probe = await runOwned(image, [], { cwd: out, stdout: at('result.txt'), stderr: at('error.txt'), timeout: 30000 });
assert.equal(probe.exit, 0, 'Native query contract failed');
const marker = fs.readFileSync(at('result.txt'), 'utf8').match(/WOW_NATIVE_QUERY_CONTRACT checks=(\d+) errors=0 rows=8/);
assert(marker, 'Missing native query matrix result');
const objects = fs.readFileSync(path.join(provider, 'native-query-objects.txt'), 'utf8').split(/\r?\n/).filter(Boolean);
assert(objects.length && objects.every(file => fs.statSync(file).isFile()), 'Selected WOW object references missing');
const compiler = path.join(provider, 'msvc-x86.cmd');
const command = cmdLine(compiler, ['dumpbin.exe', '/symbols', ...objects]);
const symbols = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command],
    { stdout: at('product-symbols.txt'), windowsVerbatimArguments: true, timeout: 30000 });
assert.equal(symbols.exit, 0, 'Current product symbol read failed');
const text = fs.readFileSync(at('product-symbols.txt'), 'utf8');
const apis = ['GetClientRect', 'GetWindowRect', 'GetClassNameA', 'GetPropA', 'SetPropA', 'RemovePropA',
    'ExcludeUpdateRgn', 'InvalidateRgn', 'ValidateRgn'];
for (const name of apis) {
    assert.doesNotMatch(text, new RegExp('wow_native_' + name, 'i'));
    assert.match(text, new RegExp('UNDEF[^\\r\\n]*_' + name + '@', 'i'), 'Original native binding missing: ' + name);
}
writeJson(at('inputs.json'), Object.fromEntries(
    [image, compiler, path.join(repo, 'test/integration/observation/wow_native_query_contract.c'), ...objects].map(file => [file, hashFile(file)])));
writeJson(at('result.json'), { result: 'pass', checks: Number(marker[1]), rows: 8, originalBindings: apis });
console.log('PASS native USER32 query matrix and original product object bindings');
