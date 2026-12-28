import assert from 'node:assert/strict';
import { spawn, ownedDesktop } from '../support/integration-process.mjs';
import { rpcFixtureCases as cases } from './ntsrv/service-fixture-cases.mjs';
import { once } from 'node:events';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, hashFile, runOwned, writeJson } from '../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, requirePrivateDesktop, runtimePackageUsers, verifiedPackageManifest }
    from './observation/runtime-package.mjs';

const { Observer, PackageRoot, ReportPrefix } = fixtureOptions(['Observer', 'PackageRoot', 'ReportPrefix'], []);
const observer = fs.realpathSync(Observer);
const binary = fs.realpathSync(PackageRoot);
assert.equal(path.basename(binary).toLowerCase(), 'system32');
const { root } = inspectPhysicalRuntimeStage(path.dirname(binary));
const manifest = verifiedPackageManifest(root);
const prefix = buildOwnedPath(ReportPrefix);
requirePrivateDesktop(observer, prefix + '-environment.txt');

// Substitute only in owned child packages. The enclosing stage lease
// reclaims the three immutable variants after the last observer exits.
const replacements = {
    'admitted-vdm': 'ntvdm', 'frontend-io-fault': 'ntvdm', 'worker-console-exit': 'ntvdm',
    'startup-rejections': 'ntcon', 'native-io-error': 'ntvwm', 'frontend-instances': 'ntvwm'
};
const packages = new Map();
function casePackage(name, image) {
    const role = replacements[name];
    if (!role) return binary;
    if (packages.has(role)) return packages.get(role);
    const sub = path.join(root, 'r-' + role);
    const target = path.join(sub, 'system32');
    fs.mkdirSync(sub);
    fs.mkdirSync(target);
    for (const file of [image, ...manifest.map(item => item.name)]) {
        const source = path.join(binary, file.toLowerCase() === role + '.exe' ? image : file);
        const output = path.join(target, file);
        fs.copyFileSync(source, output, fs.constants.COPYFILE_EXCL);
        assert.equal(hashFile(output), hashFile(source), 'Test package copy differs: ' + file);
    }
    packages.set(role, target);
    return target;
}

const rows = [];
const inspected = new Set();
for (const [name, fixture] of Object.entries(cases)) {
    const started = performance.now();
    const report = prefix + '-' + name + '.txt';
    assert(!fs.existsSync(report), 'Require fresh evidence: ' + report);
    const directory = casePackage(name, fixture);
    const image = path.join(directory, fixture);
    const broker = path.join(directory, 'ntsrv.exe');
    const packageRoot = path.dirname(directory);
    // The prior run proves quiescence before releasing this private stage.
    if (!inspected.has(packageRoot)) {
        assert.equal(runtimePackageUsers(observer, packageRoot), '', 'Existing package user; no test ownership');
        inspected.add(packageRoot);
    }

    let service;
    let serviceExit;
    const env = { ...process.env, ...ownedDesktop };
    try {
        if (fixture === 'base-client-rpc-first-test.exe') {
            service = spawn(broker, ['--id=' + process.pid], { stdio: 'ignore' });
            serviceExit = once(service, 'exit', { signal: AbortSignal.timeout(65000) });
            serviceExit.catch(() => {});
            await once(service, 'spawn');
        }
        const wait = name.startsWith('rpc-wait-') && name.slice('rpc-wait-'.length);
        const mode = wait ? ['--rpc-wait', wait] :
            (['bootstrap', 'monitor-rpc'].includes(name) ? [] : ['--' + name]);
        if (service) mode.push('--id=' + process.pid);
        const result = await runOwned(observer, [image, directory, report, ...mode, '--observation-timeout-ms', '45000'], {
            timeout: 55000, env, stdout: report + '.observer.txt'
        });
        assert.equal(result.exit, 0, 'Observer failed: ' + name);
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Fixture did not exit zero: ' + name);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        if (wait) assert(screen.includes('PASS RPC wait contract: ' + wait), 'Missing wait witness: ' + wait);
        else if (name === 'worker-loss-park') {
            assert(screen.includes('PASS workerless root remains parked beyond the removed expiry'));
            assert(screen.includes('PASS live worker and subsequent worker loss preserve parked frontend without an expiry'));
        } else assert.match(screen, /PASS/i, 'Missing fixture witness: ' + name);
        rows.push({ name, exit: result.exit, imageSha256: hashFile(image), observerStarts: 1, externalServiceStarts: Number(!!service) });
        console.log('PASS ' + name + ' actual fixture exit zero and assertion output');
    } finally {
        if (service?.pid) {
            if (service.exitCode === null && service.signalCode === null) service.kill();
            await serviceExit;
        }
        const end = Date.now() + 12000;
        while (runtimePackageUsers(observer, packageRoot)) {
            assert(Date.now() < end, 'Package processes still active: ' + name);
            await delay(250);
        }
    }
    rows.at(-1).elapsedMs = Math.round(performance.now() - started);
}
writeJson(prefix + '-results.json', rows);
