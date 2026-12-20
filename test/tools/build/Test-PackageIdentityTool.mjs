import { cmake } from '../../support/cmake.mjs';
import { packageComponents } from '../../support/package-manifest.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import childProcess, { spawn, spawnSync } from 'node:child_process';
import { syncBuiltinESMExports } from 'node:module';
import { once } from 'node:events';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { assertNoConflictingPackageBroker, invokeRuntimeCmd, packageBinaryRoot, readPackageIdentity, removePhysicalRuntimeStage,
    stagePhysicalRuntime } from '../../integration/observation/runtime-package.mjs';

const { BuildRoot, Observer, Scope } = fixtureOptions(['BuildRoot'], ['Observer', 'Scope']);
assert(!Scope || Scope === 'delivery');
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const assets = path.join(repo, 'assets/release');
const tool = path.join(repo, 'build/.ninja/build-tools/ntvdm-package-id.exe');
const manifestTool = path.join(repo, 'tools/build/native/package-manifest.cmake');
const native = (...args) => {
    const validation = args[0] === '--manifest';
    const manifestRows = path.join(out, 'manifest.rows');
    if (validation) fs.rmSync(manifestRows, { force: true });
    const result = spawnSync(validation ? cmake : tool,
        validation ? ['-DINPUT=' + args[1], '-DOUTPUT=' + manifestRows, '-P', manifestTool] : args,
        { encoding: 'utf8', windowsHide: true, timeout: 10000 });
    if (result.error) throw result.error;
    if (validation && result.status === 0) result.stdout = fs.readFileSync(manifestRows, 'utf8');
    return result;
};
function success(...args) {
    const result = native(...args);
    assert.equal(result.status, 0, 'Native command failed: ' + args.join(' ') + '\n' + result.stderr);
    return result.stdout.trim();
}
const zero = '00000000-0000-0000-0000-000000000000';
const id = success('--new');
assert.match(id, /^[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}$/i);
assert.notEqual(id, zero);
function idBytes(uuid) {
    const parts = uuid.split('-');
    return [...parts.slice(0, 3).map(part => part.match(/../g).reverse().join('')), ...parts.slice(3)].join('').toUpperCase();
}
for (const [arch, wrong, name] of [['x86', 'x64', 'ntvdm.exe'], ['x64', 'x86', 'run16.exe']]) {
    const input = path.join(assets, name);
    const hash = hashFile(input);
    const copy = path.join(out, name);
    success('--machine', arch, input);
    assert.notEqual(native('--machine', wrong, input).status, 0);
    fs.copyFileSync(input, copy);
    success(id, copy);
    assert.equal(readPackageIdentity(copy), idBytes(id));
    success('--machine', arch, copy);
    assert.equal(hashFile(input), hash);
}
const invalid = path.join(out, 'invalid.exe');
for (const kind of ['empty', 'signature', 'offset', 'magic']) {
    const bytes = fs.readFileSync(path.join(assets, 'ntvdm.exe'));
    if (kind === 'signature') bytes[0] = 0;
    if (kind === 'offset') bytes.writeInt32LE(0x7fffffff, 60);
    if (kind === 'magic') bytes.writeUInt16LE(0, bytes.readUInt32LE(60) + 24);
    fs.writeFileSync(invalid, kind === 'empty' ? Buffer.alloc(0) : bytes);
    assert.notEqual(native('--machine', 'x86', invalid).status, 0, kind);
}
assert.notEqual(native('--machine', 'arm64', invalid).status, 0);
assert.notEqual(native('--machine', 'x86', path.join(out, 'missing.exe')).status, 0);
assert.notEqual(native(zero, path.join(out, 'run16.exe')).status, 0);
console.log('PASS native UUID, stamp/read, machine and malformed images');

