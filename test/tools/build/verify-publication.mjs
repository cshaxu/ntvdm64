// @tool-integration isolated: independent publication and rollback transactions
import test from 'node:test';
import { malformedManifests } from '../../support/manifest-vectors.mjs';
import { cmake } from '../../support/cmake.mjs';
import { parsePackageManifest } from '../../support/package-manifest.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { capturedTool, spawnSync } from '../../support/integration-process.mjs';
import { checkedPath, withScratchDirectory } from '../../support/output-path.mjs';
import { runOwned, ownedTimes, hashBytes, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

test('package validation and independent publication rollback', async () => {
    assert(fs.statSync(tool).isFile(), 'Missing ntvdm-stage build input');
    await withScratchDirectory('publication', verify);
});

const assets = path.join(repo, 'assets/release/core');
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
    // Keep both exit paths of the single-image command. All other input
    // combinations exercise the same machine() in one native invocation.
    const inspections = [];
    const originals = new Map();
    for (const [arch, wrong, name] of [['x86', 'x64', 'ntvdm.exe'], ['x64', 'x86', 'run16.exe']]) {
        const input = path.join(assets, name);
        originals.set(name, fs.readFileSync(input));
        const copy = path.join(out, name);
        if (arch === 'x64') success('--machine', arch, input);
        else inspections.push(arch, input);
        fs.writeFileSync(copy, originals.get(name), {flag:'wx'});
        inspections.push(wrong, input, arch, copy);
    }
    const originalImage = originals.get('ntvdm.exe');
    const pe = originalImage.readUInt32LE(60);
    const header = originalImage.subarray(0, pe + 24 + originalImage.readUInt16LE(pe + 20));
    for (const kind of ['empty', 'signature', 'offset', 'magic']) {
        // Retain the DOS, COFF and complete optional headers. No sections
        // are read by check_machine, including on the bad-magic path.
        const bytes = Buffer.from(header);
        if (kind === 'signature') bytes[0] = 0;
        if (kind === 'offset') bytes.writeInt32LE(0x7fffffff, 60);
        if (kind === 'magic') bytes.writeUInt16LE(0, bytes.readUInt32LE(60) + 24);
        const invalid = path.join(out, kind + '.exe');
        fs.writeFileSync(invalid, kind === 'empty' ? Buffer.alloc(0) : bytes);
        inspections.push('x86', invalid);
    }
    // ERROR_BAD_EXE_FORMAT for each bad image and ERROR_FILE_NOT_FOUND for absence.
    inspections.push('x86', path.join(out, 'missing.exe'));
    assert.deepEqual(success('--machines', ...inspections).split(/\s+/).map(Number),
        [0, 193, 0, 193, 0, 193, 193, 193, 193, 2]);
    assert.equal(native('--machine', 'arm64', path.join(assets, 'ntvdm.exe')).status, 87);
    console.log('PASS machine and malformed images');
    finish('machine');

    const manifest = path.join(assets, 'manifest.json');
    const raw = fs.readFileSync(manifest);
    const baseline = raw.toString('utf8').replace(/^\uFEFF/, '');
    const rows = parsePackageManifest(raw);
    const lines = success('--manifest', manifest).split(/\r?\n/);
    assert.equal(lines.length, rows.length);
    for (const row of rows) assert(lines.includes([row.Name, row.Machine, row.Sha256].join(' ')));
    const trial = path.join(out, 'manifest.json');
    for (const omit of [['VCDEX.DLL', 'NTVDMD.DLL', 'VJOY.DLL'], ['NTVDMD.DLL', 'VJOY.DLL'], ['VJOY.DLL']]) {
        const subset = rows.filter(row => !omit.includes(row.Name));
        writeJson(path.join(out, 'manifest-' + subset.length + '.json'), subset);
    }
    fs.writeFileSync(path.join(out, 'manifest-13.json'), '\uFEFF' + baseline);
    const vectors = malformedManifests(baseline, rows);
    // The last byte fails after the parser has collected every valid row.
    // Exercise the actual command's exit and output handling at that boundary.
    fs.writeFileSync(trial, vectors.trailing);
    const rejected = native('--manifest', trial);
    assert.notEqual(rejected.status, 0);
    assert.equal(rejected.stdout, '');
    const output = path.join(out, 'manifest.rows');
    assert(!fs.existsSync(output), 'Malformed manifest wrote rows: trailing');
    const names = Object.keys(vectors).filter(name => name !== 'trailing');
    for (const name of names) fs.writeFileSync(path.join(out, name + '.json'), vectors[name]);
    const supported = spawnSync(cmake, ['-Daction=supported', fixtureRoot, '-Dreject=' + names.join(';'), '-P', deliveryTool],
        { ...capturedTool, encoding: 'utf8', timeout: 10000 });
    if (supported.error) throw supported.error;
    assert.equal(supported.status, 0, supported.stderr);
    assert.equal(supported.stdout, '', 'Malformed manifest emitted rows');
    assert.equal(supported.stderr.trim(), names.join(';'), 'Missing manifest rejection');
    console.log('PASS manifest fields, supported component sets, BOM and malformed manifests');
    finish('manifest');

    const pkg = path.join(out, 'package');
    const system = path.join(pkg, 'system32');
    const manifestName = 'product-system32-manifest.json';
    fs.mkdirSync(system, { recursive: true });
    const repository = path.join(out, 'repository');
    const core = path.join(repository,'core');
    fs.mkdirSync(core,{recursive:true});
    // Physical runtime fixtures may use subsets. The publish gate must require all 13.
    const x64 = new Set(['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvwm.exe', 'ntmon.exe', 'nthook64.dll']);
    // Check every real release image before testing replacement and rollback.
    // Transactions need distinct bytes, hard links and real destination names.
    function stage(dir, name, bytes) {
        for (const root of [dir, dir === system ? core : repository]) fs.writeFileSync(path.join(root, name), bytes, {flag:'wx'});
        return hashBytes(bytes);
    }
    for (const row of rows) {
        const {Name, Machine} = row;
        const pe = fs.readFileSync(path.join(assets, Name));
        // One post-inspection read checks both immutability and the release digest.
        const original = originals.get(Name.toLowerCase());
        if (original) assert(pe.equals(original), 'Machine probe changed ' + Name);
        assert.equal(hashBytes(pe), row.Sha256.toUpperCase(), Name);
        row.Sha256 = stage(system, Name, Buffer.from(row.Sha256, 'hex'));
        assert.equal(Machine, x64.has(Name) ? 0x8664 : 0x14c, Name);
        assert.equal(pe.readUInt16LE(pe.readUInt32LE(60) + 4), Machine, Name);
    }
    const installed = path.join(out, 'installed');

    const complete = JSON.stringify(rows);
    function writeManifest(data) {
        fs.writeFileSync(checkedPath(path.join(pkg, manifestName)), data);
        fs.writeFileSync(path.join(out, 'built.txt'), hashBytes(data));
    }
    writeManifest(complete);
    fs.writeFileSync(path.join(core, 'manifest.json'), complete, {flag:'wx'});
    const license = 'nthook32-LICENSE.txt';
    fs.copyFileSync(path.join(assets,license), path.join(core,license));
    const addons = path.join(out, 'addons');
    const members = [], drivers = [];
    let stamps = '';
    for (const folder of ['addon.drivers','addon.tools','addon.vdmboot']) {
        for (const base of [addons,repository]) fs.mkdirSync(path.join(base,folder),{recursive:true});
        const file = folder + '/manifest.json';
        const inventory = JSON.parse(fs.readFileSync(path.join(assets,'..',file)));
        members.push(file);
        for (const item of inventory.drivers ?? inventory.utilities) {
            assert.match(item.file, /^[a-zA-Z0-9_-]+[.][a-zA-Z0-9]+$/);
            const member = folder + '/' + item.file;
            members.push(member);
            item.sha256 = stage(addons, member, Buffer.from(item.sha256, 'hex'));
            if (inventory.drivers) drivers.push({...item,file:member});
        }
        stamps += stage(addons,file,JSON.stringify(inventory)).toLowerCase();
    }
    const pair = ['VDMBOOT.COM','VDMFAT.DLL'];
    for (const file of pair) fs.copyFileSync(path.join(addons,'addon.vdmboot',file),path.join(system,file));
    fs.writeFileSync(path.join(out, 'addons.txt'), hashBytes(stamps).toLowerCase());
    const inventoryArg = '-Daddons=' + members.sort().join(';');
    const transactions = [];
    async function delivery(failure, action = 'verify') {
        const begin = performance.now();
        const before = {...ownedTimes};
        const result = await runOwned(cmake, ['-Daction=' + action, fixtureRoot, inventoryArg, '-P', deliveryTool], {});
        const costs = Object.fromEntries(['spawnMs','lifetimeMs','drainMs'].map(k => [k, Math.round(ownedTimes[k] - before[k])]));
        transactions.push({ action, ...costs, expected: failure?.source ?? 'success', elapsedMs: Math.round(performance.now() - begin) });
        if (!failure) return assert.equal(result.exit, 0, result.stderr);
        assert.notEqual(result.exit, 0);
        assert.match(result.stderr, failure);
        return result.stdout;
    }
    const recovery = await delivery(/Runtime recovery requires a missing directory/, 'recover');
    assert.match(recovery, /Testing second recovery/);
    assert(fs.existsSync(path.join(installed, 'system32/COMMAND.COM')));
    const boot = pair.map(name => path.join(installed,'system32',name));
    for (const file of boot) assert.equal(hashFile(file),hashFile(path.join(repository,'addon.vdmboot',path.basename(file))));
    for (const file of members) {
        const target = path.join(installed,'system32',path.basename(file));
        if (!pair.includes(path.basename(file)) && fs.existsSync(target))
            assert.notEqual(hashFile(target),hashFile(path.join(repository,file)),file);
    }
    fs.appendFileSync(boot[1],'changed');
    await delivery(/VDMFAT/i);
    fs.copyFileSync(path.join(system,pair[1]),boot[1]);
    const wow = path.join(system, 'WOW32.DLL');
    fs.unlinkSync(wow);
    await delivery(/WOW32[.]DLL/);
    fs.copyFileSync(path.join(system, 'nthook32.dll'), wow);
    await delivery(/Hash mismatch/);
    fs.copyFileSync(path.join(core, 'WOW32.DLL'), wow);
    writeManifest(JSON.stringify(rows.filter(row => row.Name !== 'VJOY.DLL')));
    await delivery(/Invalid product manifest/);
    writeManifest(complete);
    fs.appendFileSync(path.join(installed, 'system32/ntsrv.exe'), 'changed');
    await delivery(/Hash mismatch/);
    // Force the second runtime write to fail after the repository committed.
    const [first, second] = rows.map(row => row.Name);
    const staged = path.join(core, first);
    const addon = path.join(repository, drivers[0].file);
    const candidate = drivers[0].sha256;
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
    for (const file of boot) fs.unlinkSync(file);
    await delivery(/Publication failed/, 'split');
    for (const file of boot) assert(!fs.existsSync(file),file);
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
        await delivery(null, 'restore');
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
