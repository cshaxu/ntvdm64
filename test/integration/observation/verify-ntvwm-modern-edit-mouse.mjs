import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, buildOwnedPath, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { BuildRoot, ReportPath, Observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe') } =
    fixtureOptions(['BuildRoot', 'ReportPath'], ['Observer']);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const requested = path.resolve(ReportPath);
const logParent = fs.realpathSync(path.dirname(requested));
const packageLogs = ['O:\\winnt\\logs', 'O:\\winnt\\logs2'];
const report = packageLogs.includes(logParent.toLowerCase()) &&
    logParent.toLowerCase() === path.dirname(requested).toLowerCase() ? requested : buildOwnedPath(requested);
assert(!fs.existsSync(report), 'Use a fresh report path');
const build = await buildFixture(['x64', 'ntvwm-modern-edit-mouse'], { stdout: path.join(out, 'build.log') });
assert.equal(build.exit, 0, 'Modern Edit input fixture build failed');
const fixture = path.join(repo, 'build/.ninja/fixtures-x64/ntvwm-modern-edit-mouse.exe');
const observation = path.join(out, 'observer.txt');
const result = await runOwned(fs.realpathSync(Observer), [fixture, path.dirname(fixture), observation, report,
    '--observation-timeout-ms', '20000'], {
    stdout: path.join(out, 'run.stdout'), stderr: path.join(out, 'run.stderr'), timeout: 30000,
    env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1',
        MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' }
});
writeJson(path.join(out, 'run.json'), result);
const status = fs.readFileSync(observation, 'utf8').split(/\r?\n/);
assert(result.exit === 0 && status.includes('result=exited') && status.includes('exit=0x00000000'),
    'Modern Edit input fixture failed');
const receipt = fs.readFileSync(report, 'utf8');
for (const marker of ['NATIVE-MOUSE-RECORD ignored by VT Edit', 'EDIT-VT-MOUSE exit=0', 'New File']) {
    assert(receipt.includes(marker), 'Missing guest mouse witness: ' + marker);
}
console.log(receipt.trimEnd().split(/\r?\n/).slice(-2).join('\n'));
