import { cmake } from '../../../support/cmake.mjs';
import { packageComponents, readPackageManifest } from '../../../support/package-manifest.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { capturedTool, spawn, spawnSync } from '../../../support/integration-process.mjs';
import { once } from 'node:events';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage, packageBinaryRoot, removePhysicalRuntimeStage,
    stagePhysicalRuntime } from '../../observation/runtime-package.mjs';

const { BuildRoot, Observer } = fixtureOptions(['BuildRoot', 'Observer']);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const observer = fs.realpathSync(Observer);
const assets = path.join(repo, 'assets/release');
const tool = path.join(repo, 'build/.ninja/build-tools/ntvdm-stage.exe');
const manifestTool = path.join(repo, 'tools/build/native/package-manifest.cmake');
const deliveryTool = path.join(import.meta.dirname, 'verify-delivery-package.cmake');
const fixtureRoot = '-Dout=' + out.replaceAll('\\', '/');
const phases = {};
let start = performance.now();
function finish(name) {
    const now = performance.now();
    phases[name] = Math.round(now - start);
    start = now;
}
const native = (...args) => {
    const validation = args[0] === '--manifest';
    const manifestRows = path.join(out, 'manifest.rows');
    if (validation) fs.rmSync(manifestRows, { force: true });
    const result = spawnSync(validation ? cmake : tool,
        validation ? ['-DINPUT=' + args[1], '-DOUTPUT=' + manifestRows, '-P', manifestTool] : args,
        { ...capturedTool, encoding: 'utf8', timeout: 10000 });
    if (result.error) throw result.error;
    if (validation && result.status === 0) result.stdout = fs.readFileSync(manifestRows, 'utf8');
    return result;
};
function success(...args) {
    const result = native(...args);
    assert.equal(result.status, 0, 'Native command failed: ' + args.join(' ') + '\n' + result.stderr);
    return result.stdout.trim();
}
for (const [arch, wrong, name] of [['x86', 'x64', 'ntvdm.exe'], ['x64', 'x86', 'run16.exe']]) {
    const input = path.join(assets, name);
    const hash = hashFile(input);
    const copy = path.join(out, name);
    success('--machine', arch, input);
    assert.notEqual(native('--machine', wrong, input).status, 0);
    fs.copyFileSync(input, copy);
    success('--machine', arch, copy);
    assert.equal(hashFile(input), hash);
}
const invalid = path.join(out, 'invalid.exe');
const originalImage = fs.readFileSync(path.join(assets, 'ntvdm.exe'));
for (const kind of ['empty', 'signature', 'offset', 'magic']) {
    const bytes = Buffer.from(originalImage);
    if (kind === 'signature') bytes[0] = 0;
    if (kind === 'offset') bytes.writeInt32LE(0x7fffffff, 60);
    if (kind === 'magic') bytes.writeUInt16LE(0, bytes.readUInt32LE(60) + 24);
    fs.writeFileSync(invalid, kind === 'empty' ? Buffer.alloc(0) : bytes);
    assert.notEqual(native('--machine', 'x86', invalid).status, 0, kind);
}
assert.equal(native('--machine', 'arm64', path.join(assets, 'ntvdm.exe')).status, 87);
assert.notEqual(native('--machine', 'x86', path.join(out, 'missing.exe')).status, 0);
console.log('PASS machine and malformed images');
finish('machine');

const manifest = path.join(assets, 'release-manifest.json');
const baseline = fs.readFileSync(manifest, 'utf8').replace(/^\uFEFF/, '');
const rows = readPackageManifest(manifest);
const lines = success('--manifest', manifest).split(/\r?\n/);
assert.equal(lines.length, rows.length);
for (const row of rows) assert(lines.includes([row.Name, row.Machine, row.Sha256].join(' ')));
const trial = path.join(out, 'manifest.json');
for (const omit of [['VCDEX.DLL', 'NTVDMD.DLL', 'VJOY.DLL'], ['NTVDMD.DLL', 'VJOY.DLL'], ['VJOY.DLL']]) {
    const subset = rows.filter(row => !omit.includes(row.Name));
    writeJson(path.join(out, 'manifest-' + subset.length + '.json'), subset);
}
fs.writeFileSync(path.join(out, 'manifest-13.json'), '\uFEFF' + baseline);
const supported = spawnSync(cmake, ['-Daction=supported', fixtureRoot, '-P', deliveryTool],
    { ...capturedTool, encoding: 'utf8', timeout: 10000 });
