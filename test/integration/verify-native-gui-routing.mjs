import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const options = fixtureOptions(['Observer', 'PackageRoot', 'ReportPrefix'], ['LaunchRoot', 'MonitorRpc', 'FullDeadlines']);
const observer = fs.realpathSync(options.Observer);
const owner = fs.realpathSync(options.PackageRoot);
const prefix = buildOwnedPath(options.ReportPrefix);
assert(options.FullDeadlines === undefined || ['0', '1'].includes(options.FullDeadlines), 'FullDeadlines must be 0 or 1');
const full = options.FullDeadlines === '1';
const physical = /^O:\\tmp\\n[0-9a-f]{3}$/i.test(owner) &&
    fs.lstatSync(path.join(owner, '.ntvdm64-test-stage.json')).isFile();
requirePrivateDesktop(observer, prefix + '-environment.txt');

function checkedObserver(args) {
    const result = spawnSync(observer, args, { windowsHide: true, encoding: 'utf8', timeout: 15000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Package observation failed: ' + args[0]);
    return result.stdout.trim();
}

async function run(stage, binary, launch = stage) {
    const launchedBinary = packageBinaryRoot(launch);
    const probe = path.join(launchedBinary, 'native-gui-startup-probe.exe');
    const launcher = path.join(launchedBinary, 'run16.exe');
    assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
    const launchRoots = [...new Set([stage, launch])];
    const hasUsers = () => launchRoots.some(root => checkedObserver(['--package-users', root]));
    assert(!hasUsers(), 'Existing test package user');
    const rows = [];
    async function observe(name, image, args, expected, markers = []) {
        const report = prefix + '-' + name + '.txt';
        assert(!fs.existsSync(report), 'Require fresh evidence');
        try {
            const result = await runOwned(observer, [image, launch, report, ...args, '--observation-timeout-ms', '35000'], {
                timeout: 45000, stdout: report + '.observer.txt',
                env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' }
            });
            assert.equal(result.exit, 0, 'Observer failed: ' + name);
            const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(lines.includes('result=exited') && lines.includes('exit=0x' + expected), 'Wrong fixture completion: ' + name);
            const screen = fs.readFileSync(report + '.console.txt', 'utf8');
            for (const marker of markers) assert(screen.includes(marker), 'Missing GUI witness: ' + marker);
            rows.push({ name, expectedExit: expected, markers });
            console.log('PASS GUI ' + name + ' ' + expected);
        } finally {
            if (/^O:\\tmp\\n[0-9a-f]{3}$/i.test(stage) && checkedObserver(['--package-users', stage])) {
                checkedObserver(['--retire-package-users', stage]);
            }
            const deadline = Date.now() + 12000;
            while (hasUsers()) {
                assert(Date.now() < deadline, 'Owned GUI package process remains');
                await delay(250);
            }
        }
    }
    await observe('startup', launcher, [probe], '00000000');
    await observe('wait', launcher, ['--wait', probe], '00000025');
    await observe('gui-fresh-text', launcher, ['--wait', probe, '--spawn-text'], '00000025');
    await observe('carrier-residency', probe, [full ? '--survival-full' : '--survival'], '00000000',
        ['PASS GUI-SURVIVAL-EXIT-37', 'PASS GUI-RESIDENCY-' + (full ? 'True' : 'False')]);
    if (options.MonitorRpc) console.log('PASS GUI management remains read-only; service fixture owns rejection proof');
    const command = '"' + launcher + '" --wait "' + probe + '" & echo S9-GUI-TEXT-RESUMED & exit /b 19';
    await observe('text-gui-text', launcher, ['cmd', '/d', '/c', command], '00000013', ['S9-GUI-TEXT-RESUMED']);
    writeJson(prefix + '-results.json', { full, probeSha256: hashFile(probe), rows });
}

if (physical || options.LaunchRoot) {
    if (!physical) {
        const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), owner);
        assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Launch alias requires a build-owned package');
    }
    const binary = packageBinaryRoot(owner);
    const launch = options.LaunchRoot ? fs.realpathSync(options.LaunchRoot) : owner;
    if (options.LaunchRoot) {
        const alias = packageBinaryRoot(launch);
        for (const name of ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'native-gui-startup-probe.exe']) {
            assert.equal(hashFile(path.join(alias, name)), hashFile(path.join(binary, name)), 'Launch alias differs: ' + name);
        }
    }
    await run(owner, binary, launch);
} else {
    await withPhysicalRuntimeStage(owner, observer, run, { freshPackageIdentity: true, retireOwnedUsers: true });
}
