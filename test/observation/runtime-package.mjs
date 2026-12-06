import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, hashFile, repo, runOwned } from './fixture-process.mjs';

const components = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe',
    'WOW32.DLL', 'VDMREDIR.DLL', 'nthook32.dll', 'nthook64.dll', 'VCDEX.DLL', 'NTVDMD.DLL', 'VJOY.DLL'];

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
    const result = identityTool(['--manifest', path.join(root, 'product-system32-manifest.json')]);
    assert.equal(result.status, 0, 'Invalid package manifest: ' + root);
    const system = packageBinaryRoot(root);
    const rows = result.stdout.trim().split(/\r?\n/).map(line => {
        const [name, machine, packageId, sha256, inputSha256] = line.split(' ');
        assert.equal(hashFile(path.join(system, name)), sha256.toUpperCase(), 'Package component hash mismatch: ' + name);
        return { name, machine: Number(machine), packageId, sha256, inputSha256 };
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
    const script = path.join(repo, prepared ? 'build/.ninja/build-tools/stage-system32.cmd' : 'tools/test/stage-system32.cmd');
    return runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmdLine(script, args)], {
        stdout: log, windowsVerbatimArguments: true, timeout: 120000
    });
}

export function assertNoConflictingPackageBroker(observer, broker) {
    const ownIdentity = readPackageIdentity(broker);
    const result = spawnSync(observer, ['--package-brokers'], { windowsHide: true, encoding: 'utf8', timeout: 10000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Broker observation failed');
    for (const line of result.stdout.split(/\r?\n/).filter(Boolean)) {
        const row = /^(\d+)\t([^\t]*)$/.exec(line);
        assert(row, 'Invalid broker observation');
        const [, pid, image] = row;
        const identity = image ? readPackageIdentity(image) : null;
        assert(ownIdentity && identity && identity !== ownIdentity,
            'Existing live broker ' + pid + ' ' + image + '; no test ownership');
    }
}
