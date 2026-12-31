import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../support/fixture-process.mjs';

export async function verifyMatrix({X86, X64, LogRoot, SkipUnitDirect = '1'}) {
    const signal = AbortSignal.timeout(900000);
    assert(/^[01]$/.test(SkipUnitDirect));
    const trees = { x86: fs.realpathSync(X86), x64: fs.realpathSync(X64) };
    function record() {
        const logs = freshEvidence('LogRoot', ['--log-root', LogRoot]);
        writeJson(path.join(logs, 'processes.json'), receipts);
    }
    const receipts = [];

    async function run(label, image, args) {
        const capture = {};
        const result = await runOwned(image, args, {
            cwd: path.dirname(image), capture, timeout: 60000, signal
        });
        receipts.push({ label, image, args, ...result, ...capture });
        if (result.exit !== 0) record();
        assert.equal(result.exit, 0, label + ' failed; see ' + LogRoot);
        if (import.meta.main) process.stdout.write(capture.stdout);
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
    if (import.meta.main && process.env.NTVDM_UNIT_REPORT !== 'stdout') record();
}

if (import.meta.main) {
    const { X86, X64, LogRoot, SkipUnitDirect = '0' } =
        fixtureOptions(['X86', 'X64', 'LogRoot'], ['SkipUnitDirect']);
    await verifyMatrix({X86, X64, LogRoot, SkipUnitDirect});
    console.log('PASS shared matrix: machine access, ' + (SkipUnitDirect === '1' ? 'two cross-bitness' : 'four') +
        ' direct pairs, four helper/staging pairs, two rejections, low-address exhaustion');
}
