import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../support/fixture-process.mjs';

const { X86, X64, LogRoot, SkipUnitDirect = '0' } =
    fixtureOptions(['X86', 'X64', 'LogRoot'], ['SkipUnitDirect']);
assert(/^[01]$/.test(SkipUnitDirect));
const trees = { x86: fs.realpathSync(X86), x64: fs.realpathSync(X64) };
const logs = freshEvidence('LogRoot', ['--log-root', LogRoot]);

async function run(label, image, args) {
    const stdout = path.join(logs, label + '.stdout');
    const result = await runOwned(image, args, {
        cwd: path.dirname(image), stdout, stderr: path.join(logs, label + '.stderr'), timeout: 60000
    });
    writeJson(path.join(logs, label + '.process.json'), { image, args, ...result });
    assert.equal(result.exit, 0, label + ' failed; see ' + logs);
    process.stdout.write(fs.readFileSync(stdout, 'utf8'));
}

for (const [from, source] of Object.entries(trees)) {
    await run('image-' + from, path.join(source, 'lib-win32-test-process-image-image-machine.exe'),
        Object.values(trees).map(tree => path.join(tree, 'lib-win32-test-process-image-image-machine.exe')));
    for (const [to, target] of Object.entries(trees)) {
        const pair = from + '-' + to;
        if (from !== to || SkipUnitDirect === '0') await run('direct-' + pair, path.join(source, 'lib-win32-test-process-hook-payload-direct.exe'),
            [path.join(target, 'lib-win32-test-process-hook-payload-direct.exe')]);
        const image = path.join(source, 'lib-win32-test-process-hook-cross-payload.exe');
        const files = [path.join(target, 'lib-win32-test-process-hook-cross-payload.exe'), path.join(target, 'cross-helper.dll')];
        await run('helper-' + pair, image, [...files, from === to ? 'same' : 'helper']);
        if (from !== to) await run('reject-' + pair, image, [...files, 'reject']);
    }
}
const x64Direct = path.join(trees.x64, 'lib-win32-test-process-hook-payload-direct.exe');
await run('low-exhaustion', x64Direct, [x64Direct, '--exhaust-low']);
console.log('PASS shared matrix: machine access, ' + (SkipUnitDirect === '1' ? 'two cross-bitness' : 'four') +
    ' direct pairs, four helper/staging pairs, two rejections, low-address exhaustion');
