import assert from 'node:assert/strict';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

const { EvidenceRoot } = fixtureOptions(['EvidenceRoot']);
const root = freshEvidence('EvidenceRoot', ['--evidence-root', path.resolve(repo, EvidenceRoot)]);
const cases = [];
const result = { result: 'failed', cases, product_changed: false, guest_changed: false };
const output = name => {
    return { stdout: path.join(root, name + '.stdout.txt'), stderr: path.join(root, name + '.stderr.txt') };
};
function record(name, receipt) {
    cases.push({ case: name, ...receipt });
    assert.equal(receipt.exit, 0, name + ' failed');
}
try {
    record('build', await buildFixture(['x86', 'keyboard-contracts'], output('build')));
    const images = [];
    for (const name of ['keyboard_origin_return', 'keyboard_bios_join', 'keyboard_origin_device', 'unused_key_return']) {
        const file = path.join(repo, 'build/.ninja/fixtures-x86', name + '.exe');
        images.push({ Path: file, Hash: hashFile(file) });
        record(name, await runOwned(file, [], output(name)));
    }
    writeJson(path.join(root, 'inputs.json'), images);
    result.result = 'pass';
    result.scope = 'Current projected keyboard/host routines and actual history carrier; bounded event/device providers, not guest input acceptance.';
} catch (error) {
    result.error = error.message;
    console.error(error.message);
    process.exitCode = 1;
}
writeJson(path.join(root, 'result.json'), result);
if (result.result === 'pass') console.log('PASS native keyboard contracts');
