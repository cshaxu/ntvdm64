import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { cmdLine, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { packageComponents as components, readPackageManifest } from '../../support/package-manifest.mjs';

export function packageBinaryRoot(root) {
    const system = path.join(root, 'system32');
    if (!fs.existsSync(path.join(system, 'run16.exe'))) return root;
    assert(!components.some(name => fs.existsSync(path.join(root, name))), 'Mixed product binary layout');
    return system;
}

function identityTool(args) {
    const reader = path.join(repo, 'build/.ninja/build-tools/ntvdm-package-id.exe');
    assert(fs.existsSync(reader), 'Build native tools with tools/build/bootstrap.cmd first');
    const result = spawnSync(reader, args, { windowsHide: true, encoding: 'utf8', timeout: 10000 });
    if (result.error) throw result.error;
    return result;
}

export function readPackageIdentity(image) {
    const result = identityTool(['--read', image]);
    if (result.status !== 0) return null;
    const identity = result.stdout.trim();
    assert.match(identity, /^[0-9A-F]{32}$/, 'Invalid package identity reader output');
    return identity;
}

export function verifiedPackageManifest(root) {
    const system = packageBinaryRoot(root);
    const rows = readPackageManifest(path.join(root, 'product-system32-manifest.json')).map(row => {
        const { Name: name, Machine: machine, PackageId: packageId, Sha256: sha256, InputSha256: inputSha256 } = row;
        assert.equal(hashFile(path.join(system, name)), sha256.toUpperCase(), 'Package component hash mismatch: ' + name);
        return { name, machine, packageId, sha256, inputSha256 };
    });
    const parts = rows[0].packageId.split('-');
    const littleEndian = part => part.match(/../g).reverse().join('');
    const expected = [...parts.slice(0, 3).map(littleEndian), ...parts.slice(3)].join('').toUpperCase();
    assert.equal(readPackageIdentity(path.join(system, 'ntsrv.exe')), expected, 'Package manifest identity differs from broker image');
    return rows;
}

export function stageSystem32(inputs, log, { prepared = false } = {}) {
    const args = Object.entries(inputs).filter(([, value]) => value !== undefined && value !== '')
        .flatMap(([name, value]) => ['-' + name, value]);
    const script = path.join(repo, prepared ? 'build/.ninja/build-tools/stage-system32.cmd' : 'test/integration/setup/stage-system32.cmd');
    return runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(script, args)], {
        stdout: log, windowsVerbatimArguments: true, timeout: 120000
    });
}

function packageBrokers(observer) {
    const result = spawnSync(observer, ['--package-brokers'], { windowsHide: true, encoding: 'utf8', timeout: 10000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Broker observation failed');
    return result.stdout.split(/\r?\n/).filter(Boolean).map(line => {
        const row = /^(\d+)\t([^\t]*)$/.exec(line);
        assert(row, 'Invalid broker observation');
        const [, pid, image] = row;
        return {pid, image};
    });
}

export function assertNoConflictingPackageBroker(observer, broker) {
    const ownIdentity = readPackageIdentity(broker);
    assert(ownIdentity, 'Unreadable local broker identity');
    for (const {pid, image} of packageBrokers(observer)) {
        const identity = image ? readPackageIdentity(image) : null;
        // A parallel stage can retire its broker and remove the image between
        // enumeration and inspection. Require independent proof of PID exit.
        if (!identity && image && !fs.existsSync(image) &&
            !packageBrokers(observer).some(current => current.pid === pid)) continue;
        assert(identity && identity !== ownIdentity,
            'Existing live broker ' + pid + ' ' + image + '; no test ownership');
    }
}

export function invokeRuntimeCmd(script, args, timeout = 120000) {
    const result = spawnSync(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, script), args)], {
        cwd: repo, windowsHide: true, windowsVerbatimArguments: true, encoding: 'utf8', timeout
    });
    if (result.error) throw result.error;
    return result;
}

const runtimeStageMarker = '.ntvdm64-test-stage.json';

export function stagePhysicalRuntime(packageRoot, {
    runtimeImages, topLevelNames, freshPackageIdentity, testFiles, testSubdirectory,
    testInBinary, nativePeers, bindTestIdentity, replaceTestFiles
} = {}) {
    const source = fs.realpathSync(packageRoot);
    assert(!runtimeImages || runtimeImages.length, 'At least one runtime image is required');
    const args = ['-PackageRoot', source];
    for (const [option, items] of [
        ['RuntimeImage', runtimeImages], ['Include', topLevelNames], ['TestFile', testFiles], ['NativePeer', nativePeers]
    ]) {
        for (const item of items ?? []) args.push('-' + option, item);
    }
    if (testSubdirectory) args.push('-TestSubdirectory', testSubdirectory);
    if (testInBinary) args.push('-TestInBinary');
    if (freshPackageIdentity) args.push('-FreshPackageIdentity');
    if (bindTestIdentity) args.push('-BindTestIdentity');
    if (replaceTestFiles) args.push('-ReplaceTestFiles');
    const result = invokeRuntimeCmd('build/.ninja/build-tools/stage-runtime.cmd', args);
    const root = result.stdout.trim();
    assert(result.status === 0 && root, 'CMD physical staging failed: ' + result.stderr.trim());
    assert.match(root, /^O:\\tmp\\n[0-9a-f]{3}$/i, 'Invalid short runtime stage receipt');
    return { root, source };
}

