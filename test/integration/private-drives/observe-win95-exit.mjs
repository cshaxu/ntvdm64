// Run the unchanged private-drive scenario and sample only its pinned worker.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { pinTestProcess } from '../observation/pinned-test-process.mjs';
import { buildPagedSnapshot, capturePagedSnapshot, bindPagedMap } from '../observation/read-ccpu-paged.mjs';
import { inspectPhysicalRuntimeStage, packageBinaryRoot, runtimeWorkerPid } from '../observation/runtime-package.mjs';

const { PackageRoot, Map: linkMap, OutputRoot, FatDriver } = fixtureOptions(['PackageRoot', 'Map', 'OutputRoot'], ['FatDriver']);
await withEvidence('private-exit', OutputRoot, async out => {
    const map = bindPagedMap(PackageRoot, linkMap);
    const helper = await buildPagedSnapshot(path.join(out, 'snapshot-build.log'));
    const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');
    const run = path.join(out, 'win95');
    const inputs = path.join(run, 'matrix/386-dosonly0.inputs.json');
    let done = false, pin;
    const pending = runOwned(process.execPath, ['test/integration/private-drives/run-win95.mjs',
        '--package-root', PackageRoot, '--w9xfat', '1', '--output-root', run, ...(FatDriver ? ['--fat-driver', FatDriver] : [])],
        { stdout: path.join(out, 'launch.log'), stderr: path.join(out, 'launch.err'), timeout: 480000 })
        .finally(() => { done = true; });
    try {
        while (!done && !pin) {
            await delay(500);
            if (done || !fs.existsSync(inputs)) continue;
            const { stage } = JSON.parse(fs.readFileSync(inputs, 'utf8'));
            const { root, source } = inspectPhysicalRuntimeStage(stage);
            assert.equal(path.resolve(source).toLowerCase(), path.join(run, 'package').toLowerCase());
            const pid = runtimeWorkerPid(observer, root);
            if (pid) pin = await pinTestProcess(observer, pid, path.join(packageBinaryRoot(root), 'ntvdm.exe'),
                path.join(out, 'worker.log'), { watchMs: 95000 });
        }
        // Leave startup and ordinary shutdown untouched. Observe only a prolonged exit.
        const start = performance.now();
        while (!done && pin.alive() && performance.now() - start < 40000) await delay(500);
        for (let seq = 1; !done && pin.alive(); ++seq) {
            const saveRam = seq === 12;
            const result = await capturePagedSnapshot(helper, pin, map, path.join(out, seq + '.json'),
                { freeze: saveRam, saveRam });
            if (result.exit && pin.alive()) throw Error('Worker sample failed: ' + result.exit);
            await delay(750);
        }
    } finally {
        await pin?.close();
        process.exitCode = (await pending).exit;
    }
});
