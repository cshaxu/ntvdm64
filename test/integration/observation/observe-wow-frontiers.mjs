import { shortSlot } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import { spawnSync, privateDesktop, observerJob } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, hashFile, runOwned } from '../../support/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, requirePrivateDesktop,
    findWorkers, retirePhysicalRuntimeUsers, runtimePackageUsers, withPhysicalRuntimeStage } from './runtime-package.mjs';

const { Observer, WindowObserver, Prefix, PackageRoot, ProcessPackageRoot, GuestRoot, LogRoot,
    PostExitObservationMs = '0', VisibleDesktop = '0', WaitTarget = '0', Guests = 'WINMINE.EXE,SOL.EXE,WRITE.EXE' } =
    fixtureOptions(['Observer', 'WindowObserver', 'Prefix', 'PackageRoot', 'LogRoot'],
        ['ProcessPackageRoot', 'GuestRoot', 'PostExitObservationMs', 'VisibleDesktop', 'WaitTarget', 'Guests']);
assert.match(Prefix, /^[a-z0-9-]+$/i, 'Invalid prefix');
assert(/^\d+$/.test(PostExitObservationMs) && Number(PostExitObservationMs) <= 5000, 'Invalid post-exit observation time');
assert([VisibleDesktop, WaitTarget].every(value => ['0', '1'].includes(value)), 'Use 0 or 1 for boolean options');
const guests = Guests.toUpperCase().split(',');
assert(new Set(guests).size === guests.length &&
    guests.every(guest => ['WINMINE.EXE', 'SOL.EXE', 'WRITE.EXE', 'WINHELP.EXE'].includes(guest)), 'Invalid guest list');
const observer = fs.realpathSync(Observer);
const windowObserver = fs.realpathSync(WindowObserver);
const launch = fs.realpathSync(PackageRoot);
const source = fs.realpathSync(ProcessPackageRoot ?? launch);
const guestRoot = fs.realpathSync(GuestRoot ?? launch);
const sourceBinary = packageBinaryRoot(source);
const launchBinary = packageBinaryRoot(launch);
const visible = VisibleDesktop === '1';
const prefix = buildOwnedPath(path.join(LogRoot, Prefix));
for (const name of ['run16.exe', 'ntvdm.exe', 'ntsrv.exe']) {
    assert.equal(hashFile(path.join(sourceBinary, name)), hashFile(path.join(launchBinary, name)), 'Process package mismatch: ' + name);
}
const profile = path.join(source, 'SYSTEM.INI');
const profileHash = hashFile(profile);
if (!visible) requirePrivateDesktop(observer, prefix + '-environment.txt');

