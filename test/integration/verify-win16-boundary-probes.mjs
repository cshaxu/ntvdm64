import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, Case = 'discovery', PrebuiltProbe } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['Case', 'PrebuiltProbe']);
const observer = fs.realpathSync(Observer);
const packageRoot = fs.realpathSync(PackageRoot);
assert(['discovery', 'prebuilt-cbt', 'normal', 'mismatch'].includes(Case), 'Unknown Win16 boundary case');
const pinnedCbt = 'C133EEF5D498F91D2C06B80DB83DEA480129D2CECD24DFFC516141EBD8E4A7B6';
if (Case === 'prebuilt-cbt') assert(PrebuiltProbe && hashFile(PrebuiltProbe) === pinnedCbt, 'Prebuilt guest identity mismatch');
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const image = { discovery: 'DISCOVER', 'prebuilt-cbt': 'CBTPROB', normal: 'GENPROBE', mismatch: 'GENPROBE' }[Case];
const exe = path.join(out, image + '.EXE');
const testFiles = [exe];
const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes');

async function prepare() {
    if (Case === 'discovery') {
        const result = await runOwned(process.execPath, [path.join(repo, 'test/integration/prepare-guest-probes.mjs'),
            'win16', '--output-root', out, '--name', image], { stdout: path.join(out, 'prepare.txt'), timeout: 315000 });
        assert.equal(result.exit, 0, 'Discovery fixture preparation failed');
    } else if (Case === 'prebuilt-cbt') {
        fs.copyFileSync(PrebuiltProbe, exe, fs.constants.COPYFILE_EXCL);
        assert.equal(hashFile(exe), pinnedCbt, 'Copied guest identity mismatch');
    } else {
        const result = await buildFixture(['x86', 'wow-generic-' + Case], { stdout: path.join(out, 'build.txt') });
        assert.equal(result.exit, 0, 'Generic-call fixture build failed');
        const dll = path.join(out, 'GENHOST.DLL');
        fs.copyFileSync(path.join(cache, 'mine/generic.exe'), exe, fs.constants.COPYFILE_EXCL);
        fs.copyFileSync(path.join(cache, 'generic-' + Case, 'GENHOST.DLL'), dll, fs.constants.COPYFILE_EXCL);
        testFiles.push(dll);
    }
}

function readWords(bytes, offset, fields) {
    return Object.fromEntries(fields.map((name, index) => [name, bytes.readUInt16LE(offset + index * 2)]));
}

function discovery(bytes) {
    assert.equal(bytes.length, 18);
    assert.equal(bytes.toString('ascii', 0, 4), 'DSC1');
    const row = readWords(bytes, 4, ['errors', 'found', 'matched', 'queries', 'freed', 'properties', 'property_result']);
    const { found, ...counts } = row;
    assert(found, 'FindWindow did not find the native peer');
    assert.deepEqual(counts, { errors: 0, matched: 1, queries: 3, freed: 2, properties: 1, property_result: 65529 });
    return row;
}

function cbt(bytes) {
    const fields = ['phase', 'errors', 'created', 'queried', 'nested', 'vetoed', 'destroyed', 'unhooked', 'freed'];
    const rows = [];
    for (let offset = 0; offset + 22 <= bytes.length; ++offset) {
        if (bytes.toString('ascii', offset, offset + 4) !== 'CBT1') continue;
        rows.push(readWords(bytes, offset + 4, fields));
        offset += 21;
    }
    assert.deepEqual(rows.map(row => row.phase), [0, 1, 2, 4]);
    assert(rows.every(row => row.errors === 0), 'CBT guest reported errors');
    const expectations = [[2, 2, 1, 0, 2], [3, 3, 1, 1, 2], [4, 4, 1, 1, 3, 1, 1]];
    expectations.forEach((expected, index) => {
        assert.deepEqual(fields.slice(2, 2 + expected.length).map(name => rows[index + 1][name]), expected);
    });
    return rows;
}