// Replay the observer wire output while keeping the real package ID reader.
function checkBrokerSnapshots(...snapshots) {
    const run = spawnSync;
    try {
        childProcess.spawnSync = (file, args, options) => {
            if (file !== observer) return run(file, args, options);
            assert.deepEqual(args, ['--package-brokers']);
            assert(snapshots.length, 'Unexpected broker recheck');
            const stdout = snapshots.shift();
            return { status: stdout === null ? 1 : 0, stdout };
        };
        syncBuiltinESMExports();
        assertNoConflictingPackageBroker(observer, path.join(assets, 'ntsrv.exe'));
    } finally {
        childProcess.spawnSync = run;
        syncBuiltinESMExports();
    }
    assert.equal(snapshots.length, 0);
}
const unknownBroker = '10028\t\r\n';
checkBrokerSnapshots(unknownBroker, '');
assert.throws(() => checkBrokerSnapshots(unknownBroker, unknownBroker), /Existing live broker 10028/);
assert.throws(() => checkBrokerSnapshots(unknownBroker, null), /Broker observation failed/);
console.log('PASS unknown broker image requires independent evidence of retirement');

const manifest = path.join(assets, 'release-manifest.json');
const baseline = fs.readFileSync(manifest, 'utf8').replace(/^\uFEFF/, '');
const rows = JSON.parse(baseline);
const lines = success('--manifest', manifest).split(/\r?\n/);
assert.equal(lines.length, rows.length);
for (const row of rows) assert(lines.includes([row.Name, row.Machine, row.PackageId, row.Sha256, row.InputSha256].join(' ')));
const trial = path.join(out, 'manifest.json');
for (const omit of [['VCDEX.DLL', 'NTVDMD.DLL', 'VJOY.DLL'], ['NTVDMD.DLL', 'VJOY.DLL'], ['VJOY.DLL']]) {
    const subset = rows.filter(row => !omit.includes(row.Name));
    writeJson(trial, subset);
    assert.equal(success('--manifest', trial).split(/\r?\n/).length, subset.length);
}
fs.writeFileSync(trial, '\uFEFF' + baseline);
assert.equal(success('--manifest', trial).split(/\r?\n/).length, rows.length);
const invalidManifests = {
    duplicate: baseline.replaceAll('"Name":', '"Name":"run16.exe","Name":'),
    unknown: baseline.replaceAll('"Name":', '"Unknown":'),
    path: baseline.replaceAll('system32', '..'),
    hash: baseline.replaceAll(rows[0].Sha256, 'not-a-hash'),
    uuid: baseline.replaceAll(rows[0].PackageId, zero),
    mixed: JSON.stringify([{ ...rows[0], PackageId: id }, ...rows.slice(1)]),
    trailing: baseline + 'x',
    truncated: baseline.slice(0, baseline.lastIndexOf(']')),
    duplicateImage: JSON.stringify([...rows, rows[0]]),
    missing: JSON.stringify(rows.filter(row => row.Name !== 'run16.exe')),
    embeddedNull: baseline + '\0',
    oversized: ' '.repeat(16385)
};
for (const [name, value] of Object.entries(invalidManifests)) {
    fs.writeFileSync(trial, value);
    const result = native('--manifest', trial);
    assert.notEqual(result.status, 0, name);
    assert.equal(result.stdout, '', 'Malformed manifest emitted rows: ' + name);
}
console.log('PASS manifest fields, supported component sets, BOM and twelve malformed manifests');

const pkg = path.join(out, 'package');
const system = path.join(pkg, 'system32');
const manifestName = 'product-system32-manifest.json';
const markerName = '.ntvdm64-test-stage.json';
fs.mkdirSync(system, { recursive: true });
for (const row of rows) fs.copyFileSync(path.join(assets, row.Name), path.join(system, row.Name));
fs.copyFileSync(manifest, path.join(pkg, manifestName));
// Physical runtime fixtures may use subsets. The publish gate must require all 13.
const x64 = new Set(['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvwm.exe', 'ntmon.exe', 'nthook64.dll']);
for (const { Name, Machine } of rows) {
    const pe = fs.readFileSync(path.join(system, Name));
    assert.equal(Machine, x64.has(Name) ? 0x8664 : 0x14c, Name);
    assert.equal(pe.readUInt16LE(pe.readUInt32LE(60) + 4), Machine, Name);
}
const installed = path.join(out, 'installed');
fs.cpSync(pkg, installed, { recursive: true });
for (const name of [manifestName, 'release-manifest.json'])
    fs.copyFileSync(manifest, path.join(installed, 'system32', name));
