import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, requirePrivateDesktop, runtimePackageUsers, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { Observer, PackageRoot, ProcessPackageRoot, LogRoot, LogPrefix, FullDeadlines, Fixture } =
    fixtureOptions(['Observer', 'PackageRoot', 'ProcessPackageRoot', 'LogRoot', 'LogPrefix'], ['FullDeadlines', 'Fixture']);
assert.match(LogPrefix, /^[a-z0-9-]+$/i, 'Invalid prefix');
assert(FullDeadlines === undefined || ['0', '1'].includes(FullDeadlines), 'FullDeadlines must be 0 or 1');
const full = FullDeadlines === '1';
const observer = fs.realpathSync(Observer);
const source = fs.realpathSync(ProcessPackageRoot);
const launch = packageBinaryRoot(fs.realpathSync(PackageRoot));
const fixture = fs.realpathSync(Fixture ?? path.join(repo, 'build/.ninja/fixtures-x64/NOIOLIFE.exe'));
const prefix = buildOwnedPath(path.join(LogRoot, LogPrefix));
const sourceBinary = packageBinaryRoot(source);
for (const name of ['run16.exe', 'ntcon.exe', 'ntsrv.exe', 'ntvdm.exe', 'ntvwm.exe']) {
    assert.equal(hashFile(path.join(sourceBinary, name)), hashFile(path.join(launch, name)), 'Candidate mismatch: ' + name);
}
requirePrivateDesktop(observer, prefix + '-environment.txt');
const rows = [];
async function verify(stage, binary) {
    assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
    for (const kind of ['dos', 'native']) {
        for (const fault of full ? ['worker', 'frontend'] : ['frontend']) {
            const report = prefix + '-' + kind + '-' + fault + '.txt';
            const assertions = report + '.assertions.txt';
            assert(!fs.existsSync(report) && !fs.existsSync(assertions), 'Require fresh evidence');
            assert.equal(runtimePackageUsers(observer, stage), '', 'Existing stage user; no test ownership');
            const env = { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_LIFETIME_RESULT: assertions,
                MVDM_RETIREMENT_OBSERVER: observer, MVDM_RETIREMENT_REPORT: report };
            delete env.MVDM_OBSERVER_OWN_JOB;
            const result = await runOwned(fixture, ['--broker-retirement', kind, fault, full ? '1' : '0'], {
                cwd: stage, timeout: 85000, env, stdout: report + '.observer.txt', stderr: report + '.observer.err'
            });
            assert.equal(result.exit, 0, 'Retirement fixture failed: ' + assertions);
            const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(lines.includes('result=exited') && lines.includes('exit=0x0000042b'), 'Wrong direct receipt: ' + report);
            const facts = fs.readFileSync(assertions, 'utf8').trim().split(/\r?\n/);
            const worker = kind === 'dos' ? 'ntvdm.exe' : 'ntvwm.exe';
            const broker = full ? 'naturally-exited' : 'fixture-cleanup';
            assert(facts.includes('observer-exit=0 fault-exit=91') &&
                facts.includes('PASS broker retirement worker=' + worker + ' fault=' + fault + ' broker=' + broker),
            'Missing retirement receipt: ' + assertions);
            assert.equal(runtimePackageUsers(observer, stage), '', 'Owned retirement processes remain');
            rows.push({ kind, fault, broker, receipt: 1067, facts });
            console.log('PASS ' + kind + ' ' + fault + ' fault: direct receipt 1067, worker and frontend retired');
        }
    }
}

if (/^O:\\tmp\\n[0-9a-f]{3}$/i.test(source) && fs.lstatSync(path.join(source, '.ntvdm64-test-stage.json')).isFile()) {
    await verify(source, sourceBinary);
} else {
    await withPhysicalRuntimeStage(source, observer, verify, { freshPackageIdentity: true, retireOwnedUsers: true });
}
writeJson(prefix + '-results.json', { full, fixtureSha256: hashFile(fixture), rows });
