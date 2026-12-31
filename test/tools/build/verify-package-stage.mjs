// @tool-integration shared
import test from 'node:test';
import { packageComponents, readPackageManifest } from '../../support/package-manifest.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { capturedTool, spawnSync } from '../../support/integration-process.mjs';
import { claim, identity, withScratchDirectory } from '../../support/output-path.mjs';
import { hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { packageBinaryRoot, releaseRuntimeStage, inspectPhysicalRuntimeStage } from '../../integration/observation/runtime-package.mjs';
import { lendPackage, stagePackage, withWowProfile } from '../../integration/observation/stage-package.mjs';

const assets = path.join(repo, 'assets/release');
test('staging layout, occupied slots and abandoned owner recovery', () =>
    withScratchDirectory('package-stage', verify));

async function verify(out) {
    const manifest = path.join(assets, 'release-manifest.json');
    const rows = readPackageManifest(manifest);
    const pkg = path.join(out, 'package');
    const system = path.join(pkg, 'system32');
    const manifestName = 'product-system32-manifest.json';
    const markerName = '.ntvdm64-test-stage.json';
    fs.mkdirSync(system, { recursive: true });
    for (const row of rows) fs.copyFileSync(path.join(assets, row.Name), path.join(system, row.Name));
    fs.copyFileSync(manifest, path.join(pkg, manifestName));
    // Two batches have identically named components but distinct bytes.
    // Lending must preserve the directory and file identities across restore.
    const second = path.join(out, 'other');
    fs.mkdirSync(path.join(second, 'system32'), {recursive:true});
    const launcher = root => path.join(root, 'system32', 'run16.exe');
    fs.writeFileSync(launcher(second), 'other build');
    const originals = [pkg, second].map(root => [identity(root), hashFile(launcher(root))]);
    const check = (root, index) => assert.deepEqual([identity(root), hashFile(launcher(root))], originals[index]);
    const a = lendPackage(pkg);
    let b;
    try {
        b = lendPackage(second);
        assert.notEqual(a.root, b.root);
        for (const root of [a.root, b.root]) assert.match(path.basename(root), /^winnt(?:[1-9]|1[0-5])?$/);
        check(a.root, 0);
        check(b.root, 1);
    } finally {
        try {
            a.restore();
            check(pkg, 0);
            if (b) check(b.root, 1);
        } finally { b?.restore(); }
    }
    check(second, 1);
    await wowOwnership(system);
    const invalid = path.join(out, 'invalid.exe');
    fs.writeFileSync(invalid, 'not an image');
    fs.copyFileSync(path.join(assets, 'run16.exe'), path.join(out, 'run16.exe'));
    const read = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
    // No executable is launched from these private fixture directories.
    const slotRoot = path.join(out, 'slots');
    fs.mkdirSync(slotRoot);
    const vacant = () => '';
    function stagePhysicalRuntime(source, options) {
        return stagePackage(source, { ...options, slotRoot }, (root, previous) => {
            assert.equal(inspectPhysicalRuntimeStage(root, slotRoot).source, previous);
            return true;
        });
    }
    async function withStage(source, options, check, remove = true) {
        const stage = stagePhysicalRuntime(source, options);
        try { await check(stage.root, stage); }
        finally { releaseRuntimeStage(stage, vacant, remove); }
        assert.equal(fs.existsSync(stage.root), !remove);
    }
    function rejects(options, source = pkg) {
        let stage;
        try { stage = stagePhysicalRuntime(source, options); }
        catch (error) {
            assert(error.code === 'ENOENT' || error.code === 'ERR_ASSERTION', error.message);
            return;
        }
        releaseRuntimeStage(stage, vacant, true);
        assert.fail('Unexpected stage success: ' + JSON.stringify(options));
    }
    {
        // Simulate owner exit by closing its exclusive lease but keeping its receipt.
        const sample = path.join(out, 'restage');
        fs.mkdirSync(sample);
        const payload = path.join(sample, 'run16.exe');
        fs.writeFileSync(payload, 'long first payload');
        fs.writeFileSync(path.join(sample, 'guest.com'), 'input');
        fs.writeFileSync(path.join(sample, 'obsolete'), 'obsolete');
        const first = path.join(slotRoot, '0');
        const owner = claim(first, 'runtime');
        assert(owner);
        let fileId;
        try {
            fs.cpSync(sample, first, { recursive: true });
            const source = fs.realpathSync(sample);
            const binaries = [{ name: 'run16.exe', sha256: hashFile(payload).toUpperCase() }];
            writeJson(path.join(first, markerName), { schema: 1, source, binaries });
            owner.save({ id: identity(first), source, files: fs.readdirSync(first) });
            fileId = fs.statSync(path.join(first, 'run16.exe'), { bigint: true }).ino;
            fs.writeFileSync(path.join(first, 'temporary'), 'left by interrupted guest');
            await withStage(sample, { runtimeImages: ['run16.exe'] }, root => assert.notEqual(root, first));
        } finally { owner.release(true); }
        fs.unlinkSync(path.join(sample, 'obsolete'));
        for (const text of ['new', 'x']) {
            fs.writeFileSync(payload, text);
            const check = root => {
                assert.equal(root, first);
                const image = path.join(root, 'run16.exe');
                const guest = path.join(root, 'guest.com');
                assert.equal(fs.readFileSync(guest, 'utf8'), 'input');
                if (text === 'new') fs.writeFileSync(guest, 'dirty');
                assert.equal(fs.statSync(image, { bigint: true }).ino, fileId);
                assert.equal(fs.readFileSync(image, 'utf8'), text);
                assert(!fs.existsSync(path.join(root, 'obsolete')));
                assert(!fs.existsSync(path.join(root, 'temporary')));
                if (text === 'new') assert.equal(spawnSync(path.join(process.env.SystemRoot, 'System32', 'attrib.exe'), ['+H', image], capturedTool).status, 0);
                fs.writeFileSync(path.join(root, 'temporary'), 'temporary');
            };
            await withStage(sample, { runtimeImages: ['run16.exe'] }, check, text !== 'new');
            assert(!fs.existsSync(path.join(first, 'temporary')));
        }
        console.log('PASS occupied and abandoned slot, same file ID, truncation and obsolete file removal');


    }

    for (const name of ['builds', 'logs', 'logs2', 'empty']) fs.mkdirSync(path.join(pkg, name));
    const hidden = path.join(pkg, 'hidden.txt');
    fs.writeFileSync(hidden, 'hidden input');
    const attr = spawnSync(path.join(process.env.SystemRoot, 'System32', 'attrib.exe'), ['+H', hidden], capturedTool);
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
        assert.throws(() => releaseRuntimeStage({ ...stage, source: out }, vacant, true), /owner mismatch/);
        const executable = path.join(packageBinaryRoot(root), 'ntsrv.exe');
        const occupied = dir => { assert.equal(dir, root); return '42\t' + executable; };
        assert.throws(() => releaseRuntimeStage(stage, occupied, true), /still has running processes/);
        assert.equal(hashFile(executable), hashFile(path.join(system, 'ntsrv.exe')));
    });
    console.log('PASS unchanged physical copies and source hashes');

    // The layout cases need only the smallest supported manifest, including
    // the five real marker images and WOW32.DLL for the collision checks.
    const layout = rows.filter(row => packageComponents.slice(0, 10).includes(row.Name));
    assert.equal(layout.length, 10);
    for (const row of rows) if (!layout.includes(row)) fs.unlinkSync(path.join(system, row.Name));
    // The real 13-image transfer above already compared every byte.
    // Subsequent collision and layout checks need only distinct content.
    for (const row of layout) {
        const file = path.join(system, row.Name);
        fs.writeFileSync(file, Buffer.from(row.Sha256, 'hex'));
        row.Sha256 = hashFile(file);
    }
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

    console.log('PASS occupied stage refusal and cleanup after release');
}