fs.cpSync(assets, path.join(out, 'addons'), { recursive: true });
fs.writeFileSync(path.join(out, 'addons.txt'), hashFile(path.join(assets, 'addon-manifest.json')));
function delivery(failure) {
    fs.writeFileSync(path.join(out, 'built.txt'), hashFile(path.join(pkg, manifestName)));
    const result = spawnSync(cmake, ['-Dout=' + out.replaceAll('\\', '/'), '-Dimages=' + packageComponents.join(';'),
        '-P', path.join(repo, 'test/tools/build/verify-delivery-package.cmake')], { encoding: 'utf8', windowsHide: true });
    if (result.error) throw result.error;
    if (!failure) return assert.equal(result.status, 0, result.stderr);
    assert.notEqual(result.status, 0);
    assert.match(result.stderr, failure);
}
delivery();
const wow = path.join(system, 'WOW32.DLL');
fs.unlinkSync(wow);
delivery(/WOW32[.]DLL/);
fs.copyFileSync(path.join(system, 'nthook32.dll'), wow);
delivery(/Hash mismatch/);
fs.copyFileSync(path.join(assets, 'WOW32.DLL'), wow);
writeJson(path.join(pkg, manifestName), rows.filter(row => row.Name !== 'VJOY.DLL'));
delivery(/Invalid product manifest/);
fs.copyFileSync(manifest, path.join(pkg, manifestName));
fs.appendFileSync(path.join(installed, 'system32/ntsrv.exe'), 'changed');
delivery(/Hash mismatch/);
console.log('PASS complete delivery, missing image, wrong image, partial manifest and destination mismatch');
if (Scope === 'delivery') {
    writeJson(path.join(out, 'result.json'), { passed: true, scope: Scope, images: rows.length,
        malformedManifests: Object.keys(invalidManifests), deliveryRejections: ['missing', 'wrong', 'subset', 'destination'] });
    process.exit(0);
}
const read = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
function withStage(source, options, check) {
    const stage = stagePhysicalRuntime(source, options);
    try { check(stage.root, stage); }
    finally { removePhysicalRuntimeStage(stage, observer); }
}
function rejects(options, source = pkg) {
    let stage;
    try { stage = stagePhysicalRuntime(source, options); }
    catch (error) {
        assert.match(error.message, /CMD physical staging failed/);
        return;
    }
    removePhysicalRuntimeStage(stage, observer);
    assert.fail('Unexpected stage success: ' + JSON.stringify(options));
}
for (const fresh of [false, true]) {
    withStage(pkg, { freshPackageIdentity: fresh }, root => {
        const staged = read(path.join(root, manifestName));
        const ids = new Set(staged.map(row => row.PackageId));
        assert.equal(ids.size, 1);
        const [uuid] = ids;
        assert.equal(uuid === rows[0].PackageId, !fresh);
        for (const row of staged) {
            const file = path.join(root, row.RelativePath);
            const prior = rows.find(original => original.Name === row.Name);
            assert.equal(hashFile(file), row.Sha256);
            assert.equal(readPackageIdentity(file), idBytes(uuid));
            assert.equal(row.Machine, prior.Machine);
            assert.equal(row.InputSha256, prior.InputSha256);
        }
    });
}
const assertSource = () => {
    for (const row of rows) assert.equal(hashFile(path.join(pkg, row.RelativePath)), row.Sha256);
};
assertSource();
const bad = rows.map(row => ({ ...row }));
bad.at(-1).Sha256 = '0'.repeat(64);
writeJson(path.join(pkg, manifestName), bad);
assert.notEqual(invokeRuntimeCmd('build/.ninja/build-tools/refresh-package.cmd', [pkg]).status, 0);
assertSource();
assert(fs.existsSync(path.join(pkg, manifestName)));
fs.copyFileSync(manifest, path.join(pkg, manifestName));
console.log('PASS physical copy and refresh, resource identity, provenance and all-input preflight');