if (supported.error) throw supported.error;
assert.equal(supported.status, 0, supported.stderr);
const invalidManifests = {
    duplicate: baseline.replaceAll('"Name":', '"Name":"run16.exe","Name":'),
    unknown: baseline.replaceAll('"Name":', '"Unknown":'),
    path: baseline.replaceAll('system32', '..'),
    hash: baseline.replaceAll(rows[0].Sha256, 'not-a-hash'),
    emptyDigest: JSON.stringify([{ ...rows[0], Sha256: '' }, ...rows.slice(1)]),
    wrongMachine: JSON.stringify([{ ...rows[0], Machine: 0 }, ...rows.slice(1)]),
    trailing: baseline + 'x',
    truncated: baseline.slice(0, baseline.lastIndexOf(']')),
    duplicateImage: JSON.stringify([...rows, rows[0]]),
    missing: JSON.stringify(rows.filter(row => row.Name !== 'run16.exe')),
    embeddedNull: baseline + '\0',
    oversized: ' '.repeat(16385)
};
for (const [name, value] of Object.entries(invalidManifests)) {
    fs.writeFileSync(trial, value);
    assert.throws(() => readPackageManifest(trial), undefined, name);
    const result = native('--manifest', trial);
    assert.notEqual(result.status, 0, name);
    assert.equal(result.stdout, '', 'Malformed manifest emitted rows: ' + name);
    assert(!fs.existsSync(path.join(out, 'manifest.rows')), 'Malformed manifest wrote rows: ' + name);
}
console.log('PASS manifest fields, supported component sets, BOM and malformed manifests');
finish('manifest');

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

