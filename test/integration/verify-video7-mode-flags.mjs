import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { RuntimeRoot, ObserverPath, OutputRoot, AllModes = 'default' } =
    fixtureOptions(['RuntimeRoot', 'ObserverPath', 'OutputRoot'], ['AllModes']);
assert(['default', 'all', 'both'].includes(AllModes), 'Choose default, all, or both');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(ObserverPath);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const build = await buildFixture(['x86', 'guest-profiles'], { stdout: path.join(out, 'build.log') });
assert.equal(build.exit, 0, 'Video7 probe build failed');
const results = [];
const modes = AllModes === 'both' ? ['default', 'all'] : [AllModes];
const files = modes.map((mode, i) => {
    const input = path.join(out, 'V7' + i + '.COM');
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/profiles', 'VIDEO7-' + mode + '.COM'), input);
    return input;
});
// INT 10h mode 3 clears the screen. Save the first result and replay it after
// the second mode sweep; both independent COM exits and both witnesses matter.
const batch = path.join(out, 'VIDEO7.BAT');
if (modes.length > 1) {
    fs.writeFileSync(batch, ['@echo off', 'tests\\V70.COM >tests\\V70.OUT', 'if errorlevel 1 goto failed',
        'tests\\V71.COM', 'if errorlevel 1 goto failed', 'type tests\\V70.OUT', 'goto end',
        ':failed', 'echo VIDEO7_MODE_FLAGS_FAIL', ':end', ''].join('\r\n'), 'ascii');
    files.push(batch);
}
await withPhysicalRuntimeStage(RuntimeRoot, observer, async (root, binary) => {
    for (const file of files) assert.equal(hashFile(file), hashFile(path.join(root, 'tests', path.basename(file))));
    saveRuntimeManifest(root, path.join(out, 'manifest.json'));
    const report = path.join(out, 'observer.txt');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        ...ownedDesktop });
    const args = [path.join(binary, 'run16.exe'), root, report, '--wait', path.join(binary, 'COMMAND.COM'),
        '/c', path.join(root, 'tests', path.basename(files.at(-1))), '--observation-timeout-ms', '90000'];
    const result = await runOwned(observer, args, { cwd: root, env, timeout: 100000,
        stdout: path.join(out, 'observer.stdout'), stderr: path.join(out, 'observer.stderr') });
    writeJson(path.join(out, 'process.json'), { ...result, args });
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'),
        'Wrong direct exit for Video7');
    const text = fs.readFileSync(report + '.console.txt', 'utf8');
    for (const [i, mode] of modes.entries()) {
        const count = mode === 'all' ? 32 : 2;
        const witness = 'VIDEO7_MODE_FLAGS_PASS modes=' + count + ' preserve=1 clear=1 invalid=2';
        assert(text.includes(witness) && !text.includes('VIDEO7_MODE_FLAGS_FAIL'), 'Video7 BIOS mode flags failed');
        results.push({ mode, modes: count, witness, observerExitCode: result.exit,
            workerSha256: hashFile(path.join(binary, 'ntvdm.exe')), probeSha256: hashFile(files[i]) });
        console.log(witness);
    }
}, { testFiles: files, retireOwnedUsers: true });
writeJson(path.join(out, 'result.json'), results);