async function wowOwnership(system) {
    const ini = 'PROGMAN.INI', reg = 'NTVDM.REG';
    const profile = path.join(system, ini), overlay = path.join(system, reg);
    const error = new Error('cancelled');
    await assert.rejects(withWowProfile(create => create(system, reg)), /Missing WOW registry commit/);
    assert(!fs.existsSync(overlay));
    await assert.rejects(withWowProfile(create => create(system, ini, {})), TypeError);
    assert(!fs.existsSync(profile));
    await assert.rejects(withWowProfile(async create => {
        create(system, ini, 'owned');
        await assert.rejects(withWowProfile(other => other(system, ini, 'other')), {code:'EEXIST'});
        await withWowProfile(other => {
            other(system, reg);
            const temp = overlay + '.new';
            fs.writeFileSync(temp, fs.readFileSync(overlay, 'ascii') + ';NTVDM64-OVERLAY-V1\r\n');
            fs.renameSync(temp, overlay);
        });
        assert.equal(fs.readFileSync(profile, 'ascii'), 'owned');
        throw error;
    }), e => e === error);
    assert(!fs.existsSync(profile) && !fs.existsSync(overlay));
    for (const name of [ini, reg]) {
        const file = path.join(system, name);
        await assert.rejects(withWowProfile(create => {
            create(system, name, 'new');
            fs.writeFileSync(file + '.new', 'foreign');
            fs.renameSync(file + '.new', file);
            throw error;
        }), e => e instanceof AggregateError && e.errors[0] === error && e.errors.length === 2);
        assert.equal(fs.readFileSync(file, 'ascii'), 'foreign');
        fs.unlinkSync(file);
    }
}
