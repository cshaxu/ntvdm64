import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, requirePrivateDesktop, isRuntimeSlot, runtimePackageUsers, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, ProcessPackageRoot, LogRoot, LogPrefix, FullDeadlines, Fixture, Kind } =
    fixtureOptions(['Observer', 'PackageRoot', 'ProcessPackageRoot', 'LogRoot', 'LogPrefix'], ['FullDeadlines', 'Fixture', 'Kind']);
assert.match(LogPrefix, /^[a-z0-9-]+$/i, 'Invalid prefix');
assert(FullDeadlines === undefined || ['0', '1'].includes(FullDeadlines), 'FullDeadlines must be 0 or 1');
const nativeFull = FullDeadlines === '1';
const observer = fs.realpathSync(Observer);
const source = fs.realpathSync(ProcessPackageRoot);
const launch = packageBinaryRoot(fs.realpathSync(PackageRoot));
const fixture = fs.realpathSync(Fixture ?? path.join(repo, 'build/.ninja/fixtures-x64/NOIOLIFE.exe'));
const prefix = buildOwnedPath(path.join(LogRoot, LogPrefix));
const sourceBinary = packageBinaryRoot(source);
for (const name of ['run16.exe', 'ntcon.exe', 'ntsrv.exe', 'ntvdm.exe', 'ntvwm.exe']) {
    const file = path.join(sourceBinary, name);
    if (sourceBinary === launch) fs.accessSync(file, fs.constants.R_OK);
    else assert.equal(hashFile(file), hashFile(path.join(launch, name)), 'Candidate mismatch: ' + name);
}
requirePrivateDesktop(observer, prefix + '-environment.txt');
const rows = [];
async function verify(stage, binary) {
    assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
    assert(!Kind || ['dos', 'native'].includes(Kind));
    for (const kind of Kind ? [Kind] : ['dos', 'native']) {
        const full = kind === 'dos' || nativeFull;
        for (const fault of full ? ['worker', 'frontend'] : ['frontend']) {
            const report = prefix + '-' + kind + '-' + fault + '.txt';
            const assertions = report + '.assertions.txt';
            assert(!fs.existsSync(report) && !fs.existsSync(assertions), 'Require fresh evidence');
            assert.equal(runtimePackageUsers(observer, stage), '', 'Existing stage user; no test ownership');
            const env = { ...process.env, ...privateDesktop, MVDM_LIFETIME_RESULT: assertions,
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

if (isRuntimeSlot(source) && fs.lstatSync(path.join(source, '.ntvdm64-test-stage.json')).isFile()) {
    await verify(source, sourceBinary);
} else {
    await withPhysicalRuntimeStage(source, observer, verify, { retireOwnedUsers: true });
}
writeJson(prefix + '-results.json', { nativeFull, fixtureSha256: hashFile(fixture), rows });