const repository = path.join(out, 'repository');
const addons = path.join(out, 'addons');
fs.cpSync(assets, repository, { recursive: true });
fs.mkdirSync(addons);
const addonManifest = path.join(assets, 'addon-manifest.json');
const {drivers, utilities} = JSON.parse(fs.readFileSync(addonManifest, 'utf8'));
for (const {file} of [...drivers, ...utilities]) {
    assert.match(file, /^[a-zA-Z0-9_-]+[.][a-zA-Z0-9]+$/);
    fs.copyFileSync(path.join(assets, file), path.join(addons, file), fs.constants.COPYFILE_EXCL);
}
fs.copyFileSync(addonManifest, path.join(addons, 'addon-manifest.json'));
fs.writeFileSync(path.join(out, 'addons.txt'), hashFile(addonManifest));
const transactions = [];
function delivery(failure, action = 'verify') {
    const begin = performance.now();
    fs.writeFileSync(path.join(out, 'built.txt'), hashFile(path.join(pkg, manifestName)));
    const result = spawnSync(cmake, ['-Daction=' + action, fixtureRoot, '-Dimages=' + packageComponents.join(';'),
        '-P', deliveryTool], { ...capturedTool, encoding: 'utf8' });
    if (result.error) throw result.error;
    transactions.push({ action, expected: failure?.source ?? 'success', elapsedMs: Math.round(performance.now() - begin) });
    if (!failure) return assert.equal(result.status, 0, result.stderr);
    assert.notEqual(result.status, 0);
    assert.match(result.stderr, failure);
}
// Recovery already verifies both destinations before the negative cases.
delivery(null, 'recover');
delivery(/Runtime recovery requires a missing directory/, 'recover');
assert(fs.existsSync(path.join(installed, 'system32/COMMAND.COM')));
assert(!fs.existsSync(path.join(installed, 'system32/VDMBOOT.COM')));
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
// Force the second runtime write to fail after the repository committed.
const [first, second] = rows.map(row => row.Name);
const staged = path.join(repository, first);
const addon = path.join(repository, drivers[0].file);
const candidate = hashFile(path.join(addons, drivers[0].file));
fs.appendFileSync(addon, 'previous addon');
const priorAddon = hashFile(addon);
assert.notEqual(priorAddon, candidate);
const local = path.join(installed,'system32',first);
fs.appendFileSync(staged,'previous repository');
fs.appendFileSync(local,'previous');
fs.appendFileSync(path.join(installed,'system32',second),'previous');
const previous = hashFile(local), priorRepository = hashFile(staged);
const occupied = path.join(installed, 'system32', second + '.ntvdm64-next');
fs.writeFileSync(occupied, 'unrelated', { flag: 'wx' });
delivery(/Publication failed/, 'split');
assert.equal(fs.readFileSync(occupied, 'utf8'), 'unrelated');
assert(!fs.existsSync(local + '.ntvdm64-next'));
assert(!fs.existsSync(staged + '.ntvdm64-next'));
assert.equal(hashFile(staged),hashFile(path.join(system,first)));
assert.equal(hashFile(addon), candidate);
assert.equal(hashFile(local),previous);
assert.equal(hashFile(path.join(out, 'backup/0')), priorRepository);
// A sibling hard link must keep the committed bytes when rollback replaces the name.
const committed = path.join(out, 'committed-image');
fs.linkSync(staged, committed);
try {
    delivery(null, 'restore');
    assert.equal(hashFile(staged), priorRepository);
    assert.equal(hashFile(addon), priorAddon);
    assert.equal(hashFile(path.join(addons, drivers[0].file)), candidate);
    assert.equal(hashFile(committed), hashFile(path.join(system, first)));
    assert.equal(hashFile(path.join(out, 'backup/0')), priorRepository);
    assert(!fs.existsSync(staged + '.ntvdm64-next'));
} finally {
    fs.unlinkSync(committed);
}
console.log('PASS independent rollback after repository commit');
console.log('PASS complete delivery, missing image, wrong image, partial manifest and destination mismatch');
finish('delivery');
const read = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
async function withStage(source, options, check) {
    const stage = stagePhysicalRuntime(source, options);
    try { await check(stage.root, stage); }
    finally { removePhysicalRuntimeStage(stage, observer); }
    assert(!fs.existsSync(stage.root), 'Retired stage still visible');
}
function rejects(options, source = pkg) {
    let stage;
    try { stage = stagePhysicalRuntime(source, options); }
    catch (error) {
        assert(error.code === 'ENOENT' || error.code === 'ERR_ASSERTION', error.message);
        return;
    }
    removePhysicalRuntimeStage(stage, observer);
    assert.fail('Unexpected stage success: ' + JSON.stringify(options));
}
{
    // Two batches run through the real runtime entry. The first owner dies
    // before cleanup. The next batch must reclaim that slot, not skip it.
    // The abandoned slot must not be claimed by an unrelated live guest.
    const slotRoot = path.join(out, 'slots');
    fs.mkdirSync(slotRoot);
    const sample = path.join(out, 'restage');
    fs.mkdirSync(sample);
    const payload = path.join(sample, 'run16.exe');
    fs.writeFileSync(payload, 'long first payload');
    fs.writeFileSync(path.join(sample, 'guest.com'), 'input');
    fs.writeFileSync(path.join(sample, 'obsolete'), 'obsolete');
    const runtimeModule = new URL('../../observation/runtime-package.mjs', import.meta.url).href;
    const abandoned = spawn(process.execPath, ['--input-type=module', '-e',
        "import {stagePhysicalRuntime} from '" + runtimeModule + "';" +
        "process.on('message',()=>{});process.send(stagePhysicalRuntime(process.argv[1],{runtimeImages:['run16.exe'],slotRoot:process.argv[2]}));", sample, slotRoot],
    { stdio: ['ignore', 'ignore', 'inherit', 'ipc'] });
    const dead = once(abandoned, 'exit');
    let first, fileId;
    try {
        [first] = await Promise.race([once(abandoned, 'message'), dead.then(() => { throw Error('Early stage exit'); })]);
        fileId = fs.statSync(path.join(first.root, 'run16.exe'), { bigint: true }).ino;
        fs.writeFileSync(path.join(first.root, 'temporary'), 'left by interrupted guest');
        await withStage(sample, { runtimeImages: ['run16.exe'], slotRoot }, root => assert.notEqual(root, first.root));
    } finally {
        if (abandoned.exitCode === null && abandoned.signalCode === null) abandoned.kill();
        await dead;
    }
    fs.unlinkSync(path.join(sample, 'obsolete'));
    for (const text of ['new', 'x']) {
        fs.writeFileSync(payload, text);
        const check = root => {
            assert.equal(root, first.root);
            const image = path.join(root, 'run16.exe');
            const guest = path.join(root, 'guest.com');
            assert.equal(fs.readFileSync(guest, 'utf8'), 'input');
            if (text === 'new') fs.writeFileSync(guest, 'dirty');
            assert.equal(fs.statSync(image, { bigint: true }).ino, fileId);
            assert.equal(fs.readFileSync(image, 'utf8'), text);
            assert(!fs.existsSync(path.join(root, 'obsolete')));
            assert(!fs.existsSync(path.join(root, 'temporary')));
            if (text === 'new') assert.equal(spawnSync('attrib.exe', ['+H', image], capturedTool).status, 0);
            fs.writeFileSync(path.join(root, 'temporary'), 'temporary');
        };
        const options = { runtimeImages: ['run16.exe'], slotRoot };
        if (text === 'new') {
            await withPhysicalRuntimeStage(sample, observer, check, options);
            assert(!fs.existsSync(path.join(first.root, 'temporary')));
        } else await withStage(sample, options, check);
    }
    console.log('PASS concurrent slot, killed owner, same file ID, truncation and obsolete file removal');
    finish('owner');

}

