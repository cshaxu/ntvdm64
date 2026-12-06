import assert from 'node:assert/strict';
import { spawn, spawnSync } from 'node:child_process';
import { randomUUID } from 'node:crypto';
import { once } from 'node:events';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { assertNoConflictingPackageBroker, readPackageIdentity, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const workerCases = ['ntvwm-execution', 'ntvwm-public-startup', 'frontend-root-parent', 'admitted-vdm',
    'frontend-io-fault', 'worker-console-exit'];
const waits = new Set(['reply', 'connect', 'disconnect', 'loss', 'bootstrap'].map(name => 'rpc-wait-' + name));
const workerOverrides = new Set(['admitted-vdm', 'frontend-io-fault', 'worker-console-exit']);
const frontendFixtures = new Set(['startup-rejections', 'native-io-error', 'frontend-instances']);
const brokerCases = ['bootstrap', ...frontendFixtures, 'native-worker-failure', 'native-completed-worker-loss',
    'workerless-park', 'worker-loss-park'];
const cases = {
    client: 'frontend-request-client-test.exe',
    'monitor-rpc': 'monitor-rpc-test.exe',
    'native-command': 'basesrv-service-reservation-test.exe',
    'native-registry': 'basesrv-service-reservation-test.exe',
    ...Object.fromEntries([...workerCases, ...waits].map(name => [name, 'base-client-rpc-first-test.exe'])),
    ...Object.fromEntries(brokerCases.map(name => [name, 'broker-frontend-bootstrap-test.exe']))
};
const siblings = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe', 'WOW32.DLL',
    'VDMREDIR.DLL', 'NTVDMD.DLL', 'nthook32.dll', 'nthook64.dll'];
const args = process.argv.slice(2);
const { Observer, PackageRoot, ReportPrefix, Cases, Fixture } = fixtureOptions(['Observer', 'PackageRoot', 'ReportPrefix', 'Cases'], ['Fixture'], args);
const selected = Cases.toLowerCase().split(',');
assert(selected.every(name => Object.hasOwn(cases, name)) && selected.length === new Set(selected).size, 'Invalid RPC cases');
assert(!Fixture || selected.every(name => waits.has(name)), 'Fixture override is for RPC wait cases only');
const fixture = Fixture && fs.realpathSync(Fixture);
const observer = fs.realpathSync(Observer);
const binary = fs.realpathSync(PackageRoot);
const root = path.dirname(binary);
assert.equal(path.basename(binary).toLowerCase(), 'system32', 'Supply the test package System32 directory');
const parentPath = path.relative(fs.realpathSync(path.join(repo, 'build')), root);
assert((parentPath && !path.isAbsolute(parentPath) && parentPath.split(path.sep)[0] !== '..') ||
    (/^O:\\tmp\\n[0-9a-f]{3}$/i.test(root) && fs.lstatSync(path.join(root, '.ntvdm64-test-stage.json')).isFile()),
    'Require a repository build package or an owned physical stage');
const manifest = JSON.parse(fs.readFileSync(path.join(root, 'product-system32-manifest.json'), 'utf8').replace(/^\uFEFF/, ''));
assert.equal(new Set(manifest.map(row => row.PackageId)).size, 1, 'Require one package identity');
const prefix = buildOwnedPath(ReportPrefix);
requirePrivateDesktop(observer, prefix + '-environment.txt');

function packageUsers(directory) {
    const result = spawnSync(observer, ['--package-users', directory], { windowsHide: true, encoding: 'utf8', timeout: 10000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Package user observation failed');
    return result.stdout.trim();
}

async function casePackage(name, image) {
    if (!workerOverrides.has(name) && !frontendFixtures.has(name) && !waits.has(name)) return binary;
    const targetRoot = prefix + '-' + name + '-package';
    fs.mkdirSync(targetRoot);
    const target = path.join(targetRoot, 'system32');
    fs.mkdirSync(target);
    const files = [...new Set([image, ...siblings])];
    for (const file of files) {
        const source = fixture && waits.has(name) && file === image ? fixture : path.join(binary, file);
        const output = path.join(target, file);
        fs.copyFileSync(source, output, fs.constants.COPYFILE_EXCL);
        assert.equal(hashFile(output), hashFile(source), 'Test package copy differs: ' + file);
    }
    const tool = path.join(repo, 'build/.ninja/build-tools/ntvdm-package-id.exe');
    const stamp = await runOwned(tool, [randomUUID(), ...files.map(file => path.join(target, file))], {
        stdout: path.join(targetRoot, 'stamp.txt'), timeout: 15000
    });
    assert.equal(stamp.exit, 0, 'Fixture identity stamping failed');
    if (workerOverrides.has(name)) fs.copyFileSync(path.join(target, image), path.join(target, 'ntvdm.exe'));
    return target;
}

const rows = [];
for (const name of selected) {
    const report = prefix + '-' + name + '.txt';
    assert(!fs.existsSync(report), 'Require fresh evidence: ' + report);
    const directory = await casePackage(name, cases[name]);
    const image = path.join(directory, cases[name]);
    const broker = path.join(directory, 'ntsrv.exe');
    const packageRoot = path.dirname(directory);
    const identity = readPackageIdentity(broker);
    assert(identity && readPackageIdentity(image) === identity, 'Fixture and broker identities differ');
    assertNoConflictingPackageBroker(observer, broker);
    assert.equal(packageUsers(packageRoot), '', 'Existing package user; no test ownership');

    let service;
    let serviceExit;
    const env = { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' };
    try {
        if (workerCases.includes(name) || waits.has(name)) {
            service = spawn(broker, [], { windowsHide: true, stdio: 'ignore' });
            serviceExit = once(service, 'exit', { signal: AbortSignal.timeout(65000) });
            serviceExit.catch(() => {});
            await once(service, 'spawn');
            // Allow service startup. The fixture must independently authenticate Connect.
            await delay(200);
        }
        const wait = waits.has(name) ? name.slice('rpc-wait-'.length) : undefined;
        const mode = wait ? ['--rpc-wait', wait] : name === 'native-registry' ? ['--native-worker'] :
            (['client', 'bootstrap', 'monitor-rpc'].includes(name) ? [] : ['--' + name]);
        const result = await runOwned(observer, [image, directory, report, ...mode, '--observation-timeout-ms', '45000'], {
            timeout: 55000, env, stdout: report + '.observer.txt'
        });
        assert.equal(result.exit, 0, 'Observer failed: ' + name);
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Fixture did not exit zero: ' + name);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        if (wait) assert(screen.includes('PASS RPC wait contract: ' + wait), 'Missing wait witness: ' + wait);
        else assert.match(screen, /PASS/i, 'Missing fixture witness: ' + name);
        rows.push({ name, exit: result.exit, imageSha256: hashFile(image) });
        console.log('PASS ' + name + ' actual fixture exit zero and assertion output');
    } finally {
        if (service?.pid) {
            if (service.exitCode === null && service.signalCode === null) service.kill();
            await serviceExit;
        }
        const end = Date.now() + 12000;
        while (packageUsers(packageRoot)) {
            assert(Date.now() < end, 'Package processes still active: ' + name);
            await delay(250);
        }
    }
}
writeJson(prefix + '-results.json', rows);
