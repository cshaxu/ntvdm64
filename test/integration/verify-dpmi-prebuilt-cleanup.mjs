import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { taskCleanupInputs, verifyTaskCleanupStage, verifyTaskCleanup } from './dpmi/task-cleanup.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, BuildRoot, PrebuiltRoot, Observer } = fixtureOptions(['PackageRoot', 'BuildRoot', 'Observer'], ['PrebuiltRoot']);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
if (!PrebuiltRoot) {
    const built = await buildFixture(['x86', 'guest-memory-transition'], { stdout: path.join(out, 'build.txt') });
    assert.equal(built.exit, 0, 'DPMI cleanup probe build failed');
}
const inputs = fs.realpathSync(path.resolve(repo, PrebuiltRoot ?? 'build/.ninja/fixtures-x86/guest-probes/memory-transition'));
const files = taskCleanupInputs(inputs, out, PrebuiltRoot ? 'D36T.COM' : undefined);
await withPhysicalRuntimeStage(PackageRoot, observer, async (runtime, binary) => {
    saveRuntimeManifest(runtime, path.join(out, 'manifest.json'));
    const report = path.join(out, 'guest.txt');
    verifyTaskCleanupStage(runtime, files);
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        ...ownedDesktop,
        MVDM_OBSERVER_MILESTONE_INPUT: '1', MVDM_OBSERVER_SHORT_HISTORY: '1' });
    const result = await runOwned(observer, [path.join(binary, 'run16.exe'), runtime, report, path.join(binary, 'COMMAND.COM'),
        '/c', path.join(runtime, 'tests/S6PROBE.COM'), '--observation-timeout-ms', '25000'], {
        cwd: runtime, env, timeout: 35000, stdout: report + '.stdout', stderr: report + '.stderr'
    });
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'));
    const text = fs.readFileSync(report + '.console.txt', 'utf8');
    writeJson(path.join(out, 'result.json'), { passed: true, exit: 0, ...verifyTaskCleanup(text) });
}, { testFiles: files.map(file => file.copy), retireOwnedUsers: true });
console.log('PASS DPMI allocation, task exit and capacity restoration');
