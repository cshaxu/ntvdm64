import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, NativeProbe, GuestProbe, LogRoot } =
    fixtureOptions(['Observer', 'PackageRoot', 'NativeProbe', 'GuestProbe', 'LogRoot']);
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const inputs = [[NativeProbe, 'GEOMH.EXE'], [GuestProbe, 'GRID.COM']].map(([source, name]) => {
    const file = fs.realpathSync(source);
    const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), file);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Authored probe must be built under repository build');
    const copy = path.join(out, name);
    fs.copyFileSync(file, copy, fs.constants.COPYFILE_EXCL);
    return { copy, sha256: hashFile(copy) };
});
const results = [];
const failures = [];
for (const rows of [22, 25, 28, 43, 50]) {
    try {
        const result = await verify(rows);
        results.push(result);
        assert(result.passed, 'Real geometry handoff failed at ' + rows + ' rows');
        console.log('PASS real geometry handoff at ' + rows + ' rows');
    } catch (error) {
        if (!results.some(row => row.rows === rows)) results.push({ rows, passed: false, error: error.message });
        failures.push(error);
    }
}
writeJson(path.join(out, 'result.json'), { cases: results, inputs });
if (failures.length) throw new AggregateError(failures, 'Text geometry handoff verification failed');

async function verify(rows) {
    return withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
        const evidence = path.join(out, String(rows));
        fs.mkdirSync(evidence);
        saveRuntimeManifest(root, path.join(evidence, 'runtime-manifest.json'));
        const fixtures = path.join(root, 'tests');
        for (const { copy, sha256 } of inputs) assert.equal(hashFile(path.join(fixtures, path.basename(copy))), sha256);
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'),
            MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_INITIAL_GEOMETRY: '80,25', MVDM_OBSERVER_BUFFER_COLUMNS: '200' });
        const report = path.join(evidence, 'observer.txt');
        const native = path.join(evidence, 'fixture.txt');
        const run16 = path.join(bin, 'run16.exe');
        const receipt = await runOwned(observer, [run16, root, report, '--observation-timeout-ms', '60000',
            path.join(fixtures, 'GEOMH.EXE'), run16, String(rows), native], { cwd: root, env, timeout: 65000,
            stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
        const observed = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        const fixture = fs.readFileSync(native, 'utf8').trim().split(/\r?\n/);
        const cycles = fixture.filter(line => line.startsWith('AFTER cycle=')).length;
        const grids = [0, 1, 2].every(cycle => fixture.some(line =>
            line.startsWith('GRID cycle=' + cycle + ' size=80x' + rows + ' old-row-retained=')));
        const children = fixture.filter(line => /^CHILD .*result=0$/.test(line)).length;
        const failure = fixture.find(line => line.startsWith('FAIL '));
        const launcherExit = observed.find(line => line.startsWith('exit='))?.slice(5);
        const record = 'PASS rows=' + rows + ' cycles=3 real-DOS-MEM=yes real-native-child=yes logical-grid=yes';
        const passed = receipt.exit === 0 && observed.includes('result=exited') && launcherExit === '0x00000000' &&
            !failure && grids && cycles === 3 && children === 9 && fixture.includes(record) &&
            screen.includes('S13-GUEST-GRID-PASS') && !screen.includes('S13-GUEST-GRID-FAIL') &&
            screen.includes('NATIVE-CHAIN-CONTINUED') && screen.includes('bytes total conventional memory');
        return { rows, passed, launcherExit, cycles, children, failure, fixture };
    }, { testFiles: inputs.map(row => row.copy), freshPackageIdentity: true, retireOwnedUsers: true });
}
