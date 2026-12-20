import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { EvidenceRoot, Suite = 'cpu' } = fixtureOptions(['EvidenceRoot'], ['Suite']);
assert(['cpu', 'callback'].includes(Suite), 'Expected cpu or callback suite');
const root = freshEvidence('EvidenceRoot', ['--evidence-root', path.resolve(EvidenceRoot)]);
const worker = path.join(repo, 'build/.ninja/msvc-x86-release/worker');
const cases = [];
const result = { result: 'failed', cases, product_changed: false, guest_changed: false };
const log = (name, stream) => path.join(root, name + '.' + stream + '.txt');
const output = (name, stream = 'stdout') => fs.readFileSync(log(name, stream), 'utf8');
const fingerprints = files => files.map(file => ({ Path: file, Hash: hashFile(file) }));

async function run(name, expected, target, args = []) {
    const options = { stdout: log(name, 'stdout'), stderr: log(name, 'stderr') };
    const receipt = target
        ? await buildFixture(['x86', target], options)
        : await runOwned(path.join(worker, args[0]), args.slice(1), options);
    cases.push({ case: name, ...receipt, expected });
    assert.equal(receipt.exit === 0, expected === 0, name + ' unexpected exit ' + receipt.exit);
}

async function verifyCallback() {
    await run('build', 0, 'ccpu-callback');
    const fixtureNames = ['original-callback-ccpu', 'ccpu-high-linear-page-test'];
    const map = path.join(worker, 'ccpu-memory-suite.exe.map');
    assert.match(fs.readFileSync(map, 'utf8'), /^.*_CALLF\s+[^\r\n]*original-ccpu386:call\.obj/m,
        'Selected original CALLF owner not found');
    for (const name of fixtureNames) {
        const memory = name === fixtureNames[1];
        const image = path.join(worker, (memory ? 'ccpu-memory-suite' : name) + '.exe');
        const receipt = await runOwned(image, memory ? ['high-linear-page'] : [], { stdout: log(name, 'stdout'), stderr: log(name, 'stderr'), timeout: 30000,
            env: { ...process.env, CCPU_CALLF_CHECK: '1' } });
        cases.push({ case: name, ...receipt, sha256: hashFile(image) });
        assert.equal(receipt.exit, 0, name + ' failed');
    }
    assert(output(fixtureNames[1], 'stderr').includes('CCPU_CALLF_RETF_OK'), 'Missing CALLF/RETF witness');
    assert(output(fixtureNames[1]).includes('CCPU_HIGH_LINEAR_PAGE_BOUNDARY_OK'), 'Missing high-page witness');
    writeJson(path.join(root, 'inputs.json'), fingerprints([map, fileURLToPath(import.meta.url)]));
    return 'Original CALLF callback owner and high-linear-page CALLF/RETF register and stack witness.';
}

async function verifyCpu() {
    await run('build', 0, 'cpu-contracts');
    const required = path.join(worker, 'obj/ccpu/c_neg64.obj');
    const optional = ['original-ccpu386.lib', 'ntvdm.exe'].map(name => path.join(worker, name)).filter(file => fs.existsSync(file));
    const before = fingerprints([required, ...optional]);
    for (const name of ['ccpu-neg64-negative', 'ccpu-leaf-negative']) {
        await run(name, 1, name);
        assert.match(output(name) + output(name, 'stderr'), /C4113.*differs in parameter lists/i, name + ' wrong signature was not specifically rejected');
    }
    await run('neg64', 0, null, ['ccpu-neg64.exe']);
    assert.match(output('neg64'), /PASS CCPU NEG64 cases=631410 pointer_orders=2 unsigned_mod64=1 guards=1 involution=1/i);
    await run('wrong-oracle', 1, null, ['ccpu-neg64.exe', '--wrong-oracle']);
    assert.match(output('wrong-oracle'), /FAIL NEG64 case=0/i);
    await run('notification', 0, null, ['ccpu-notification.exe']);
    await run('native-prefix', 0, null, ['native-int-prefix.exe']);
    assert.deepEqual(fingerprints(before.map(item => item.Path)), before, 'Normal cached input changed');
    writeJson(path.join(root, 'cache-inputs.json'), before);
    writeJson(path.join(root, 'inputs.json'), fingerprints([
        ...['ccpu-neg64.exe', 'ccpu-notification.exe', 'native-int-prefix.exe', 'notification_body.inc'].map(name => path.join(worker, name)),
        path.join(repo, 'tools/build/worker/cpu-tests.cmake'), fileURLToPath(import.meta.url)
    ]));
    return 'Native NEG64 helper and declarations; projected CPU event functions; host x86 INT-prefix reference.';
}

try {
    result.scope = await (Suite === 'callback' ? verifyCallback() : verifyCpu());
    result.result = 'pass';
} catch (error) {
    result.error = error.message;
    console.error(error.message);
    process.exitCode = 1;
}
writeJson(path.join(root, 'result.json'), result);
if (result.result === 'pass') console.log('PASS native CPU contracts');
