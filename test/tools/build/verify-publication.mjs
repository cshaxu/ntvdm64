import test from 'node:test';
import { cmake } from '../../support/cmake.mjs';
import { packageComponents, readPackageManifest } from '../../support/package-manifest.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { capturedTool, spawnSync } from '../../support/integration-process.mjs';
import { withScratchDirectory } from '../../support/output-path.mjs';
import { buildEnvironment, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

test('package validation and independent publication rollback', async () => {
    if (!process.env.NTVDM_TEST_INPUTS_READY) {
        const build = spawnSync(cmake, ['-DFIXTURE_BUILD=' + path.dirname(tool), '-DFIXTURE_TARGET=ntvdm-stage',
            '-P', 'tools/build/BuildFixtureGraph.cmake'], { ...capturedTool, cwd: repo, env: await buildEnvironment('x64'), encoding: 'utf8' });
        assert.equal(build.status, 0, build.error?.message ?? build.stderr);
    }
    await withScratchDirectory('publication', verify);
});

const assets = path.join(repo, 'assets/release');
const tool = path.join(repo, 'build/.ninja/build-tools/ntvdm-stage.exe');
const manifestTool = path.join(repo, 'tools/build/native/package-manifest.cmake');
const deliveryTool = path.join(import.meta.dirname, 'verify-delivery-package.cmake');
async function verify(out) {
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
    fs.mkdirSync(system, { recursive: true });
    const repository = path.join(out, 'repository');
    fs.mkdirSync(repository);
    // Physical runtime fixtures may use subsets. The publish gate must require all 13.
    const x64 = new Set(['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvwm.exe', 'ntmon.exe', 'nthook64.dll']);
    // Check every real release image before testing replacement and rollback.
    // Transactions need distinct bytes, hard links and real destination names.
    function stage(dir, name, expected) {
        assert.equal(hashFile(path.join(assets, name)), expected.toUpperCase(), name);
        const file = path.join(dir, name);
        fs.writeFileSync(file, Buffer.from(expected, 'hex'), {flag:'wx'});
        fs.copyFileSync(file, path.join(repository, name));
        return hashFile(file);
    }
    for (const row of rows) {
        const {Name, Machine} = row;
        const pe = fs.readFileSync(path.join(assets, Name));
        row.Sha256 = stage(system, Name, row.Sha256);
        assert.equal(Machine, x64.has(Name) ? 0x8664 : 0x14c, Name);
        assert.equal(pe.readUInt16LE(pe.readUInt32LE(60) + 4), Machine, Name);
    }
    const installed = path.join(out, 'installed');

    writeJson(path.join(pkg, manifestName), rows);
    for (const name of [manifestName,'release-manifest.json']) {
        assert.equal(hashFile(path.join(assets, name)), hashFile(manifest));
        fs.copyFileSync(path.join(pkg, manifestName), path.join(repository, name));
    }
    const license = 'nthook32-LICENSE.txt';
    fs.copyFileSync(path.join(assets,license), path.join(repository,license));
    const addons = path.join(out, 'addons');
    fs.mkdirSync(addons);
    const addonManifest = path.join(assets, 'addon-manifest.json');
    const inventory = JSON.parse(fs.readFileSync(addonManifest, 'utf8'));
    const {drivers, utilities} = inventory;
    for (const item of [...drivers, ...utilities]) {
        const {file} = item;
        assert.match(file, /^[a-zA-Z0-9_-]+[.][a-zA-Z0-9]+$/);
        item.sha256 = stage(addons, file, item.sha256);
    }
    const stagedManifest = path.join(addons, 'addon-manifest.json');
    writeJson(stagedManifest, inventory);
    fs.copyFileSync(stagedManifest, path.join(repository, 'addon-manifest.json'));
    fs.writeFileSync(path.join(out, 'addons.txt'), hashFile(stagedManifest));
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
    fs.copyFileSync(path.join(repository, 'WOW32.DLL'), wow);
    writeJson(path.join(pkg, manifestName), rows.filter(row => row.Name !== 'VJOY.DLL'));
    delivery(/Invalid product manifest/);
    writeJson(path.join(pkg, manifestName), rows);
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
    console.log(JSON.stringify({ phases, transactions }));
}
