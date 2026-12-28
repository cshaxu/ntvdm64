import assert from 'node:assert/strict';
import { spawn, observerJob } from '../support/integration-process.mjs';
import { rpcFixtureCases as cases } from './ntsrv/service-fixture-cases.mjs';
import { once } from 'node:events';
import fs from 'node:fs';
import path from 'node:path';
import { withObserverController } from './observation/test-input-event.mjs';
import { buildOwnedPath, fixtureOptions, hashFile, runOwned, writeJson } from '../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, requirePrivateDesktop, verifiedPackageManifest }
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
const env = { ...process.env, ...observerJob };
delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
// The observer matches every image below root, including all three private
// variants. Each serial case leaves the entire stage empty for the next.
// Each call disconnects and joins its threads. Loss ends the shared
// service. Bootstrap cancellation still runs in a fresh process.
const waits = ['reply', 'connect', 'disconnect', 'loss'].map(kind => 'rpc-wait-' + kind);
for (const name of waits) assert.equal(cases[name], 'base-client-rpc-first-test.exe');
async function runCase(send, name, fixture) {
    const batch = name === waits[0] ? waits : [name];
    const started = performance.now();
    const report = prefix + '-' + name + '.txt';
    assert(!fs.existsSync(report), 'Require fresh evidence: ' + report);
    const directory = casePackage(name, fixture);
    const image = path.join(directory, fixture);
    const broker = path.join(directory, 'ntsrv.exe');

    let service;
    let serviceExit;
    try {
        if (fixture === 'base-client-rpc-first-test.exe') {
            service = spawn(broker, ['--id=' + process.pid], { stdio: [0, 'ignore', 'ignore'] });
            serviceExit = once(service, 'exit', { signal: AbortSignal.timeout(65000) });
            serviceExit.catch(() => {});
            await once(service, 'spawn');
        }
        const wait = name.startsWith('rpc-wait-') && name.slice('rpc-wait-'.length);
        const mode = wait ? ['--rpc-wait', ...batch.map(item => item.slice('rpc-wait-'.length))] :
            (['bootstrap', 'monitor-rpc'].includes(name) ? [] : ['--' + name]);
        if (service) mode.push('--id=' + process.pid);
        const result = await runOwned(observer, [image, directory, report, ...mode, '--observation-timeout-ms', '45000'], {
            timeout: 55000, env, stdout: report + '.observer.txt'
        });
        assert.equal(result.exit, 0, 'Observer failed: ' + name);
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Fixture did not exit zero: ' + name);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        const timings = [...screen.matchAll(/PASS RPC wait contract: (\w+) (\d+) ms/g)];
        if (wait) assert.deepEqual(timings.map(match => 'rpc-wait-' + match[1]), batch);
        else if (name === 'worker-loss-park') {
            assert(screen.includes('PASS workerless root remains parked beyond the removed expiry'));
            assert(screen.includes('PASS live worker and subsequent worker loss preserve parked frontend without an expiry'));
        } else assert.match(screen, /PASS/i, 'Missing fixture witness: ' + name);
        const imageSha256 = hashFile(image);
        for (const [index, item] of batch.entries()) {
            rows.push({ name: item, exit: result.exit, imageSha256, observerStarts: Number(!index),
                externalServiceStarts: Number(!index && !!service), elapsedMs: wait ? Number(timings[index][2]) : 0 });
            console.log('PASS ' + item + ' actual fixture exit zero and assertion output');
        }
    } finally {
        if (service?.pid) {
            if (service.exitCode === null && service.signalCode === null) service.kill();
            await serviceExit;
        }
        // Wait for natural exit only, including children of the private variants.
        await send('W', 'empty', 15000).catch(cause => {
            throw new Error('Package exit observation failed: ' + name, { cause });
        });
    }
    const group = rows.slice(-batch.length);
    group[0].elapsedMs += Math.round(performance.now() - started) - group.reduce((sum, row) => sum + row.elapsedMs, 0);
}
await withObserverController(observer, ['--retirement-batch', String(process.pid), root], async send => {
    for (const [name, fixture] of Object.entries(cases))
        if (!waits.includes(name) || name === waits[0]) await runCase(send, name, fixture);
}, undefined, 10000);
writeJson(prefix + '-results.json', rows);
