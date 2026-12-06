import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, OutputRoot, Only } = fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot'], ['Only']);
const scenarios = [
    { name: 'count', file: 'MCCOUNT.COM', marker: 'CURSOR-COUNT-PASS' },
    { name: 'video', file: 'MCVIDEO.COM', marker: 'CURSOR-VIDEO-PASS' },
    { name: 'text', file: 'MCTEXT.COM', marker: 'CURSOR-TEXT-PASS', text: true },
    { name: 'move', file: 'WMS7.COM', marker: 'WINDOW-MOUSE-PASS', hook: true },
    { name: 'retire', file: 'WMS7.COM', marker: 'WINDOW-MOUSE-PASS', hook: true, retire: true },
    { name: 'burst', file: 'WMS7.COM', marker: 'WINDOW-MOUSE-PASS', hook: true, burst: 1000 },
    { name: 'burst-retire', file: 'WMS7.COM', marker: 'WINDOW-MOUSE-PASS', hook: true, retire: true, burst: 1000 },
    { name: 'latency', file: 'WMS7.COM', marker: 'WINDOW-MOUSE-PASS', hook: true, burst: 200 }
];
const names = Only?.split(',') ?? scenarios.map(row => row.name);
assert(names.length === new Set(names).size && names.every(name => scenarios.some(row => row.name === name)), 'Unknown or repeated mouse case');
const selected = scenarios.filter(row => names.includes(row.name));
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
assert.equal((await buildFixture(['x86', 'guest-api'], { stdout: path.join(out, 'guest-build.log') })).exit, 0);
const hook = path.join(repo, 'build/.ninja/fixtures-x64/mouse-tools/mouse-hook.dll');
if (selected.some(row => row.hook)) {
    assert.equal((await buildFixture(['x64', 'private-mouse-tools'], { stdout: path.join(out, 'hook-build.log') })).exit, 0);
}
const results = [];
for (const row of selected) results.push(await verify(row));
writeJson(path.join(out, 'result.json'), results);

async function verify({ name, file, marker, text, hook: useHook, burst, retire }) {
    const evidence = path.join(out, name);
    fs.mkdirSync(evidence);
    const image = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/api', file);
    const result = await withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
        const cwd = path.join(root, 'tests');
        const program = path.join(cwd, file);
        assert.equal(hashFile(program), hashFile(image));
        saveRuntimeManifest(root, path.join(evidence, 'runtime-manifest.json'));
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
        if (text) Object.assign(env, { MVDM_OBSERVER_WINDOW_INPUT: '1', MVDM_OBSERVER_TEXT_CURSOR: '1' });
        if (useHook) env.MVDM_OBSERVER_MOUSE_HOOK = hook;
        if (burst) env.MVDM_OBSERVER_MOUSE_BURST = String(burst);
        if (retire) env.MVDM_OBSERVER_MOUSE_RETIRE = '1';
        const report = path.join(evidence, 'observer.txt');
        const observed = await runOwned(observer, [path.join(bin, 'run16.exe'), cwd, report,
            '--observation-timeout-ms', '60000', program], { cwd, env, timeout: 65000,
            stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
        const record = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(observed.exit === 0 && record.includes('result=exited') && record.includes('exit=0x00000000'),
            'Guest did not exit normally: ' + name);
        const records = fs.readdirSync(evidence).filter(value => /^observer\.txt.*\.txt$/.test(value))
            .map(value => fs.readFileSync(path.join(evidence, value), 'utf8'));
        assert(records.some(value => value.includes(marker)), 'Missing actual guest marker: ' + name);
        if (burst) {
            const mouse = fs.readFileSync(report + '.mouse-window.txt', 'utf8');
            const fields = mouse.split(/\r?\n/);
            assert(fields.includes('burst-records=' + burst) && fields.includes('input-sink-acknowledged=yes') &&
                mouse.includes('posted=pass') && fs.readFileSync(report + '.console.txt', 'utf8').includes(marker),
                'Mouse pressure case did not reach the actual input sink and guest: ' + name);
        }
        return { name, marker, exit: 0, burst, retiredSource: Boolean(retire), inputSinkAcknowledged: burst ? true : undefined,
            programSha256: hashFile(program), hookSha256: useHook ? hashFile(hook) : undefined };
    }, { testFiles: [image], freshPackageIdentity: true, retireOwnedUsers: true });
    console.log('PASS guest mouse ' + name);
    return result;
}
