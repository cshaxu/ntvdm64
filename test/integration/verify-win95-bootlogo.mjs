import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { bootLogoSampler } from './observation/win95-bootlogo-sampling.mjs';
import { runtimePackageUsers, saveRuntimeManifest, verifiedPackageManifest, withPhysicalRuntimeStage }
    from './observation/runtime-package.mjs';
import { prepareGuestProbeCopy, removeGuestProbeCopy } from './prepare-guest-probe-copy.mjs';
import { runGuestCommand } from './run-prepared-windows-desktop.mjs';

const { RuntimeRoot, InstallSource, ProbeInstallRoot, AddonBuildRoot, Logo, Observer, GuestObserver,
    WorkerBuildRoot, NativeLayout, OutputRoot, LogoCase = 'Enabled' } = fixtureOptions(
    ['RuntimeRoot', 'InstallSource', 'ProbeInstallRoot', 'AddonBuildRoot', 'Logo', 'Observer',
        'GuestObserver', 'WorkerBuildRoot', 'NativeLayout', 'OutputRoot'], ['LogoCase']);
assert(['Enabled', 'Missing', 'Invalid', 'Disabled'].includes(LogoCase), 'Unknown Win95 boot logo case');
const runtime = fs.realpathSync(RuntimeRoot);
const source = fs.realpathSync(InstallSource);
const observer = fs.realpathSync(Observer);
const guestObserver = fs.realpathSync(GuestObserver);
const release = path.join(repo, 'assets/release');
const driver = path.join(AddonBuildRoot, 'w9xcore.sys');
const input = verifiedPackageManifest(runtime).find(row => row.name.toLowerCase() === 'ntvdm.exe');
assert(input && input.sha256.toUpperCase() === hashFile(path.join(WorkerBuildRoot, 'ntvdm.exe')),
    'Worker MAP and layout must describe the build input of the selected package');
const logoSha256 = hashFile(Logo);
assert.equal(logoSha256, 'D955E60ED9BFF8056DC3829832DE7AB35CCD33752DB4481287B4B1CA9524C62F',
    'Expected the documented Win95 boot logo fixture');
const driverSha256 = hashFile(driver);
assert.equal(driverSha256, hashFile(path.join(release, 'w9xcore.sys')), 'Driver listing must match released w9xcore.sys');

const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const at = name => path.join(out, name);
const task = at('guest');
const destination = path.resolve(ProbeInstallRoot);
const patch = path.join(destination, 'PATCH');
const logoPath = path.join(patch, 'LOGO.SYS');
const logPath = path.join(patch, 'OBS95.LOG');
const preflight = await runOwned(observer, ['--environment-check', '9', at('environment.txt')],
    { stdout: at('environment.stdout'), timeout: 15000 });
assert.equal(preflight.exit, 0, 'Win95 desktop/audio environment unavailable: ' + at('environment.txt'));
for (const [file, name] of [
    [Logo, 'LOGO.SYS'], [path.join(WorkerBuildRoot, 'ntvdm.exe.map'), 'current-worker.map'], [NativeLayout, 'layout.json'],
    [path.join(AddonBuildRoot, 'w9xcore-sys.lst'), 'w9xcore-sys.lst'], [driver, 'w9xcore.sys']
]) fs.copyFileSync(file, at(name), fs.constants.COPYFILE_EXCL);
writeJson(at('inputs.json'), { inputSha256: input.sha256, mapSha256: hashFile(at('current-worker.map')),
    layoutSha256: hashFile(at('layout.json')), logoSha256, driverSha256, listingSha256: hashFile(at('w9xcore-sys.lst')),
    guestObserverSha256: hashFile(guestObserver) });
const samplerBuild = await buildFixture(['x64', 'win95-bootlogo-snapshot'], { stdout: at('sampler-build.txt') });
assert.equal(samplerBuild.exit, 0, 'Cannot build Win95 sampler: ' + at('sampler-build.txt'));
const sampler = bootLogoSampler(path.join(repo, 'build/.ninja/fixtures-x64/win95-bootlogo-snapshot.exe'), at);

