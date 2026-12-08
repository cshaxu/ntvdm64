import assert from 'node:assert/strict';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson }
    from '../observation/fixture-process.mjs';

const start = performance.now();
const { OutputRoot } = fixtureOptions(['OutputRoot']);
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const exe = name => path.join(repo, 'build/.ninja/addon', name, name + '.exe');
const cases = [];
const preparationMs = Math.round(performance.now() - start);
const buildStart = performance.now();
for (const [script, target] of [
    ['tools/build-addon.cmd', 'all'],
    ['tools/build/addon/lfncmp95/build.cmd', 'lfncmp95-contract']
]) {
    const build = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, script), [target])],
        { stdout: path.join(output, target + '.build.log'), stderr: path.join(output, target + '.build.err'),
            windowsVerbatimArguments: true, timeout: 180000 });
    assert.equal(build.exit, 0, 'Addon fixture build failed: ' + target + ' in ' + output);
}
const buildMs = Math.round(performance.now() - buildStart);

const lfn = path.join(repo, 'build/.ninja/addon-lfncmp95-x86/lfncmp95-contract.exe');
const lfnStart = performance.now();
const lfnRun = await runOwned(lfn, ['--unit'], {
    stdout: path.join(output, 'lfncmp95-vdd.log'), stderr: path.join(output, 'lfncmp95-vdd.err'), timeout: 30000
});
assert.equal(lfnRun.exit, 0, 'LFNCMP95 request unit failed: ' + output);
cases.push({ name: 'lfncmp95-vdd-request', component: 'addon', architecture: 'x86', passed: true,
    elapsedMs: Math.round(performance.now() - lfnStart), inputs: [{ id: 'lfncmp95-contract', sha256: hashFile(lfn) }] });

async function verify(name, providers, script, args, outputOption) {
    const reportRoot = path.join(output, name);
    const started = performance.now();
    const execution = await runOwned(process.execPath,
        [path.join(repo, script), ...args, outputOption, reportRoot],
        { stdout: reportRoot + '.log', stderr: reportRoot + '.err', timeout: 90000 });
    assert.equal(execution.exit, 0, 'Addon unit failed: ' + reportRoot + '.err');
    cases.push({ name, component: 'addon', architecture: 'x64', passed: true,
        elapsedMs: Math.round(performance.now() - started),
        inputs: providers.map(id => ({ id, sha256: hashFile(exe(id)) })) });
}

const root = 'test/addon/tools-exe/';
await verify('cab', ['cab'], root + 'cab/verify.mjs', ['--cab', exe('cab')], '--output');
for (const name of ['grp', 'lnk', 'pif']) {
    const options = name === 'lnk' ? ['--unit', '1'] : [];
    await verify(name, [name], root + 'verify-formats.mjs', [name, '--tool', exe(name), ...options], '--out');
}
await verify('ini', ['ini'], root + 'ini/verify.mjs', ['--tool', exe('ini')], '--out');
await verify('reg-shared-values', ['reg'], root + 'reg/verify-layout.mjs',
    ['shared', '--reg', exe('reg')], '--out');
for (const suite of ['pif-hash', 'szdd']) {
    const providers = suite === 'szdd' ? ['szdd'] : ['pif', 'hash'];
    await verify(suite, providers, root + 'verify-patch-utilities.mjs',
        ['--suite', suite, '--pif', exe('pif'), '--hash', exe('hash'), '--szdd', exe('szdd')], '--build-root');
}
await verify('winpath', ['winpath'], 'test/addon/winpath-exe/verify-win95-relocation.mjs',
    ['--unit', '1', '--tool', exe('winpath')], '--output-root');

const elapsedMs = Math.round(performance.now() - start);
writeJson(path.join(output, 'result.json'), {
    cases, preparationMs, buildMs, executionMs: elapsedMs - preparationMs - buildMs, elapsedMs
});
console.log('PASS addon units: ' + cases.length + ' groups');
