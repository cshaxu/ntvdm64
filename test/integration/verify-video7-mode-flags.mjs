import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { RuntimeRoot, ObserverPath, OutputRoot, AllModes = 'default' } =
    fixtureOptions(['RuntimeRoot', 'ObserverPath', 'OutputRoot'], ['AllModes']);
assert(['default', 'all', 'both'].includes(AllModes), 'Choose default, all, or both');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(ObserverPath);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const build = await buildFixture(['x86', 'guest-profiles'], { stdout: path.join(out, 'build.log') });
assert.equal(build.exit, 0, 'Video7 probe build failed');
const results = [];
for (const mode of AllModes === 'both' ? ['default', 'all'] : [AllModes]) {
    const evidence = path.join(out, mode);
    fs.mkdirSync(evidence);
    const input = path.join(evidence, 'V7FLAGS.COM');
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/profiles', 'VIDEO7-' + mode + '.COM'), input);
    await withPhysicalRuntimeStage(RuntimeRoot, observer, async (root, binary) => {
        const probe = path.join(root, 'tests/V7FLAGS.COM');
        const probeSha256 = hashFile(probe);
        assert.equal(hashFile(input), probeSha256);
        saveRuntimeManifest(root, path.join(evidence, 'manifest.json'));
        const report = path.join(evidence, 'observer.txt');
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
        const args = [path.join(binary, 'run16.exe'), root, report, '--wait', path.join(binary, 'COMMAND.COM'),
            '/c', probe, '--observation-timeout-ms', '90000'];
        const result = await runOwned(observer, args, { cwd: root, env, timeout: 100000,
            stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
        writeJson(path.join(evidence, 'process.json'), { ...result, args });
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'),
            'Wrong direct exit for Video7 ' + mode);
        const text = fs.readFileSync(report + '.console.txt', 'utf8');
        const modes = mode === 'all' ? 32 : 2;
        const witness = 'VIDEO7_MODE_FLAGS_PASS modes=' + modes + ' preserve=1 clear=1 invalid=2';
        assert(text.includes(witness) && !text.includes('VIDEO7_MODE_FLAGS_FAIL'), 'Video7 BIOS mode flags failed');
        results.push({ mode, modes, witness, observerExitCode: result.exit, workerSha256: hashFile(path.join(binary, 'ntvdm.exe')), probeSha256 });
        console.log(witness);
    }, { freshPackageIdentity: true, testFiles: [input], retireOwnedUsers: true });
}
writeJson(path.join(out, 'result.json'), results);
