import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const defaults = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe'];
const options = fixtureOptions(['PackageRoot', 'BuildRoot'], ['Observer', 'VisibleDesktop', 'Rounds', 'CaptureFault',
    'NoTrace', 'DialogWaitMs', 'ExternalWindows', 'RuntimeImages', 'CompilerDriver']);
for (const option of ['VisibleDesktop', 'CaptureFault', 'NoTrace']) {
    assert(options[option] === undefined || ['1', '0'].includes(options[option]), option + ' requires 0 or 1');
}
const visible = options.VisibleDesktop === '1';
const observer = fs.realpathSync(options.Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
function integer(value, fallback, min, max) {
    const number = Number(value ?? fallback);
    assert(Number.isInteger(number) && number >= min && number <= max, 'Option value outside permitted range');
    return number;
}
const rounds = integer(options.Rounds, 1, 1, 32);
const waitMs = integer(options.DialogWaitMs, 10000, 10000, 120000);
const external = integer(options.ExternalWindows, 0, 0, 300);
const observationMs = Math.max(60000 + (rounds - 1) * 15000, (rounds * 2 + 1) * waitMs);
assert(visible ? options.Observer && observationMs <= 600000 : rounds === 1,
    'Repeated or visible Options requires a process-bound observer within its deadline');
assert(!external || rounds >= 3, 'External window measurement requires at least three rounds');
const runtimeImages = options.RuntimeImages?.split(',') ?? defaults;
assert(runtimeImages.every(item => defaults.includes(item)), 'Unsupported runtime image');
const out = freshEvidence('BuildRoot', ['--build-root', options.BuildRoot]);
const built = await runOwned(process.execPath, [path.join(repo, 'test/integration/prepare-guest-probes.mjs'),
    'wow-app', '--output-root', out, '--name', 'sol-options'], { stdout: path.join(out, 'prepare.log'), timeout: 300000 });
assert.equal(built.exit, 0, 'Guest probe preparation failed');
const probe = path.join(out, 'probe.exe');
const report = path.join(out, 'probe.txt');
function capture(name, extra = {}) {
    return { stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr'), ...extra };
}

await withPhysicalRuntimeStage(options.PackageRoot, observer, async (runtime, binary) => {
    saveRuntimeManifest(runtime, path.join(out, 'manifest.json'));
    const env = { ...process.env, TEMP: runtime, TMP: runtime,
        PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'), MVDM_SOL_EXTERNAL_WINDOWS: String(external),
        MVDM_WOW_SOL_DIALOG_WAIT_MS: String(waitMs) };
    if (options.CaptureFault === '1') delete env.MVDM_WOW_SOL_OPTIONS_NO_DEBUG;
    else env.MVDM_WOW_SOL_OPTIONS_NO_DEBUG = '1';
    for (const [key, name] of [
        ['MVDM_WOW_WINDOW_TRACE_PATH', 'windows'], ['MVDM_WOW_DIALOG_PROCEDURE_TRACE_PATH', 'dialog-procedures'],
        ['MVDM_WOW_DIALOG_CREATE_TRACE_PATH', 'dialog-creates'], ['MVDM_WOW_CALLPROC_TRACE_PATH', 'callproc']
    ]) {
        if (options.NoTrace === '1') delete env[key];
        else env[key] = path.join(out, name + '.txt');
    }
    if (!visible) {
        // The native probe owns the private desktop and the application process.
        const result = await runOwned(probe, [runtime, report], capture('probe', { env, timeout: 140000 }));
        writeJson(path.join(out, 'probe-process.json'), result);
        assert.equal(result.exit, 0, 'SOL Options probe failed');
        assert.match(fs.readFileSync(report, 'utf8'), /PASS SOL Options command, modal dialog, close and parent recovery/);
        return;
    }
    delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
    const controller = new AbortController();
    const log = path.join(out, 'observer.txt');
    let completed = false;
    const launch = runOwned(observer, [path.join(binary, 'run16.exe'), runtime, log, '--wait', path.join(runtime, 'SOL.EXE'),
        '--observation-timeout-ms', String(observationMs)], capture('observer', {
        env, signal: controller.signal, timeout: observationMs + 5000
    })).then(result => {
        return { result };
    }, error => ({ error })).finally(() => { completed = true; });
    try {
        const worker = path.join(binary, 'ntvdm.exe').toLowerCase();
        const deadline = Date.now() + 10000;
        let workerPid;
        do {
            const active = spawnSync(observer, ['--package-users', runtime],
                { windowsHide: true, encoding: 'utf8', timeout: 10000 });
            assert.equal(active.status, 0, 'Owned runtime observation failed');
            const row = active.stdout.split(/\r?\n/).map(line => line.split('\t'))
                .find(([, image]) => image?.toLowerCase() === worker);
            workerPid = row?.[0];
            if (workerPid || completed) break;
            await delay(50);
        } while (Date.now() < deadline);
        assert(workerPid && /^[1-9]\d*$/.test(workerPid), 'No worker in this owned runtime');
        const attached = await runOwned(probe, ['attach-pid', workerPid, report, String(rounds)],
            capture('probe', { env, timeout: observationMs }));
        writeJson(path.join(out, 'probe-process.json'), attached);
        assert.equal(attached.exit, 0, 'SOL Options attached probe failed');
        if (env.MVDM_SOL_SAMPLE_PC) {
            const expected = path.join(binary, 'WOW32.DLL').toLowerCase();
            assert(fs.readFileSync(report, 'utf8').split(/\r?\n/).some(line =>
                line.trim().toLowerCase() === 'sol module-path: module=wow32.dll path=' + expected),
            'Loaded WOW32 path differs from the owned runtime');
        }
        const { result, error } = await launch;
        if (error) throw error;
        fs.writeFileSync(path.join(out, 'observer-exit.txt'), String(result.exit) + '\n');
        assert.equal(result.exit, 0, 'SOL Options launcher did not complete');
        const observed = fs.readFileSync(log, 'utf8');
        assert(/^result=exited\r?$/m.test(observed) && /^exit=0x00000000\r?$/m.test(observed), 'SOL did not exit normally');
    } finally {
        if (!completed) controller.abort();
        await launch;
    }
}, { runtimeImages, freshPackageIdentity: true, retireOwnedUsers: true });
fs.writeFileSync(path.join(out, 'result.txt'), 'PASS SOL Options modal route and launcher completion\n');
console.log('PASS SOL Options modal route and launcher completion');
