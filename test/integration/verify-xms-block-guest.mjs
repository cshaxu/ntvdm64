import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { prepareProbeBatch, probeScreens } from './dos/probe-batch.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest } from './observation/runtime-package.mjs';
import { withDosProbeSession } from './dos/probe-session.mjs';

const { PackageRoot, Observer, OutputRoot, Case = 'Boundaries' } = fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot'], ['Case']);
const scenarios = { Boundaries: 'XMS-BOUNDARIES-PASS', Existing: 'S35_XMS_ALLOC_MOVE_REALLOC_FREE_A20_OK',
    InvalidRange: null, InvalidDescriptor: null };
const selected = Case === 'All' ? Object.keys(scenarios) : [Case];
assert(selected.every(name => Object.hasOwn(scenarios, name)), 'Unknown XMS guest case');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
assert.equal((await buildFixture(['x86', 'guest-profiles'], { stdout: path.join(out, 'probe-build.log') })).exit, 0, 'XMS probe build failed');
const results = [];
const failures = [];
// The invalid probes terminate the worker. Only the two returning programs share it.
const groups = Case === 'All' ? [selected.slice(0, 2), ...selected.slice(2).map(name => [name])] : [selected];
await withDosProbeSession(PackageRoot, observer, async session => {
    for (const names of groups) {
        const name = names[0];
        try { results.push(...await runCase(session, names)); }
        catch (error) {
            const evidence = path.join(out, name, 'case-result.json');
            const receipt = fs.existsSync(evidence) ? JSON.parse(fs.readFileSync(evidence, 'utf8')) : { name };
            results.push({ ...receipt, passed: false, error: error.message });
            failures.push(error);
        }
    }
});
writeJson(path.join(out, 'result.json'), results);
if (failures.length) throw new AggregateError(failures, 'XMS guest verification failed');

async function runCase(session, names) {
    const [name] = names;
    const evidence = path.join(out, name);
    fs.mkdirSync(evidence);
    const inputs = names.map(id => ({ file: path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/profiles',
        'XMS-' + id + '.COM') }));
    const input = path.join(evidence, 'XMSCASE.COM');
    if (names.length === 1) fs.copyFileSync(inputs[0].file, input, fs.constants.COPYFILE_EXCL);
    const files = names.length === 1 ? [input] : prepareProbeBatch(evidence, 'XMSCASE.COM', inputs);
    const fault = !scenarios[name];
    const result = await session(files, async (root, bin) => {
        const manifest = path.join(evidence, 'runtime-manifest.json');
        saveRuntimeManifest(root, manifest);
        const cwd = path.join(root, 'tests');
        const report = path.join(evidence, 'observer.txt');
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(key)));
        Object.assign(env, { PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...privateDesktop, MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30' });
        const control = new AbortController();
        let stopped = false;
        const launch = runOwned(observer, [path.join(bin, 'run16.exe'), cwd, report, '--wait', path.join(cwd, 'XMSCASE.COM'),
            '--observation-timeout-ms', '60000'], { cwd: root, env, signal: control.signal, timeout: 75000,
            stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') })
            .then(receipt => ({ receipt }), error => ({ error })).finally(() => { stopped = true; });
        try {
            const worker = fault ? await verifyFailure(root, bin, cwd, evidence, manifest, () => stopped) : undefined;
            const { receipt, error } = await launch;
            if (error) throw error;
            const record = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            const screen = fs.readFileSync(report + '.console.txt', 'utf8');
            const exit = fault ? '0x0000042b' : '0x00000000';
            const summary = { name, expectedExit: exit, launcherExit: record.find(line => line.startsWith('exit='))?.slice(5),
                observerExit: receipt.exit, exited: record.includes('result=exited'), probeSha256: hashFile(input),
                packageSha256: hashFile(manifest), worker };
            writeJson(path.join(evidence, 'case-result.json'), summary);
            assert(receipt.exit === 0 && summary.exited && summary.launcherExit === exit,
                'Wrong launcher result for ' + name);
            if (fault) assert(!screen.includes('XMS-FAULT-RETURNED'), 'Failed transport returned to the guest');
            const screens = names.length === 1 ? [screen] : probeScreens(screen, names.length);
            return names.map((id, i) => {
                if (!fault) assert(screens[i].includes(scenarios[id]), 'Missing guest assertions for ' + id);
                return { ...summary, name: id, probeSha256: hashFile(inputs[i].file), passed: true };
            });
        } finally {
            if (!stopped) control.abort();
            await launch;
        }
    });
    console.log('PASS XMS guest ' + names.join(', '));
    return result;
}

async function waitUntil(check, stopped, timeout, error) {
    const deadline = Date.now() + timeout;
    do {
        const value = check();
        if (value) return value;
        if (stopped()) break;
        await delay(50);
    } while (Date.now() < deadline);
    throw new Error(error);
}

async function verifyFailure(root, bin, cwd, evidence, manifest, observeStopped) {
    await waitUntil(() => fs.existsSync(path.join(cwd, 'ENTER.DAT')), observeStopped, 30000,
        'Guest did not reach the failure handshake');
    const worker = path.join(bin, 'ntvdm.exe');
    const owned = runtimePackageUsers(observer, root).split(/\r?\n/).map(line => line.split('\t'))
        .filter(([, image]) => image?.toLowerCase() === worker.toLowerCase());
    assert.equal(owned.length, 1, 'Require one exact-stage worker at the failure handshake');
    const [pid] = owned[0];
    assert.match(pid, /^[1-9]\d*$/);
    const stdout = path.join(evidence, 'worker.stdout');
    const control = new AbortController();
    let stopped = false;
    const pinned = runOwned(observer, ['--wait-exact-process-exit', pid, worker], {
        cwd, signal: control.signal, timeout: 35000, stdout, stderr: path.join(evidence, 'worker.stderr')
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { stopped = true; });
    try {
        const pinnedRow = await waitUntil(() => fs.readFileSync(stdout, 'utf8').match(/^pinned pid=(\d+) created=([0-9a-f]{16})\r?$/im),
            () => stopped || observeStopped(), 10000, 'Observer failed to pin the worker before guest release');
        assert.equal(pinnedRow[1], pid);
        fs.writeFileSync(path.join(cwd, 'GO.DAT'), Buffer.alloc(0), { flag: 'wx' });
        const { receipt, error } = await pinned;
        if (error) throw error;
        assert.equal(receipt.exit, 0, 'Pinned worker did not report its exit');
        const exit = Number(fs.readFileSync(stdout, 'utf8').match(/^exit=(\d+)\r?$/m)?.[1]);
        const returned = fs.existsSync(path.join(cwd, 'AFTER.DAT'));
        const result = { pid: Number(pid), creationFileTime: pinnedRow[2], exit, returned,
            workerSha256: hashFile(worker), packageSha256: hashFile(manifest), entered: true };
        writeJson(path.join(evidence, 'worker-result.json'), result);
        assert(exit === 487 && !returned, 'Guest did not preserve INVALID_ADDRESS and no-return semantics');
        return result;
    } finally {
        if (!stopped) control.abort();
        await pinned;
    }
}