for (const name of ['builds', 'logs', 'logs2', 'empty']) fs.mkdirSync(path.join(pkg, name));
const hidden = path.join(pkg, 'hidden.txt');
fs.writeFileSync(hidden, 'hidden input');
const attr = spawnSync('attrib.exe', ['+H', hidden], capturedTool);
assert.equal(attr.status, 0);
await withStage(pkg, {}, async (root, stage) => {
    assert.deepEqual(read(path.join(root, manifestName)), rows);
    for (const row of rows) {
        assert.equal(hashFile(path.join(root, row.RelativePath)), row.Sha256);
        assert.equal(hashFile(path.join(pkg, row.RelativePath)), row.Sha256);
    }
    for (const name of ['builds', 'logs', 'logs2']) assert(!fs.existsSync(path.join(root, name)));
    assert(fs.statSync(path.join(root, 'empty')).isDirectory());
    assert.equal(fs.readFileSync(path.join(root, 'hidden.txt'), 'utf8'), 'hidden input');
    const marker = read(path.join(root, markerName));
    assert.equal(marker.source, fs.realpathSync(pkg));
    assert.equal(marker.schema, 1);
    assert.equal(marker.binaries.length, 5);
    assert(Number.isFinite(Date.parse(marker.createdUtc)));
    assert.throws(() => removePhysicalRuntimeStage({ ...stage, source: out }, observer), /owner mismatch/);
    await verifyLiveStage(stage);
});
console.log('PASS unchanged physical copies and source hashes');
finish('fullAndLive');
// The layout cases need only the smallest supported manifest, including
// the five real marker images and WOW32.DLL for the collision checks.
const layout = rows.filter(row => packageComponents.slice(0, 10).includes(row.Name));
assert.equal(layout.length, 10);
for (const row of rows) if (!layout.includes(row)) fs.unlinkSync(path.join(system, row.Name));
writeJson(path.join(pkg, manifestName), layout);
const test = path.join(out, 'probe.bin');
fs.writeFileSync(test, Buffer.from([0, 1, 127, 255]));
const assertCopy = file => assert.equal(hashFile(file), hashFile(test));
await withStage(pkg, { runtimeImages: ['ntsrv.exe'], topLevelNames: ['system32', 'system32', manifestName],
    testFiles: [test] }, root => {
    assertCopy(path.join(root, 'tests/probe.bin'));
    assert(!fs.existsSync(path.join(root, 'hidden.txt')));
    assert.deepEqual(read(path.join(root, markerName)).binaries.map(row => row.name), ['ntsrv.exe']);
});
for (const name of ['..', '../system32', 'logs', '*', 'absent']) rejects({ topLevelNames: [name] });
fs.copyFileSync(path.join(system, 'run16.exe'), path.join(pkg, 'run16.exe'));
try { rejects({}); } finally { fs.unlinkSync(path.join(pkg, 'run16.exe')); }
const unicode = path.join(out, '测试 source');
fs.mkdirSync(unicode);
fs.copyFileSync(path.join(system, 'run16.exe'), path.join(unicode, 'run16.exe'));
await withStage(unicode, { runtimeImages: ['run16.exe'] }, root => {
    assert.equal(read(path.join(root, markerName)).source, fs.realpathSync(unicode));
});
for (const invalid of [path.join(out, 'missing.bin'), out, path.join(assets, 'PIF.EXE')]) rejects({ testFiles: [invalid] });
await withStage(pkg, { testFiles: [test], testSubdirectory: 'DFCB01' }, root => {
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
const peer = path.join(out, 'test-peer.dll');
fs.writeFileSync(peer, Buffer.from([1, 2, 3, 4]));
// The private system32 directory doubles as the flat package.
for (const source of [pkg, system]) {
    if (source === system) fs.copyFileSync(path.join(pkg, manifestName), path.join(system, manifestName));
    await withStage(source, { nativePeers: [peer], testInBinary: true, testSubdirectory: 'INPUTS', testFiles: [test] }, root => {
        const binary = packageBinaryRoot(root);
        if (source === system) {
            assert(!fs.existsSync(path.join(root, 'system32')));
            assert.equal(read(path.join(root, markerName)).binaries.length, 5);
        }
        assert.equal(hashFile(path.join(binary, 'test-peer.dll')), hashFile(peer));
        assert(!fs.existsSync(path.join(binary, 'tests/INPUTS/test-peer.dll')));
        assertCopy(path.join(binary, 'tests/INPUTS/probe.bin'));
        if (binary !== root) assert(!fs.existsSync(path.join(root, 'tests/INPUTS/probe.bin')));
    });
}
fs.unlinkSync(path.join(system, manifestName));
console.log('PASS selected, hidden, empty, flat and UTF-8 stages and mixed-layout rejection');
rejects({ testInBinary: true });
console.log('PASS fixtures and subdirectory placement, owner, traversal and collision rejection');

for (const invalid of [test, path.join(out, 'missing.dll'), out, path.join(assets, 'WOW32.DLL'), path.join(system, 'WOW32.DLL')]) {
    rejects({ nativePeers: [invalid] });
}
const bound = path.join(out, 'bound-monitor.exe');
fs.copyFileSync(path.join(assets, 'ntmon.exe'), bound);
const boundHash = hashFile(bound);
await withStage(pkg, { testFiles: [bound], testBesideBinary: true }, root => {
    const binary = packageBinaryRoot(root);
    assert.equal(hashFile(path.join(binary, 'bound-monitor.exe')), boundHash);
    assert.equal(hashFile(path.join(binary, 'ntsrv.exe')), hashFile(path.join(system, 'ntsrv.exe')));
    assert.equal(hashFile(bound), boundHash);
});
for (const options of [{}, { testFiles: [invalid], testInBinary: true },
    { testFiles: [path.join(out, 'run16.exe')], replaceTestFiles: true }]) rejects({ ...options, testBesideBinary: true });
console.log('PASS native peer and adjacent attachments, preserved sources and rejection controls');

async function verifyLiveStage(activeStage) {
    const executable = path.join(packageBinaryRoot(activeStage.root), 'ntsrv.exe');
    const child = spawn(executable, ['--id=' + process.pid], { stdio: [0, 'ignore', 'ignore'] });
    const exit = once(child, 'exit');
    try {
        await once(child, 'spawn');
        const until = Date.now() + 5000;
        do {
            const result = spawnSync(observer, ['--package-users', activeStage.root], { ...capturedTool, encoding: 'utf8', timeout: 2000 });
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
    }
}
finish('layout');
writeJson(path.join(out, 'result.json'), { passed: true, images: rows.length, phases, transactions,
    malformedManifests: Object.keys(invalidManifests), deliveryRejections: ['missing', 'wrong', 'subset', 'destination'],
    originalLayoutCases: ['structured','flat','selected','hidden','empty','unicode'], liveStageRefused: true });
console.log('PASS live stage cleanup refusal and owned stage cleanup after exit');
