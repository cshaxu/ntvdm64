import { checkedPath, workRoot } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import { stagePackage, parkPackage, withCaseDirectory } from './stage-package.mjs';
import { withObserverController } from './test-input-event.mjs';
import { capturedTool, spawnSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { cmdLine, desktopReport, hashBytes, hashFile, ownedTimes, repo, runOwned } from '../../support/fixture-process.mjs';
import { packageComponents as components, readPackageManifest } from '../../support/package-manifest.mjs';

export function packageBinaryRoot(root) {
    const system = path.join(root, 'system32');
    if (!fs.existsSync(path.join(system, 'run16.exe'))) return root;
    assert(!components.some(name => fs.existsSync(path.join(root, name))), 'Mixed product binary layout');
    return system;
}

export function verifiedPackageManifest(root, inspect) {
    const system = packageBinaryRoot(root);
    const manifest = readPackageManifest(path.join(root, 'product-system32-manifest.json'));
    assert.equal(manifest.length, components.length);
    return components.map(name => {
        const row = manifest.find(item => item.Name.toLowerCase() === name.toLowerCase());
        assert(row, 'Missing package component: ' + name);
        const image = path.join(system, name);
        assert(!fs.lstatSync(image).isSymbolicLink(), 'Redirected package image: ' + name);
        const bytes = fs.readFileSync(image);
        const sha256 = hashBytes(bytes);
        assert.equal(sha256, row.Sha256.toUpperCase(), 'Package component hash mismatch: ' + name);
        inspect?.(name.toLowerCase(), bytes, row.Machine);
        return { name: row.Name, machine: row.Machine, sha256 };
    });
}

export function stageSystem32(inputs, log, { prepared = false } = {}) {
    const args = Object.entries(inputs).filter(([, value]) => value !== undefined && value !== '')
        .flatMap(([name, value]) => ['-' + name, value]);
    const script = path.join(repo, prepared ? 'build/.ninja/build-tools/stage-system32.cmd' : 'test/integration/setup/stage-system32.cmd');
    return runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(script, args)], {
        stdout: log, windowsVerbatimArguments: true, timeout: 120000
    });
}

// Account only for synchronous observer calls, never the guest's lifetime.
const costs = process.env.NTVDM_TRACE_ENTRY === 'images' && new Map();
if (costs) {
    const loadedMs = Math.round(performance.now());
    process.once('exit', () => {
        if (costs.size) console.log('stage-cost ' + JSON.stringify(Object.fromEntries(costs)));
        if (desktopReport && process.argv[1]) {
            const { user, system } = process.cpuUsage();
            console.log('runner-cost ' + JSON.stringify({ script: path.basename(process.argv[1]), loadedMs,
                elapsedMs: Math.round(performance.now()), cpuMs: Math.round((user + system) / 1000), ...ownedTimes }));
        }
    });
}

function observeStage(observer, args, timeout = 10000) {
    const start = costs && performance.now();
    const result = spawnSync(observer, args, { ...capturedTool, encoding: 'utf8', timeout });
    if (costs) {
        const [count, ms] = costs.get(args[0]) ?? [0, 0];
        costs.set(args[0], [count + 1, ms + Math.round(performance.now() - start)]);
    }
    if (result.error) throw result.error;
    return result;
}

export function assertNoConflictingPackageBroker(observer, broker, id = process.pid, requireEmpty = false, slotRoot) {
    const bin = path.dirname(broker);
    const root = path.basename(bin).toLowerCase() === 'system32' ? path.dirname(bin) : bin;
    if (fs.existsSync(path.join(root, runtimeStageMarker))) inspectPhysicalRuntimeStage(root, slotRoot);
    else if (root !== process.env.NTVDM_TEST_BATCH_ROOT) verifiedPackageManifest(root);
    assert(Number.isInteger(id) && id > 0 && id <= 0xffffffff);
    const result = observeStage(observer, ['--require-free-instance', String(id), ...(requireEmpty ? [root] : [])]);
    assert.equal(result.status, 0, 'Occupied instance or stage: ' + id + ' ' + result.stdout);
}

export function invokeRuntimeCmd(script, args, timeout = 120000) {
    const result = spawnSync(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, script), args)], {
        cwd: repo, windowsVerbatimArguments: true, encoding: 'utf8', timeout
    });
    if (result.error) throw result.error;
    return result;
}

export function isRuntimeSlot(root, slotRoot) {
    const base = slotRoot ? checkedPath(slotRoot, { buildOnly: true }) : workRoot;
    return path.isAbsolute(root) && /^[0-9a-f]$/i.test(path.relative(base, root));
}

const runtimeStageMarker = '.ntvdm64-test-stage.json';

