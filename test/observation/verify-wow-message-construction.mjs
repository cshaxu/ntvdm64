import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from './fixture-process.mjs';

const { BuildRoot, Transaction = '0' } = fixtureOptions(['BuildRoot'], ['Transaction']);
assert(['0', '1'].includes(Transaction), 'Expected --transaction 0 or 1');
const root = freshEvidence('BuildRoot', ['--build-root', path.resolve(BuildRoot)]);
const kind = Transaction === '1' ? 'transaction' : 'construction';
const native = path.join(repo, 'build/.ninja/fixtures-x86');
const inputRows = files => files.map(file => ({ file, sha256: hashFile(file) }));
const sources = [
    'src/mvdm-host/inc/wow.h',
    ...['wow_message_lifetime.h', 'wow_message_progress.h', 'wow_control_message_abi.h'].map(name => 'src/compat/include/' + name),
    ...['wmdisp32.c', 'wmdisp32.h', 'wmsg16.c', 'wmsgcb.c', 'wparam.c', 'walias.h', 'wudlg.c', 'walloc16.c',
        'wcntl32.c', 'wcommdlg.c', 'wowhooks.c'].map(name => 'src/mvdm-host/wow32/' + name),
].map(file => path.join(repo, file));
const sourceInputs = inputRows(sources);
writeJson(path.join(root, 'source-inputs.json'), sourceInputs);

function verifyTransaction(current) {
    assert.match(current, /TRANSACTION_GROUP errors=0 heap_families=19 nested=1 global_locks=1 stack=1 cbt=1 guest_proof=0/);
    assert.equal([...current.matchAll(/^HOOK_COMPLETION family=([01]) mode=([0-3]) trapped=([01]) restored=([01])\r?$/gm)].length, 8,
        'Missing journal/mouse completion paths');
    assert.match(current, /DIALOG_GROUP errors=0 original_control=0 guest_proof=0/);
    assert.equal([...current.matchAll(/^DIALOG_ENTRY original=0 mode=/gm)].length, 5, 'Missing dialog entry cases');
    assert.equal([...current.matchAll(/^ISDIALOG_ENTRY original=0 mode=/gm)].length, 3, 'Missing IsDialogMessage entry cases');
    const families = [...current.matchAll(/^TRANSACTION_FAMILY index=(\d+) message=([0-9A-F]+) modes=5 errors=0 copy_fault=([01])\r?$/gm)];
    assert.equal(families.length, 19, 'Each delegated heap family must complete its five cases');
    for (const [index, [, family, , copyFault]] of families.entries()) {
        assert.equal(Number(family), index, 'Family ordering missing');
        if (![4, 11, 14, 16].includes(index)) assert.equal(copyFault, '1', 'Missing actual constructor-copy fault');
    }
}

try {
    const built = await buildFixture(['x86', 'wow-message-construction'], { stdout: path.join(root, 'build.log') });
    assert.equal(built.exit, 0, 'Native construction build failed');
    const fixture = path.join(root, 'unit.exe');
    fs.copyFileSync(path.join(native, 'wow-message-' + kind + '-contract.exe'), fixture, fs.constants.COPYFILE_EXCL);
    const headers = path.join(native, 'message-' + kind);
    const inputs = inputRows([
        ...fs.readdirSync(headers).filter(name => name.endsWith('.h')).map(name => path.join(headers, name)),
        fixture, fileURLToPath(import.meta.url), path.join(repo, 'test/observation/wow_message_construction_fixture.c'),
        path.join(repo, 'tools/build/fixtures/wow-construction.cmake'), path.join(repo, 'tools/build/SourceProjection.cmake'),
    ]);
    writeJson(path.join(root, 'inputs.json'), inputs);
    const stdout = path.join(root, 'body-candidate.stdout.log');
    const receipt = await runOwned(fixture, [], { cwd: root, stdout, stderr: path.join(root, 'body-candidate.stderr.log'), timeout: 30000 });
    writeJson(path.join(root, 'steps.json'), [{ name: 'body-candidate', file: fixture, ...receipt, deadlineSeconds: 30 }]);
    assert.equal(receipt.exit, 0, 'Native construction case did not finish successfully');
    const current = fs.readFileSync(stdout, 'utf8');
    assert.match(current, /COMBO_DIR modes=4 errors=0 exact_functions=2 guest_proof=0/);
    assert.match(current, /MESSAGE_CONSTRUCTION failures=0 scenarios=\d+ abi=72 scratch_offset=56 scratch_slots=4 parm=16/);
    if (kind === 'transaction') verifyTransaction(current);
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
