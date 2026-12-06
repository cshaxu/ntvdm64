import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, BuildRoot, PrebuiltRoot, Observer } = fixtureOptions(['PackageRoot', 'BuildRoot', 'Observer'], ['PrebuiltRoot']);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
if (!PrebuiltRoot) {
    const built = await buildFixture(['x86', 'guest-memory-transition'], { stdout: path.join(out, 'build.txt') });
    assert.equal(built.exit, 0, 'DPMI cleanup probe build failed');
}
const inputs = fs.realpathSync(path.resolve(repo, PrebuiltRoot ?? 'build/.ninja/fixtures-x86/guest-probes/memory-transition'));
const files = [
    [PrebuiltRoot ? 'D36T.COM' : 'task-cleanup.COM', 'S6PROBE.COM', 'E7C6398A4CE40639E6491B44B0FE47CD733A2E9CCFB24EBC155FCF060A9FE7A1'],
    ['D36N.COM', 'D36N.COM', '9A1574AD8A537D901C6A0C390682D2F60872BD678D6893013B1F934DD2AD4DAD'],
    ['D36L.COM', 'D36L.COM', '698DA97B3C254472F4C74CA17258FCED21AE04FC66657B66D9CBD0A131E2C5BD']
].map(([source, name, sha256]) => {
    const file = path.join(inputs, source);
    const copy = path.join(out, name);
    assert.equal(hashFile(file), sha256, 'DPMI probe identity mismatch: ' + source);
    fs.copyFileSync(file, copy, fs.constants.COPYFILE_EXCL);
    assert.equal(hashFile(copy), sha256);
    return { name, file, copy, sha256 };
});
writeJson(path.join(out, 'probe-inputs.json'), files);
await withPhysicalRuntimeStage(PackageRoot, observer, async (runtime, binary) => {
    saveRuntimeManifest(runtime, path.join(out, 'manifest.json'));
    const report = path.join(out, 'guest.txt');
    for (const { name, sha256 } of files) assert.equal(hashFile(path.join(runtime, 'tests', name)), sha256);
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1',
        MVDM_OBSERVER_MILESTONE_INPUT: '1', MVDM_OBSERVER_SHORT_HISTORY: '1' });
    const result = await runOwned(observer, [path.join(binary, 'run16.exe'), runtime, report, path.join(binary, 'COMMAND.COM'),
        '/c', path.join(runtime, 'tests/S6PROBE.COM'), '--observation-timeout-ms', '25000'], {
        cwd: runtime, env, timeout: 35000, stdout: report + '.stdout', stderr: report + '.stderr'
    });
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'));
    const text = fs.readFileSync(report + '.console.txt', 'utf8');
    assert.match(text, /S36_DPMI_ALLOC_REALLOC_DATA_FREE_OK/);
    const liveOnExit = [...text.matchAll(/S36_DPMI_EXIT_WITH_LIVE_ALLOCATION/g)].length;
    assert.equal(liveOnExit, 4);
    assert.match(text, /S36_DPMI_TASK_EXIT_CAPACITY_RESTORED_OK/);
    assert.doesNotMatch(text, /S36_DPMI_(TASK_EXIT_)?FAIL/);
    writeJson(path.join(out, 'result.json'), { passed: true, exit: 0, liveOnExit, capacityRestored: true });
}, { freshPackageIdentity: true, testFiles: files.map(file => file.copy), retireOwnedUsers: true });
console.log('PASS DPMI allocation, task exit and capacity restoration');