export function stagePhysicalRuntime(packageRoot, options = {}) {
    const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');
    return stagePackage(packageRoot, options, (root, source) => {
        assertNoStageUsers(root, observer);
        if (!source || !fs.existsSync(path.join(root, runtimeStageMarker))) return false;
        verifyRuntimeStage({ root, source, slotRoot: options.slotRoot });
        return true;
    });
}

function stageMarker(root, slotRoot) {
    assert(isRuntimeSlot(root, slotRoot), 'Refuse to remove a non-stage path');
    assert(fs.realpathSync(root).toLowerCase() === root.toLowerCase(), 'Linked runtime stage');
    return JSON.parse(fs.readFileSync(path.join(root, runtimeStageMarker), 'utf8'));
}

function verifyRuntimeStage({ root, source, slotRoot }, marker = stageMarker(root, slotRoot)) {
    assert(marker.schema === 1 && marker.source === source && Array.isArray(marker.binaries) && marker.binaries.length,
        'Runtime stage owner mismatch');
    const binary = packageBinaryRoot(root);
    for (const row of marker.binaries) {
        assert(['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe'].includes(row.name.toLowerCase()),
            'Unexpected runtime stage binary');
        const file = path.join(binary, row.name);
        assert.equal(hashFile(file), row.sha256.toUpperCase(), 'Test stage binary identity changed');
    }
}

export function inspectPhysicalRuntimeStage(root, slotRoot) {
    const physical = fs.realpathSync(root);
    const marker = stageMarker(physical, slotRoot);
    const stage = { root: physical, source: marker.source, slotRoot };
    verifyRuntimeStage(stage, marker);
    return stage;
}

function queryUsers(observer, mode, root) {
    const observed = observeStage(observer, [mode, root]);
    assert.equal(observed.status, 0, 'Package user observation failed');
    return observed.stdout.trim();
}

export function runtimePackageUsers(observer, root) {
    return queryUsers(observer, '--package-users', root);
}

export function runtimeWorkerPid(observer, stage) {
    const workers = runtimePackageUsers(observer, stage).split(/\r?\n/).filter(line => /\\ntvdm\.exe$/i.test(line));
    assert(workers.length <= 1, 'Ambiguous guest worker in private stage');
    return workers[0]?.split('\t')[0];
}

function stopVerifiedStageUsers(root, observer, checkInstance = false) {
    const args = ['--retire-package-users', root, '--verify-empty'];
    if (checkInstance) args.push(String(process.pid));
    const retirement = observeStage(observer, args, 25000);
    assert.equal(retirement.status, 0, 'Owned runtime retirement failed: ' + root);
    return retirement.stdout.trim();
}

function assertNoStageUsers(root, observer) {
    assert.equal(runtimePackageUsers(observer, root), '', 'Test stage still has running processes');
}

export function removePhysicalRuntimeStage(stage, observer) {
    releaseRuntimeStage(stage, root => runtimePackageUsers(observer, root), true);
}

export function releaseRuntimeStage(stage, users, remove) {
    verifyRuntimeStage(stage);
    assert.equal(users(stage.root), '', 'Test stage still has running processes');
    parkPackage(stage.root, remove);
}

export function retirePhysicalRuntimeUsers(stage, observer, checkInstance = false) {
    verifyRuntimeStage(stage);
    return stopVerifiedStageUsers(stage.root, observer, checkInstance);
}

// Caller must use a private observer job and never modify the product directory.
// A long source path still needs one physical short stage for DOS.
export async function withReadOnlyRuntime(packageRoot, observer, run) {
    const root = fs.realpathSync(packageRoot);
    if (!isRuntimeSlot(root))
        return withPhysicalRuntimeStage(root, observer, run);
    const binary = packageBinaryRoot(root);
    assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
    const result = await run(root, binary);
    assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
    return result;
}

export function withRetirementBatch(stage, observer, run, instance = process.pid) {
    if (!stage.shared) verifyRuntimeStage(stage);
    const query = stage.shared || packageBinaryRoot(stage.root) !== stage.root ? 'D' : 'd';
    let previous;
    const trace = send => async label => {
        if (!process.env.NTVDM_TRACE_ENTRY) return;
        // Case Job counters include exited processes as well as active observers.
        const [cpu, processes] = (await send('T', /^\d+ \d+$/)).split(' ').map(Number);
        const now = performance.now();
        if (previous) console.log('case-cost', label, 'starts', processes - previous.processes,
            'cpu ms', cpu - previous.cpu, 'wall ms', Math.round(now - previous.now));
        previous = { now, cpu, processes };
    };
    const claim = stage.shared && !process.env.NTVDM_TEST_JOB?.startsWith(process.pid + ':');
    const args = ['--retirement-batch', String(instance), stage.root];
    if (claim) args.push(String(process.pid));
    return withObserverController(observer, args, (send, receipt) => {
        if (claim) process.env.NTVDM_TEST_JOB = process.pid + ':' + receipt.split(' ')[0];
        return run((checkInstance = false) => {
            if (!stage.shared) verifyRuntimeStage(stage);
            return send(checkInstance ? 'I' : 'R', 'empty', 25000);
        }, () => send('E', 'empty', 25000), async (role = 'frontend') => {
            if (role === 'frontend') return send('F', /^\d+$/);
            assert(role==='worker'||role==='interactive');
            const end = performance.now() + 500;
            for (;;) {
                const pid = await send(role==="interactive"?"Q":query, /^\d+$/, 10000);
                if (pid !== '0' || performance.now() >= end) return pid;
                await delay(50);
            }
        }, trace(send));
    }, undefined, 10000, claim ? /^[1-9]\d* ready$/ : 'ready');
}

