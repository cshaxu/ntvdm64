import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, BuildRoot, FixtureRoot, TraceHandoff = '0' } =
    fixtureOptions(['Observer', 'PackageRoot', 'BuildRoot'], ['FixtureRoot', 'TraceHandoff']);
assert(/^[01]$/.test(TraceHandoff), 'Expected --trace-handoff 0 or 1');
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
if (!FixtureRoot) {
    const build = await buildFixture(['x86', 'native-guest-output'], { stdout: path.join(out, 'build.log') });
    assert.equal(build.exit, 0, 'Native output fixture build failed');
}
const cache = FixtureRoot ?? path.join(repo, 'build/.ninja/fixtures-x86');
const inputs = ['EXE', 'BAT'].map(extension => {
    const name = 'CG.' + extension;
    const file = path.join(out, name);
    fs.copyFileSync(path.join(cache, 'native-guest-output.' + extension.toLowerCase()), file, fs.constants.COPYFILE_EXCL);
    return { name, file, sha256: hashFile(file) };
});
await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
    const tests = path.join(binary, 'tests');
    saveRuntimeManifest(root, path.join(out, 'manifest.json'));
    for (const input of inputs) assert.equal(hashFile(path.join(tests, input.name)), input.sha256);
    writeJson(path.join(out, 'probe-inputs.json'), inputs);
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
        !/^(MVDM_OBSERVER_|PATH$|MVDM_S34_TRACE_PATH$)/i.test(key)));
    Object.assign(env, { PATH: [binary, path.join(process.env.SystemRoot, 'System32'), process.env.SystemRoot].join(';'),
        ...ownedDesktop });
    if (TraceHandoff === '1') env.MVDM_S34_TRACE_PATH = path.join(out, 'handoff.txt');
    const report = path.join(out, 'observer.txt');
    try {
        const result = await runOwned(observer, [path.join(binary, 'run16.exe'), binary, report, '--observation-timeout-ms',
            '60000', path.join(tests, 'CG.EXE'), path.join(out, 'native.txt')], {
            cwd: binary, env, timeout: 75000, stdout: report + '.stdout', stderr: report + '.stderr'
        });
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000025'),
            'Native/guest completion failed');
        const text = fs.readFileSync(report + '.console.txt', 'utf8').replace(/^\[\d+\] /gm, '').replace(/\s/g, '');
        // The original console buffer can be restored when DOS returns. The native fixture
        // samples the active console after writing and before releasing the DOS child.
        const snapshots = fs.readFileSync(path.join(out, 'native.txt'), 'utf8');
        const before = /native-screen phase=before-native-during error=0\r?\n([\s\S]*?)^native-screen /m.exec(snapshots);
        const during = /native-screen phase=after-native-during error=0\r?\n([\s\S]*?)^native-screen /m.exec(snapshots);
        assert(before && during && !before[1].includes('NATIVE-DURING-DOS') &&
            /^\[\d+\] NATIVE-DURING-DOS\r?$/m.test(during[1]), 'Missing real output before the DOS child was released');
        const markers = ['NATIVE-BASE', 'DOS-INTERVAL', 'DOS-RESUMED', 'NATIVE-AFTER-DOS',
            'PASSREAL-GUEST-CONCURRENTresult=0'];
        for (const marker of markers) assert(text.includes(marker), 'Missing visible output: ' + marker);
        writeJson(path.join(out, 'result.json'), { passed: true, nativeExit: 37, dosExit: 0, duringDos: true, markers });
    } finally {
        for (const name of ['CGREADY', 'CGDONE']) {
            const file = path.join(tests, name);
            if (fs.existsSync(file)) fs.copyFileSync(file, path.join(out, name), fs.constants.COPYFILE_EXCL);
        }
    }
}, { testInBinary: true, testFiles: inputs.map(input => input.file), retireOwnedUsers: true });
console.log('PASS native output during a real DOS COMMAND batch, DOS exit 0 and native exit 37');
