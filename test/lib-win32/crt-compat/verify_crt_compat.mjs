import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const options = fixtureOptions(['OutputRoot', 'WorkerBuildRoot', 'WowBuildRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, options.OutputRoot)]);
const worker = fs.realpathSync(path.resolve(repo, options.WorkerBuildRoot));
const wow = fs.realpathSync(path.resolve(repo, options.WowBuildRoot));
const results = [];
const read = file => fs.readFileSync(file, 'utf8');
async function nativeBuild(target, label, rejection) {
    const stdout = path.join(out, label + '.log');
    const result = await buildFixture(['x86', target, wow], { stdout, stderr: path.join(out, label + '.stderr.log') });
    results.push({ target, ...result });
    if (rejection) {
        assert.notEqual(result.exit, 0, target + ' unexpectedly linked');
        assert.match(read(stdout) + read(path.join(out, label + '.stderr.log')), rejection);
    } else assert.equal(result.exit, 0, target + ' build failed');
}
await nativeBuild('crt-contracts', 'build');
const native = path.join(wow, 'tests/crt');
const object = path.relative(wow, read(path.join(native, 'standalone-object.txt')).trim()).split(path.sep).join('/');
const ninja = mode => execFileSync('ninja', ['-C', wow, '-t', mode, object],
    { encoding: 'utf8', windowsHide: true, timeout: 30000 });
const compile = ninja('commands'), headers = ninja('deps');
assert(compile, 'Missing CRT compile command');
assert.doesNotMatch(compile, /\/FI\s*"?.*?src[/\\]compat[/\\]/i);
assert.match(headers, /\(VALID\)/);
assert.doesNotMatch(headers, /src[/\\](?:compat|mvdm-host|non-mvdm)[/\\]/i);
for (const tree of [worker, wow]) {
    const graph = read(path.join(tree, 'build.ninja'));
    assert.match(graph, /src\/lib-win32\/crt-compat\/crt_compat\.c/i);
    assert.doesNotMatch(graph, /src\/ntvdm-exe\/win32\/crt_compat\.c/i);
    if (tree === worker) assert.match(graph, /build ntvdm\.exe[^\r\n]*lib-crt-compat\.lib/i);
}
const workerMap = read(path.join(worker, 'ntvdm.exe.map'));
assert.match(workerMap, /^.*\s_sprintf\s+.*lib-crt-compat:crt_compat(?:\.c)?\.obj\s*$/m);
assert.match(workerMap, /^.*\s_sscanf\s+.*lib-crt-compat:crt_compat(?:\.c)?\.obj\s*$/m);
assert.match(read(path.join(wow, 'wow32.dll.map')), /^.*\s_sprintf\s+.*legacy_stdio_definitions:legacy_stdio_definitions\.obj\s*$/m);
for (const [file, label] of [['standalone.exe', 'crt-test'], ['production.exe', 'wow-crt-test']]) {
    const image = path.join(out, label + '.exe');
    fs.copyFileSync(path.join(native, file), image, fs.constants.COPYFILE_EXCL);
    const result = await runOwned(image, [], { cwd: out, stdout: path.join(out, label + '.log') });
    results.push({ target: label, ...result });
    assert.equal(result.exit, 0, label + ' formatting behavior failed');
}
await nativeBuild('crt-missing', 'missing', /LNK2019/);
await nativeBuild('crt-duplicate', 'duplicate', /LNK2005/);
writeJson(path.join(out, 'result.json'), results);
console.log('PASS CRT source ownership, header isolation, formatting, and link rejection controls');
