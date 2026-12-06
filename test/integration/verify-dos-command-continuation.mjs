import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, Case = 'all', FixtureRoot, GuiProbe } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['Case', 'FixtureRoot', 'GuiProbe']);
const cases = ['dos-batch', 'native-batch', 'native-gui'];
assert(Case === 'all' || cases.includes(Case), 'Unknown COMMAND continuation case');
const root = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(root, 'environment.txt'));
const cache = path.resolve(repo, FixtureRoot ?? 'build/.ninja/fixtures-x86/guest-probes/command');
if (!FixtureRoot && Case !== 'native-gui') {
    const built = await buildFixture(['x86', 'guest-command'], { stdout: path.join(root, 'build.log') });
    assert.equal(built.exit, 0, 'COMMAND guest fixtures failed to build');
}

const markers = ['S38_EXEC_CHILD_TAIL_OK', 'S2-DOS-EXIT-7-RETAINED', 'S38_FAIL_EXEC_CHILD_TAIL',
    'S2-DOS-EXIT-99-RETAINED', 'bytes total conventional memory', 'S2-DOS-AFTER-NONZERO'];
const results = [];
for (const name of Case === 'all' ? cases : [Case]) {
    const evidence = path.join(root, name);
    fs.mkdirSync(evidence);
    const gui = name === 'native-gui';
    const interactive = name !== 'dos-batch';
    const inputs = gui ? [path.join(evidence, 'GGUI.EXE')] :
        ['S2EXIT7.COM', name === 'native-batch' ? 'S2NN.BAT' : 'S2NZ.BAT'].map(file => path.join(cache, file));
    if (gui) fs.copyFileSync(path.resolve(repo, GuiProbe ??
        'build/.ninja/msvc-x86-release/worker/native-gui-startup-probe.exe'), inputs[0], fs.constants.COPYFILE_EXCL);
    const identities = inputs.map(file => ({ file, sha256: hashFile(file) }));
    writeJson(path.join(evidence, 'inputs.json'), identities);
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        saveRuntimeManifest(stage, path.join(evidence, 'stage-manifest.json'));
        const tests = path.join(stage, 'tests');
        for (const { file, sha256 } of identities) assert.equal(hashFile(path.join(tests, path.basename(file))), sha256);
        const report = path.join(evidence, 'observer.txt');
        const guiMarker = path.join(tests, 'S9GUI.OK');
        const cwd = gui ? tests : stage;
        const args = [path.join(binary, 'run16.exe'), cwd, report, path.join(binary, 'COMMAND.COM'),
            '--observation-timeout-ms', gui ? '20000' : '40000'];
        if (gui) args.push('--observe-console-input-text', 'ggui.exe --mark ' + guiMarker + '\rmem\rexit\r',
            '--observe-console-line-delay-ms', '1600');
        else if (interactive) args.push('--observe-console-input-text', 'tests\\S2NN.BAT\rexit\r');
        else args.push('/c', 'tests\\S2NZ.BAT');

        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: (gui ? tests + ';' : '') + binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
        const result = await runOwned(observer, args, { cwd, env, timeout: gui ? 30000 : 50000,
            stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
        writeJson(path.join(evidence, 'observer-process.json'), { ...result, args });
        const receipt = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const exit = interactive ? 1 : 0;
        assert(result.exit === 0 && receipt.includes('result=exited') && receipt.includes('exit=0x0000000' + exit),
            'Wrong COMMAND completion for ' + name);
        if (interactive) assert(receipt.includes('scripted-console-input=delivered'), 'COMMAND input was not delivered');
        const screen = fs.readFileSync(report + (gui ? '.line-02' : '') + '.console.txt', 'utf8');
        if (gui) {
            assert(screen.includes('bytes total conventional memory'), 'Missing MEM after native GUI');
            assert.equal(fs.readFileSync(guiMarker, 'utf8'), 'S9-GUI-TARGET-EXECUTED');
            fs.copyFileSync(guiMarker, path.join(evidence, 'S9GUI.OK'));
        } else {
            let next = 0;
            for (const marker of markers) {
                const index = screen.indexOf(marker, next);
                assert(index >= 0, 'Missing or out-of-order guest output: ' + marker);
                next = index + marker.length;
            }
            assert(!screen.includes('S2-DOS-NONZERO-FAILED'), 'COMMAND errorlevel assertion failed');
        }
        results.push({ name, exit, witness: gui ? 'S9-GUI-TARGET-EXECUTED, then MEM' : markers,
            workerSha256: hashFile(path.join(binary, 'ntvdm.exe')) });
        console.log('PASS ' + name);
    }, { freshPackageIdentity: true, testFiles: inputs, retireOwnedUsers: true });
}
writeJson(path.join(root, 'result.json'), results);