// The last file matches its declared hash but cannot accept a PE resource.
// This fails after the earlier images have changed, unlike the preflight case.
const partial = path.join(out, 'partial refresh');
fs.mkdirSync(partial);
const broken = rows.map(row => ({ ...row }));
for (const row of broken) fs.copyFileSync(path.join(system, row.Name), path.join(partial, row.Name));
const last = path.join(partial, broken.at(-1).Name);
fs.writeFileSync(last, 'not a PE image');
broken.at(-1).Sha256 = hashFile(last);
writeJson(path.join(partial, manifestName), broken);
const interrupted = invokeRuntimeCmd('build/.ninja/build-tools/refresh-package.cmd', [partial]);
assert.notEqual(interrupted.status, 0);
assert.match(interrupted.stderr, /Package identity write failed/);
assert.notEqual(readPackageIdentity(path.join(partial, broken[0].Name)), idBytes(broken[0].PackageId));
assert(!fs.existsSync(path.join(partial, manifestName)));
assert(!fs.existsSync(path.join(partial, 'package-identity.pending')));
assertSource();
console.log('PASS incomplete batch stamp invalidates the manifest and leaves source intact');

for (const name of ['builds', 'logs', 'logs2', 'empty']) fs.mkdirSync(path.join(pkg, name));
const hidden = path.join(pkg, 'hidden.txt');
fs.writeFileSync(hidden, 'hidden input');
const attr = spawnSync('attrib.exe', ['+H', hidden], { windowsHide: true });
assert.equal(attr.status, 0);
withStage(pkg, {}, (root, stage) => {
    for (const name of ['builds', 'logs', 'logs2']) assert(!fs.existsSync(path.join(root, name)));
    assert(fs.statSync(path.join(root, 'empty')).isDirectory());
    assert.equal(fs.readFileSync(path.join(root, 'hidden.txt'), 'utf8'), 'hidden input');
    const marker = read(path.join(root, markerName));
    assert.equal(marker.source, fs.realpathSync(pkg));
    assert.equal(marker.schema, 1);
    assert.equal(marker.binaries.length, 5);
    assert(Number.isFinite(Date.parse(marker.createdUtc)));
    assert.throws(() => removePhysicalRuntimeStage({ ...stage, source: out }, observer), /owner mismatch/);
});
withStage(pkg, { runtimeImages: ['ntsrv.exe'], topLevelNames: ['system32', 'system32', manifestName] }, root => {
    assert(!fs.existsSync(path.join(root, 'hidden.txt')));
    assert.deepEqual(read(path.join(root, markerName)).binaries.map(row => row.name), ['ntsrv.exe']);
});
for (const name of ['..', '../system32', 'logs', '*', 'absent']) rejects({ topLevelNames: [name] });
const flat = path.join(out, 'flat');
fs.mkdirSync(flat);
for (const row of rows) fs.copyFileSync(path.join(system, row.Name), path.join(flat, row.Name));
fs.copyFileSync(manifest, path.join(flat, manifestName));
withStage(flat, { freshPackageIdentity: true }, root => {
    assert(!fs.existsSync(path.join(root, 'system32')));
    assert.equal(read(path.join(root, markerName)).binaries.length, 5);
});
fs.copyFileSync(path.join(system, 'run16.exe'), path.join(pkg, 'run16.exe'));
try { rejects({}); } finally { fs.unlinkSync(path.join(pkg, 'run16.exe')); }
const unicode = path.join(out, '测试 source');
fs.mkdirSync(unicode);
fs.copyFileSync(path.join(system, 'run16.exe'), path.join(unicode, 'run16.exe'));
withStage(unicode, { runtimeImages: ['run16.exe'] }, root => {
    assert.equal(read(path.join(root, markerName)).source, fs.realpathSync(unicode));
});
console.log('PASS selected, hidden, empty, flat and UTF-8 stages and mixed-layout rejection');