function verifyRuntimeStage(stage) {
    const { root, source } = stage;
    assert.match(root, /^O:\\tmp\\n[0-9a-f]{3}$/i, 'Refuse to remove a non-stage path');
    assert(fs.realpathSync(root).toLowerCase() === root.toLowerCase(), 'Linked runtime stage');
    const marker = JSON.parse(fs.readFileSync(path.join(root, runtimeStageMarker), 'utf8'));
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

export function inspectPhysicalRuntimeStage(root) {
    const physical = fs.realpathSync(root);
    assert.match(physical, /^O:\\tmp\\n[0-9a-f]{3}$/i, 'Require a physical runtime stage');
    const { source } = JSON.parse(fs.readFileSync(path.join(physical, runtimeStageMarker), 'utf8'));
    const stage = { root: physical, source };
    verifyRuntimeStage(stage);
    return stage;
}

export function runtimePackageUsers(observer, root) {
    const observed = spawnSync(observer, ['--package-users', root], {
        encoding: 'utf8', windowsHide: true, timeout: 10000
    });
    if (observed.error) throw observed.error;
    assert.equal(observed.status, 0, 'Package user observation failed');
    return observed.stdout.trim();
}

export function runtimeWorkerPid(observer, stage) {
    const workers = runtimePackageUsers(observer, stage).split(/\r?\n/).filter(line => /\\ntvdm\.exe$/i.test(line));
    assert(workers.length <= 1, 'Ambiguous guest worker in private stage');
    return workers[0]?.split('\t')[0];
}

function removeVerifiedStageDirectory(root) {
    for (const entry of fs.readdirSync(root, { recursive: true, withFileTypes: true })) {
        assert(!entry.isSymbolicLink() && !['.git', '.hg', '.svn'].includes(entry.name.toLowerCase()),
            'Runtime stage contains a linked or version-control entry');
    }
    fs.rmSync(root, { recursive: true, maxRetries: 8, retryDelay: 150 });
}

function stopVerifiedStageUsers(root, observer) {
    const retirement = spawnSync(observer, ['--retire-package-users', root], {
        windowsHide: true, encoding: 'utf8', timeout: 15000
    });
    if (retirement.error) throw retirement.error;
    assert.equal(retirement.status, 0, 'Owned runtime retirement failed: ' + root);
    return retirement.stdout.trim();
}

function assertNoStageUsers(root, observer) {
    assert.equal(runtimePackageUsers(observer, root), '', 'Test stage still has running processes');
}

export function removePhysicalRuntimeStage(stage, observer) {
    verifyRuntimeStage(stage);
    assertNoStageUsers(stage.root, observer);
    removeVerifiedStageDirectory(stage.root);
}

export function retirePhysicalRuntimeUsers(stage, observer) {
    verifyRuntimeStage(stage);
    const retired = stopVerifiedStageUsers(stage.root, observer);
    assertNoStageUsers(stage.root, observer);
    return retired;
}

export function retirePhysicalRuntimeStage(stage, observer) {
    const retired = retirePhysicalRuntimeUsers(stage, observer);
    removeVerifiedStageDirectory(stage.root);
    return retired;
}

export async function withPhysicalRuntimeStage(packageRoot, observer, run, options) {
    const stage = stagePhysicalRuntime(packageRoot, options);
    const binary = packageBinaryRoot(stage.root);
    const liveUsers = () => runtimePackageUsers(observer, stage.root);
    let owned = false;
    try {
        assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
        assert.equal(liveUsers(), '', 'Existing package user; no test ownership');
        owned = true;
        return await run(stage.root, binary);
    } finally {
        verifyRuntimeStage(stage);
        const deadline = Date.now() + 5000;
        let remaining = liveUsers();
        if (owned && options?.retireOwnedUsers && remaining) {
            const retired = stopVerifiedStageUsers(stage.root, observer);
            assertNoStageUsers(stage.root, observer);
            if (retired) console.log('Retired owned runtime processes:\n' + retired);
        } else {
            while (remaining) {
                if (Date.now() >= deadline) throw new Error('Owned stage job did not retire; stage preserved at ' + stage.root);
                await delay(100);
                remaining = liveUsers();
            }
        }
        removeVerifiedStageDirectory(stage.root);
    }
}

export function saveRuntimeManifest(root, output) {
    verifiedPackageManifest(root);
    fs.copyFileSync(path.join(root, 'product-system32-manifest.json'), output, fs.constants.COPYFILE_EXCL);
}

export function requirePrivateDesktop(observer, report) {
    const result = spawnSync(observer, ['--environment-check', '1', report], {
        windowsHide: true, encoding: 'utf8', timeout: 10000
    });
    if (result.error) throw result.error;
    if (result.status === 42) throw new Error('ENVIRONMENT_BLOCKED [private-desktop]: inspect ' + report);
    assert.equal(result.status, 0, 'Private desktop environment check failed: ' + report);
}