let copy;
try {
    copy = await prepareGuestProbeCopy({ Version: '95', InstallSource: source, InstallRoot: destination, OutputRoot: task,
        DriverImage: path.join(release, 'MLTITASK.386'), InstanceDriver: path.join(release, 'INSIGNIA.386') });
    for (const file of [logoPath, logPath]) fs.rmSync(file, { force: true });
    if (LogoCase === 'Enabled') fs.copyFileSync(at('LOGO.SYS'), logoPath, fs.constants.COPYFILE_EXCL);
    if (LogoCase === 'Invalid' || LogoCase === 'Missing') fs.writeFileSync(logoPath, Buffer.from([1, 2, 3]), { flag: 'wx' });
    await runGuestCommand('prepare-test-inputs', ['-GuestPatch', destination, copy.Task,
        path.join(release, 'w9xcore.sys'), 'w9xcore.sys'], out, 'stage-driver.txt');
    await runGuestCommand('select-guest-launch', [destination, copy.Task, '95', '0', '0', 'install'], out, 'launch.txt');
    if (LogoCase === 'Missing') fs.unlinkSync(logoPath);
    const config = path.join(patch, 'CONFIG.NT');
    const lines = fs.readFileSync(config, 'latin1').split(/\r?\n/).filter(line => /^device=.*\\w9xcore\.sys\b/i.test(line));
    const expected = 'device=' + path.join(patch, 'w9xcore.sys') + ' /ROOT=' + destination +
        (LogoCase === 'Disabled' ? '' : ' /LOGO=' + logoPath);
    assert.deepEqual(lines.map(line => line.toLowerCase()), [expected.toLowerCase()], 'Wrong owned /ROOT or /LOGO');
    assert.equal(hashFile(path.join(patch, 'w9xcore.sys')), driverSha256, 'Owned compat95 driver differs');
    fs.copyFileSync(config, at('CONFIG.NT'));
    await runGuestCommand('prepare-test-inputs', ['-GuestPatch', destination, copy.Task, guestObserver, 'DSP95.EXE'],
        out, 'stage-witness.txt');
    const win = path.join(destination, 'WIN.INI');
    const ini = await runOwned(path.join(release, 'INI.EXE'),
        [win, at('WIN.INI.candidate'), 'set', 'windows', 'run', path.join(patch, 'DSP95.EXE')],
        { stdout: at('win-ini.txt'), timeout: 15000 });
    assert.equal(ini.exit, 0, 'Cannot select guest desktop witness');
    fs.copyFileSync(at('WIN.INI.candidate'), win);

    const result = await withPhysicalRuntimeStage(runtime, observer, observe,
        { retireOwnedUsers: true });
    result.originalFiles = copy.Original.length;
    result.originalChanged = copy.Original.filter(row => {
        const original = copy.Source + row.path;
        return !fs.existsSync(original) || hashFile(original) !== row.sha256;
    });
    result.passed &&= result.originalChanged.length === 0;
    writeJson(at('result.json'), result);
    assert.equal(result.originalChanged.length, 0, 'Win95 source installation changed');
    assert(result.passed, 'Exact guest logo, subsequent desktop or confirmed Windows exit gate failed');
    console.log('PASS Win95 boot logo ' + LogoCase);
} catch (error) {
    fs.writeFileSync(at('failure.txt'), error.stack + '\n');
    throw error;
} finally {
    try {
        if (copy && fs.existsSync(logPath)) fs.copyFileSync(logPath, at('OBS95.LOG'), fs.constants.COPYFILE_EXCL);
    } finally {
        removeGuestProbeCopy(destination, task, InstallSource);
    }
}

