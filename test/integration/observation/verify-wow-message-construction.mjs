import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { assertWowMessageWitness, wowMessageSources } from '../../support/wow-message-witness.mjs';

const { BuildRoot, Transaction = '0' } = fixtureOptions(['BuildRoot'], ['Transaction']);
assert(['0', '1'].includes(Transaction), 'Expected --transaction 0 or 1');
const root = freshEvidence('BuildRoot', ['--build-root', path.resolve(BuildRoot)]);
const kind = Transaction === '1' ? 'transaction' : 'construction';
const native = path.join(repo, 'build/.ninja/fixtures-x86');
const inputRows = files => files.map(file => ({ file, sha256: hashFile(file) }));
const sourceInputs = inputRows(wowMessageSources.map(file => path.join(repo, file)));
writeJson(path.join(root, 'source-inputs.json'), sourceInputs);

try {
    const target = 'wow-message-' + kind + '-contract';
    const built = await buildFixture(['x86', target], { stdout: path.join(root, 'build.log') });
    assert.equal(built.exit, 0, 'Native construction build failed');
    const fixture = path.join(root, 'unit.exe');
    fs.copyFileSync(path.join(native, target + '.exe'), fixture, fs.constants.COPYFILE_EXCL);
    const headers = path.join(native, 'message-' + kind);
    const inputs = inputRows([
        ...fs.readdirSync(headers).filter(name => name.endsWith('.h')).map(name => path.join(headers, name)),
        fixture, fileURLToPath(import.meta.url), path.join(repo, 'test/mvdm-host/wow32/message_construction_fixture.c'),
        path.join(repo, 'test/support/wow-message-witness.mjs'),
        path.join(repo, 'tools/build/fixtures/wow-construction.cmake'), path.join(repo, 'tools/build/SourceProjection.cmake'),
    ]);
    writeJson(path.join(root, 'inputs.json'), inputs);
    const stdout = path.join(root, 'body-candidate.stdout.log');
    const receipt = await runOwned(fixture, [], { cwd: root, stdout, stderr: path.join(root, 'body-candidate.stderr.log'), timeout: 30000 });
    writeJson(path.join(root, 'steps.json'), [{ name: 'body-candidate', file: fixture, ...receipt, deadlineSeconds: 30 }]);
    assert.equal(receipt.exit, 0, 'Native construction case did not finish successfully');
    const current = fs.readFileSync(stdout, 'utf8');
    assertWowMessageWitness(current, kind === 'transaction');
    for (const { file, sha256 } of [...sourceInputs, ...inputs]) {
        assert.equal(hashFile(file), sha256, 'Construction input changed during run: ' + file);
    }
    writeJson(path.join(root, 'result.json'), {
        passed: true, kind, scope: 'Current exact-body service doubles; no guest or runtime proof.', end: new Date().toISOString(),
    });
    console.log('PASS WOW message ' + kind);
} catch (error) {
    fs.writeFileSync(path.join(root, 'failure.txt'), String(error.stack ?? error) + '\n');
    throw error;
}
