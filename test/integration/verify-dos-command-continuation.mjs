import { observerJob, ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, retirePhysicalRuntimeUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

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
// /c must terminate directly. Both interactive continuations share one
// COMMAND and each uses its own completed command's screen as evidence.
const runs = (Case === 'all' ? ['dos-batch', 'interactive'] : [Case]).map(name => {
    const evidence = path.join(root, name);
    fs.mkdirSync(evidence);
    const gui = name === 'native-gui' || name === 'interactive';
    const interactive = name !== 'dos-batch';
    const inputs = name === 'native-gui' ? [] :
        ['S2EXIT7.COM', interactive ? 'S2NN.BAT' : 'S2NZ.BAT'].map(file => path.join(cache, file));
    if (gui) {
        const image = path.join(evidence, 'GGUI.EXE');
        fs.copyFileSync(path.resolve(repo, GuiProbe ??
            'build/.ninja/msvc-x86-release/worker/native-gui-startup-probe.exe'), image, fs.constants.COPYFILE_EXCL);
        inputs.push(image);
    }
    const identities = inputs.map(file => ({ file, sha256: hashFile(file) }));
    writeJson(path.join(evidence, 'inputs.json'), identities);
    return { name, evidence, interactive, gui, identities };
});

const testFiles = [...new Set(runs.flatMap(run => run.identities.map(item => item.file)))];
await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
    for (const { name, evidence, interactive, gui, identities } of runs) {
        if (name === 'interactive') retirePhysicalRuntimeUsers({ root: stage, source: fs.realpathSync(PackageRoot) }, observer);
        saveRuntimeManifest(stage, path.join(evidence, 'stage-manifest.json'));
        const tests = path.join(stage, 'tests');
        for (const { file, sha256 } of identities) assert.equal(hashFile(path.join(tests, path.basename(file))), sha256);
        const report = path.join(evidence, 'observer.txt');
        const guiMarker = path.join(stage, 'S9GUI.OK');
        const args = [path.join(binary, 'run16.exe'), stage, report, path.join(binary, 'COMMAND.COM'),
            '--observation-timeout-ms', name === 'native-gui' ? '20000' : '40000'];
        if (interactive) {
            // COMMAND starts in the isolated stage, with the probes on PATH.
            const commands = gui ? ['ggui.exe --mark S9GUI.OK', 'mem'] : [];
            if (name !== 'native-gui') commands.push(gui ? 'S2NN.BAT' : 'tests\\S2NN.BAT');
            args.push('--observe-console-input-text', [...commands, 'exit', ''].join('\r'));
        } else args.push('/c', 'tests\\S2NZ.BAT');

        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: (gui ? tests + ';' : '') + binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...(gui ? ownedDesktop : observerJob), MVDM_OBSERVER_MILESTONE_INPUT: '1',
            MVDM_OBSERVER_SHORT_HISTORY: '1' });
        const result = await runOwned(observer, args, { cwd: stage, env, timeout: name === 'native-gui' ? 30000 : 50000,
            stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
        writeJson(path.join(evidence, 'observer-process.json'), { ...result, args });
        const receipt = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const exit = interactive ? 1 : 0;
        assert(result.exit === 0 && receipt.includes('result=exited') && receipt.includes('exit=0x0000000' + exit),
            'Wrong COMMAND completion for ' + name);
        if (interactive) assert(receipt.includes('scripted-console-input=delivered'), 'COMMAND input was not delivered');
        const snapshot = suffix => fs.readFileSync(report + suffix + '.console.txt', 'utf8');
        const workerSha256 = hashFile(path.join(binary, 'ntvdm.exe'));
        if (gui) {
            assert(snapshot('.line-02').includes('bytes total conventional memory'), 'Missing MEM after native GUI');
            assert.equal(fs.readFileSync(guiMarker, 'utf8'), 'S9-GUI-TARGET-EXECUTED');
            fs.copyFileSync(guiMarker, path.join(evidence, 'S9GUI.OK'));
            results.push({ name: 'native-gui', exit, witness: 'S9-GUI-TARGET-EXECUTED, then MEM', workerSha256 });
        }
        if (name !== 'native-gui') {
            const screen = snapshot('');
            let next = 0;
            for (const marker of markers) {
                const index = screen.indexOf(marker, next);
                assert(index >= 0, 'Missing or out-of-order guest output: ' + marker);
                next = index + marker.length;
            }
            assert(!screen.includes('S2-DOS-NONZERO-FAILED'), 'COMMAND errorlevel assertion failed');
            results.push({ name: interactive ? 'native-batch' : 'dos-batch', exit, witness: markers, workerSha256 });
        }
        console.log('PASS ' + name);
    }
}, { testFiles, retireOwnedUsers: true });
writeJson(path.join(root, 'result.json'), results);
