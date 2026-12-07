import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson }
    from '../../observation/fixture-process.mjs';

const { BuildRoot, Architecture = 'x86' } = fixtureOptions(['BuildRoot'], ['Architecture']);
assert(['x86', 'x64'].includes(Architecture), 'Expected x86 or x64');
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const inputs = ['src/mvdm-host/wow32/wuclip.c', 'src/compat/wow_clipboard_epoch.c',
    'test/adapter-mvdm-host-out/wow/wow_clipboard_epoch_fixture.c'];
const receipt = {
    inputs: Object.fromEntries(inputs.map(file => [file, hashFile(path.join(repo, file)).toLowerCase()])),
    scope: 'Actual callers and epoch adapter with a controlled native boundary',
    architecture: Architecture
};
try {
    const compiled = await buildFixture([Architecture, 'clipboard-epoch'], {
        stdout: path.join(out, 'compile.log'), stderr: path.join(out, 'compile.stderr')
    });
    receipt.compile_exit = compiled.exit;
    assert.equal(compiled.exit, 0, 'Clipboard epoch fixture build failed');
    const result = path.join(out, 'result.txt');
    const tested = await runOwned(path.join(repo, 'build/.ninja/fixtures-' + Architecture, 'clipboard-epoch.exe'),
        [], { stdout: result, stderr: path.join(out, 'result.stderr'), timeout: 30000 });
    receipt.test_exit = tested.exit;
    receipt.result = fs.readFileSync(result, 'utf8').trim();
    assert.equal(tested.exit, 0, 'Clipboard epoch fixture failed');
    assert.match(receipt.result, /failures=0 clears=6/, 'Missing fixture assertion receipt');
    console.log(receipt.result);
} finally {
    writeJson(path.join(out, 'receipt.json'), receipt);
}