function generic(bytes) {
    assert.equal(bytes.length, 54);
    const fields = ['phase', 'errors', 'pascalCalls', 'cdeclCalls', 'nestedCalls', 'freed', 'demandSelector'];
    const rows = Array.from({ length: 3 }, (_, phase) => {
        assert.equal(bytes.toString('ascii', phase * 18, phase * 18 + 4), 'GEN1');
        const row = readWords(bytes, phase * 18 + 4, fields);
        assert.equal(row.phase, phase);
        assert.equal(row.errors, 0);
        if (phase) assert.deepEqual([row.pascalCalls, row.cdeclCalls, row.nestedCalls], [3, 1, 1]);
        return row;
    });
    assert.equal(rows[2].freed, 3);
    return rows;
}

async function observe(stage, binary) {
    const tests = path.join(stage, 'tests');
    const report = path.join(out, 'observer.txt');
    const limit = Case === 'discovery' ? 40000 : 30000;
    const args = [path.join(binary, 'run16.exe'), Case === 'prebuilt-cbt' ? stage : tests, report, '--wait',
        path.join(tests, path.basename(exe)), '--observation-timeout-ms', String(limit)];
    const env = { ...process.env, TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' };
    if (Case === 'prebuilt-cbt') env.MVDM_WOW_WINDOW_TRACE_PATH = path.join(out, 'windows.txt');
    const inputFiles = [...testFiles, ...['run16.exe', 'ntvdm.exe', 'WOW32.DLL'].map(name => path.join(binary, name))];
    if (Case === 'discovery') {
        inputFiles.push(path.join(binary, 'KRNL386.EXE'), path.join(binary, 'USER.EXE'), path.join(out, 'peer.exe'),
            path.join(repo, 'test/integration/observation/win16_discovery_probe.asm'),
            path.join(repo, 'test/integration/observation/wow_discovery_peer.c'));
    }
    writeJson(path.join(out, 'inputs.json'), inputFiles.map(file => ({ path: file, sha256: hashFile(file) })));
    saveRuntimeManifest(stage, path.join(out, 'manifest.json'));

    const controller = new AbortController();
    let peer;
    const onSpawn = Case === 'discovery' ? pid => {
        const desktop = 'NTVDMConsoleTest-' + pid;
        peer = runOwned(path.join(out, 'peer.exe'), [desktop, tests], {
            stdout: path.join(out, 'peer.txt'), stderr: path.join(out, 'peer.err'),
            timeout: 35000, signal: controller.signal
        }).then(result => {
            writeJson(path.join(out, 'peer-process.json'), { ...result, desktop, tests });
            assert.equal(result.exit, 0, 'Discovery native peer did not complete');
        });
        peer.catch(error => controller.abort(error));
    } : undefined;
    try {
        const result = await runOwned(observer, args, {
            stdout: report + '.stdout', stderr: report + '.stderr', timeout: limit + 10000,
            env, signal: controller.signal, onSpawn
        });
        await peer;
        writeJson(path.join(out, 'observer-process.json'), { ...result, args });
        assert.equal(result.exit, 0, 'Observer failed');
        const text = fs.readFileSync(report, 'utf8');
        assert.match(text, /^result=exited\r?$/m);
        assert.match(text, /^exit=0x00000000\r?$/m);
    } finally {
        controller.abort();
        await peer?.catch(() => {});
    }
    const name = Case === 'discovery' ? 'RESULT.BIN' : image + '.BIN';
    const witness = [tests, stage].map(dir => path.join(dir, name)).find(file => fs.existsSync(file));
    assert(witness, 'Missing guest witness: ' + name);
    const bytes = fs.readFileSync(witness);
    fs.writeFileSync(path.join(out, 'guest-report.bin'), bytes);
    const read = Case === 'discovery' ? discovery : Case === 'prebuilt-cbt' ? cbt : generic;
    writeJson(path.join(out, 'guest-report.json'), read(bytes));
}

try {
    await prepare();
    await withPhysicalRuntimeStage(packageRoot, observer, observe,
        { testFiles, freshPackageIdentity: true, retireOwnedUsers: true });
    const witness = 'PASS original Win16 boundary ' + Case + ', guest receipt and normal exit';
    fs.writeFileSync(path.join(out, 'result.txt'), witness + '\n');
    fs.writeFileSync(path.join(out, 'result.exit'), '0\n');
    console.log(witness);
} catch (error) {
    fs.writeFileSync(path.join(out, 'failure.txt'), error.stack + '\n');
    fs.writeFileSync(path.join(out, 'result.exit'), '1\n');
    throw error;
}