function snapshot(worker, launcher, binary) {
    const args = visible ? [worker] : [worker, 'NTVDMConsoleTest-' + launcher];
    const result = spawnSync(windowObserver, args, { encoding: 'utf8', timeout: 8000, maxBuffer: 4 * 1024 * 1024 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Window observation failed');
    const expectedImage = path.join(binary, 'ntvdm.exe').toLowerCase();
    assert(result.stdout.toLowerCase().startsWith('pid=' + worker + ' image=' + expectedImage + ' alive='),
        'Window sample did not come from the selected package worker');
    assert(!/open-desktop-error=/.test(result.stdout) &&
        (visible || !/enumeration-error=/.test(result.stdout)), 'Desktop inspection failed');
    return result.stdout.trimEnd();
}

function verifyWrite(samples) {
    const frames = fs.readFileSync(samples, 'utf8').split(/^sample-ms=/m).slice(1);
    assert.equal(frames.length, 4, 'WRITE requires all four observation samples');
    // snapshot() checks the worker PID and image on every sample.
    for (const frame of frames) {
        assert.match(frame, /^pid=\d+ image=[^\r\n]+ alive=1\r?$/m, 'WRITE worker not alive');
        for (const name of ['MSWRITE_MENU', 'MSWRITE_DOC', 'MSWRITE_PAGEINFO'])
            assert.match(frame, new RegExp('^window=[0-9A-Fa-f]+ class=' + name + ' visible=1 text=', 'm'),
                'WRITE startup missing visible ' + name);
        assert.doesNotMatch(frame, /The NTVDM CPU has encountered an illegal instruction/i);
    }
}

async function observeGuest(stage, binary, guest) {
    const stem = prefix + '-' + path.parse(guest).name.toLowerCase();
    const report = stem + '.txt';
    const samples = stem + '-windows.txt';
    assert(!fs.existsSync(report) && !fs.existsSync(samples), 'Use a fresh evidence prefix');
    const input = path.join(guestRoot === launch ? stage : guestRoot, guest);
    assert(fs.statSync(input).isFile(), 'Missing guest image: ' + guest);
    const env = { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32') };
    delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
    delete env.MVDM_OBSERVER_POST_EXIT_MS;
    if (!visible) Object.assign(env, privateDesktop);
    Object.assign(env, observerJob);
    if (Number(PostExitObservationMs)) env.MVDM_OBSERVER_POST_EXIT_MS = PostExitObservationMs;
    const args = [path.join(binary, 'run16.exe'), stage, report];
    if (WaitTarget === '1') args.push('--wait');
    args.push(input, '--observation-timeout-ms', '20000');
    const control = new AbortController();
    const started = Date.now();
    let launcher;
    let done = false;
    let failure;
    const completed = runOwned(observer, args, { env, cwd: stage, timeout: 33000, signal: control.signal,
        stdout: stem + '-observer.out', stderr: stem + '-observer.err', onSpawn: pid => { launcher = pid; } })
        .then(result => { assert.equal(result.exit, 0, 'Observer failed'); })
        .catch(error => { failure = error; })
        .finally(() => { done = true; });
    try {
        let worker;
        while (!done && Date.now() < started + 12000) {
            [worker] = findWorkers(observer, binary);
            if (worker && launcher) break;
            await Promise.race([completed, delay(100)]);
        }
        if (worker && launcher) {
            for (const offset of [4000, 8000, 12000, 16000]) {
                const remaining = started + offset - Date.now();
                if (remaining > 0) await Promise.race([completed, delay(remaining)]);
                if (done) break;
                const text = snapshot(worker, launcher, binary);
                fs.appendFileSync(samples, 'sample-ms=' + (Date.now() - started) + '\n' + text + '\n');
            }
        }
        await completed;
        if (failure) throw failure;
        if (guest === 'WRITE.EXE') verifyWrite(samples);
        const record = fs.readFileSync(report, 'utf8').split(/\r?\n/).filter(line => /^(result|exit)=/.test(line));
        assert(record.some(line => line.startsWith('result=')), 'Missing observation result');
        console.log('OBSERVED ' + guest + ' ' + record.join(' '));
    } finally {
        if (!done) {
            control.abort(new Error('Observation ended before observer completion'));
            await completed;
        }
    }
}

const owned = shortSlot.test(source);
if (owned) {
    const marker = JSON.parse(fs.readFileSync(path.join(source, '.ntvdm64-test-stage.json'), 'utf8'));
    const stage = { root: source, source: marker.source };
    assertNoConflictingPackageBroker(observer, path.join(sourceBinary, 'ntsrv.exe'));
    for (const guest of guests) {
        assert.equal(runtimePackageUsers(observer, source), '', 'Existing stage user; no test ownership');
        try {
            await observeGuest(source, sourceBinary, guest);
        } finally {
            retirePhysicalRuntimeUsers(stage, observer);
        }
    }
} else {
    for (const guest of guests) {
        await withPhysicalRuntimeStage(source, observer, (stage, binary) => {
            assert.equal(runtimePackageUsers(observer, stage), '', 'Package already in use');
            return observeGuest(stage, binary, guest);
        },
            { retireOwnedUsers: true });
    }
}
assert.equal(hashFile(profile), profileHash, 'Source profile changed');