const test = path.join(out, 'probe.bin');
fs.writeFileSync(test, Buffer.from([0, 1, 127, 255]));
const assertCopy = file => assert.equal(hashFile(file), hashFile(test));
withStage(pkg, { testFiles: [test] }, root => assertCopy(path.join(root, 'tests/probe.bin')));
for (const invalid of [path.join(out, 'missing.bin'), out, path.join(assets, 'PIF.EXE')]) rejects({ testFiles: [invalid] });
withStage(pkg, { testFiles: [test], testSubdirectory: 'DFCB01' }, root => {
    assertCopy(path.join(root, 'tests/DFCB01/probe.bin'));
    assert(!fs.existsSync(path.join(root, 'tests/probe.bin')));
});
for (const invalid of ['.', '..', '../escape', 'a/b', 'a\\b', 'a b', 'C:outside']) {
    rejects({ testFiles: [test], testSubdirectory: invalid });
}
rejects({ testSubdirectory: 'DFCB01' });
fs.mkdirSync(path.join(pkg, 'tests/DFCB01'), { recursive: true });
const keep = path.join(pkg, 'tests/DFCB01/keep.txt');
fs.writeFileSync(keep, 'preserve');
rejects({ testFiles: [test], testSubdirectory: 'DFCB01' });
assert.equal(fs.readFileSync(keep, 'utf8'), 'preserve');
for (const source of [pkg, flat]) {
    withStage(source, { testInBinary: true, testSubdirectory: 'INPUTS', testFiles: [test] }, root => {
        const binary = packageBinaryRoot(root);
        assertCopy(path.join(binary, 'tests/INPUTS/probe.bin'));
        if (binary !== root) assert(!fs.existsSync(path.join(root, 'tests/INPUTS/probe.bin')));
    });
}
rejects({ testInBinary: true });
console.log('PASS fixtures and subdirectory placement, owner, traversal and collision rejection');

const peer = path.join(out, 'test-peer.dll');
fs.writeFileSync(peer, Buffer.from([1, 2, 3, 4]));
for (const source of [pkg, flat]) {
    withStage(source, { nativePeers: [peer] }, root => {
        assert.equal(hashFile(path.join(packageBinaryRoot(root), 'test-peer.dll')), hashFile(peer));
    });
}
for (const invalid of [test, path.join(out, 'missing.dll'), out, path.join(assets, 'WOW32.DLL'), path.join(system, 'WOW32.DLL')]) {
    rejects({ nativePeers: [invalid] });
}
const bound = path.join(out, 'bound-monitor.exe');
fs.copyFileSync(path.join(assets, 'ntmon.exe'), bound);
const boundHash = hashFile(bound);
for (const fresh of [true, false]) {
    withStage(pkg, { freshPackageIdentity: fresh, testFiles: [bound], bindTestIdentity: true }, root => {
        const binary = packageBinaryRoot(root);
        const identity = readPackageIdentity(path.join(binary, 'ntsrv.exe'));
        assert.equal(readPackageIdentity(path.join(binary, 'bound-monitor.exe')), identity);
        if (fresh) assert.notEqual(readPackageIdentity(bound), identity);
        else assert.equal(hashFile(path.join(binary, 'ntsrv.exe')), hashFile(path.join(system, 'ntsrv.exe')));
        assert.equal(hashFile(bound), boundHash);
        assert(!fs.existsSync(path.join(root, 'stage-identities.tmp')));
    });
}
for (const options of [{ freshPackageIdentity: true }, { freshPackageIdentity: true, testFiles: [test] },
    { testFiles: [path.join(out, 'run16.exe')], replaceTestFiles: true }]) rejects({ ...options, bindTestIdentity: true });
console.log('PASS native peer and identity-bound attachments, preserved sources and rejection controls');

const activeStage = stagePhysicalRuntime(pkg, { freshPackageIdentity: true });
const executable = path.join(packageBinaryRoot(activeStage.root), 'ntsrv.exe');
const child = spawn(executable, [], { windowsHide: true, stdio: 'ignore' });
const exit = once(child, 'exit');
try {
    await once(child, 'spawn');
    const until = Date.now() + 5000;
    do {
        const result = spawnSync(observer, ['--package-users', activeStage.root], { encoding: 'utf8', windowsHide: true, timeout: 2000 });
        assert.equal(result.status, 0);
        if (result.stdout.startsWith(String(child.pid) + '\t')) break;
        assert(child.exitCode === null && Date.now() < until, 'Native observer did not see live staged broker');
        await delay(50);
    } while (true);
    assert.throws(() => removePhysicalRuntimeStage(activeStage, observer), /still has running processes/);
    assert(fs.existsSync(executable), 'Live stage was mutated');
} finally {
    if (child.exitCode === null && child.signalCode === null) child.kill();
    await exit;
    removePhysicalRuntimeStage(activeStage, observer);
}
writeJson(path.join(out, 'result.json'), { passed: true, malformedManifests: Object.keys(invalidManifests),
    originalLayoutCases: ['structured','flat','selected','hidden','empty','unicode'], liveStageRefused: true });
console.log('PASS live stage cleanup refusal and owned stage cleanup after exit');