function claimTestJob(observer) {
    if (process.env.NTVDM_TEST_JOB?.startsWith(process.pid + ':')) return;
    const result = observeStage(observer, ['--claim-test-job', String(process.pid)]);
    assert.equal(result.status, 0, 'Test job claim failed: ' + result.stderr);
    const handle = result.stdout.trim();
    assert.match(handle, /^[1-9]\d*$/);
    process.env.NTVDM_TEST_JOB = process.pid + ':' + handle;
}

export async function withPhysicalRuntimeStage(packageRoot, observer, run, options = {}) {
    const root = process.env.NTVDM_TEST_BATCH_ROOT;
    if (root) {
        assert.equal(fs.realpathSync(packageRoot), root, 'Wrong batch package');
        const binary = path.join(root, 'system32');
        return withCaseDirectory(root, options, dir =>
            withRetirementBatch({root, shared:true}, observer, async (retire, empty, frontend, trace) => {
                try {
                    return await run(dir, binary, options.serialRetirement ? retire : undefined, empty, frontend, trace);
                } finally {
                    await (options.retireOwnedUsers ? retire() : empty());
                }
            }, options.instance));
    }
    claimTestJob(observer);
    const stage = stagePhysicalRuntime(packageRoot, options);
    const binary = packageBinaryRoot(stage.root);
    const liveUsers = () => runtimePackageUsers(observer, stage.root);
    let owned = false, retiredInBatch = false;
    try {
        // One observer checks admission and retirement even for a single
        // launch. Each command still takes a fresh process snapshot.
        if (options?.retireOwnedUsers || options?.serialRetirement) {
            return await withRetirementBatch(stage, observer, async (retire, requireEmpty, frontendPid, trace) => {
                owned = true;
                const result = await run(stage.root, binary, options.serialRetirement ? retire : undefined, requireEmpty, frontendPid, trace);
                if (options.retireOwnedUsers) {
                    await retire();
                    retiredInBatch = true;
                }
                return result;
            }, options.instance);
        }
        assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'), process.pid, true, stage.slotRoot);
        owned = true;
        return await run(stage.root, binary);
    } finally {
        verifyRuntimeStage(stage);
        if (!retiredInBatch && owned && options?.retireOwnedUsers) {
            const retired = stopVerifiedStageUsers(stage.root, observer);
            if (retired) console.log('Retired owned runtime processes:\n' + retired);
        } else if (!retiredInBatch) {
            const deadline = Date.now() + 5000;
            let remaining = liveUsers();
            while (remaining) {
                if (Date.now() >= deadline) throw new Error('Owned stage job did not retire; stage preserved at ' + stage.root);
                await delay(100);
                remaining = liveUsers();
            }
        }
        parkPackage(stage.root, options?.removeOnExit);
    }
}

export function saveRuntimeManifest(root, output) {
    const rows = verifiedPackageManifest(root);
    fs.copyFileSync(path.join(root, 'product-system32-manifest.json'), output, fs.constants.COPYFILE_EXCL);
    return rows;
}

export function reuseDesktopPreflight(mask) {
    if (!desktopReport) return false;
    const result = desktopReport;
    const required = Number(result.match(/\brequired=(\d+)/)?.[1]);
    if ((required & mask) !== mask) return false;
    assert.match(result, /^private-desktop=1 error=0\r?$/m);
    assert.match(result, /^missing=0 result=ready\r?$/m);
    return true;
}

export function requirePrivateDesktop(observer) {
    if (reuseDesktopPreflight(1)) return;
    const result = observeStage(observer, ['--environment-check', '1', '-']);
    if (result.status === 42) throw new Error('ENVIRONMENT_BLOCKED [private-desktop]: ' + result.stdout);
    assert.equal(result.status, 0, 'Private desktop environment check failed: ' + result.stderr + result.stdout);
}