async function observe(stage, binary) {
    saveRuntimeManifest(stage, at('runtime-manifest.json'));
    const worker = path.join(binary, 'ntvdm.exe');
    const workerSha256 = hashFile(worker);
    fs.writeFileSync(at('current-worker.sha256'), workerSha256 + '\n');
    const env = { ...process.env, ...privateDesktop, MVDM_OBSERVER_SERIAL_NTVDM: worker,
        PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32') + ';' + process.env.SystemRoot,
        TEMP: path.join(patch, 'TEMP'), TMP: path.join(patch, 'TEMP') };
    delete env.MVDM_OBSERVER_OWN_JOB;
    const report = at('observer.txt');
    const args = [path.join(process.env.SystemRoot, 'System32/cmd.exe'), destination, report, '/d', '/c', 'call',
        path.join(binary, 'run16.exe'), path.join(patch, 'WIN.PIF'), '--observation-timeout-ms', '65000'];
    const control = new AbortController();
    let done = false;
    const pending = runOwned(observer, args, {
        env, cwd: destination, stdout: at('observer.stdout'), timeout: 85000, signal: control.signal,
        onSpawn: pid => writeJson(at('process.json'), { pid, started: new Date().toISOString(), command: observer, args, stage, install: destination })
    }).then(result => ({ result }), error => ({ error })).finally(() => { done = true; });

    const phases = new Set();
    let logoExact = false;
    let desktop = false;
    let stopped;
    let postHandoffSamples = 0;
    let samples = 0;
    try {
        while (!done) {
            const started = Date.now();
            const processes = runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'));
            const candidates = processes.filter(([, image]) => image?.toLowerCase() === worker.toLowerCase());
            if (candidates.length === 1) {
                const prefix = at('frame-' + String(samples++).padStart(3, '0'));
                const frame = sampler(candidates[0][0], worker, prefix);
                if (frame) assess(frame);
            }
            if (!done) await Promise.race([pending, delay(Math.max(0, 500 - (Date.now() - started)), null, { ref: false })]);
        }
        const completed = await pending;
        if (completed.error) throw completed.error;
        const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const guestExitObserved = completed.result.exit === 0 && status.includes('result=exited') &&
            (status.includes('exit=0x00000000') || status.includes('exit=0x00000001'));
        const guest = fs.existsSync(logPath) ? fs.readFileSync(logPath, 'latin1') : '';
        const animationRetired = postHandoffSamples >= 3;
        const logoPassed = LogoCase === 'Enabled' ? logoExact && phases.size >= 2 && animationRetired : !logoExact && phases.size === 0;
        const passed = logoPassed && desktop && guestExitObserved &&
            ['OBSERVE_COMPLETE', 'class=Shell_TrayWnd', 'class=Progman'].every(expected => guest.includes(expected));
        return { passed, logoCase: LogoCase, logoExact, animationPhases: [...phases], animationRetired,
            postHandoffSamples, desktopAfterLogo: desktop, samples, observerExit: completed.result.exit,
            guestExitObserved, inputInjected: false, workerSha256, driverSha256 };
    } finally {
        if (!done) control.abort();
        await pending;
    }

    function assess(frame) {
        const state = frame.driver;
        if (LogoCase !== 'Enabled') assert(state.logo_active === 0 && state.logo_timer_hooked === 0 &&
            state.logo_frames === 0 && !state.timerVectorOwned && !state.videoVectorOwned, 'Negative logo case installed animation hooks');
        if (frame.logoExact) {
            logoExact = true;
            if (frame.palettePhase !== null) phases.add(frame.palettePhase);
        }
        if (state.logo_handoffs > 0 && state.logo_active === 0 && [0, 2].includes(state.logo_timer_hooked) &&
            !state.timerVectorOwned && !state.videoVectorOwned) {
            stopped ??= state.logo_frames;
            assert(state.logo_frames === stopped && state.logo_stopped_frames === stopped, 'Animation continued after display handoff');
            ++postHandoffSamples;
        }
        if ((logoExact || LogoCase !== 'Enabled') && frame.width === 640 &&
            Math.abs(frame.height) === 480 && frame.rowsNonzero === 480) desktop = true;
    }
}
