import { captureSurface, surfaceHash } from './observation/surface.mjs';
import { privateDesktop } from '../support/integration-process.mjs';
import { shortPattern, current } from '../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { mappedInstall, mapGuestDrive, guestWindowsPath } from './prepare-guest-probe-copy.mjs';
import { runtimePackageUsers, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { processRowsForCommand } from './observation/pinned-test-process.mjs';
import { buildWindowInspector, readPrivateDesktopWindows } from './observation/private-desktop-windows.mjs';

export async function runGuestCommand(name, args, out, log, timeout = 180000) {
    const script = path.join(repo, 'test/integration/setup', name + '.cmd');
    const result = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(script, args)],
        { stdout: path.join(out, log), windowsVerbatimArguments: true, timeout });
    assert.equal(result.exit, 0, 'Guest command failed: ' + path.join(out, log));
}

export async function runPreparedWindowsDesktop({ PackageRoot, InstallRoot, Observer, OutputRoot, Case, Windows95 = false,
    Win95ExitBoundary = Windows95, WindowsProbeImage, FullscreenRoundtrip = false, FullscreenKey = false, PromptPair = false, SurfaceObserver, FatLog,
    RegistrySnapshotMonitor, RegistrySnapshotMarker, MatrixMonitor = RegistrySnapshotMonitor, CaptureWindows = false, CloseSerialWarning = false,
    RetiredNativeCommandMarker, ObserverEnvironment = process.env, RuntimeWatch, OnStage, TimeoutMs = 150000, TimeoutSurface }) {
    assert.equal(Boolean(RegistrySnapshotMonitor), Boolean(RegistrySnapshotMarker), 'Registry snapshot requires a monitor and marker');
    assert(/^(std|386)-dosonly[01]$/.test(Case), 'Unknown prepared Windows profile');
    assert(Number.isInteger(TimeoutMs) && TimeoutMs >= 10000 && TimeoutMs <= 600000, 'Invalid desktop timeout');
    const enhanced = Case.startsWith('386-');
    assert(enhanced || (!Windows95 && !FullscreenRoundtrip && !FullscreenKey && !PromptPair), 'Windows 95 and fullscreen roundtrip require enhanced mode');
    assert(!CloseSerialWarning || (enhanced && !RuntimeWatch && !FullscreenRoundtrip && !FullscreenKey && !PromptPair &&
        !RegistrySnapshotMonitor), 'Serial close requires a dedicated enhanced startup case');
    const install = fs.realpathSync(InstallRoot);
    const observer = fs.realpathSync(Observer);
    const packageRoot = fs.realpathSync(PackageRoot);
    const mapped = Windows95 && mappedInstall.test(install);
    assert(mapped || new RegExp(String.raw`^${shortPattern}\\[a-z0-9_.-]+$`, 'i').test(install), 'Require a dedicated short Windows installation copy');
    const guest = guestWindowsPath(install);
    const guestPatch = path.join(guest, 'PATCH');
    const patch = path.join(install, 'PATCH');
    const win = path.join(install, 'WIN.INI');
    const config = path.join(patch, 'CONFIG.NT');
    const autoexec = path.join(patch, 'AUTOEXEC.NT');
    const pif = path.join(patch, 'WIN.PIF');
    const system = path.join(install, 'SYSTEM.INI');
    const probes = ['W31CHECK.EXE', 'W31DOS.COM', 'W31DOS.BIN', 'W31BOOT.BIN', 'W31READY.BIN'].map(name => path.join(patch, name));
    for (const probe of probes) assert(!fs.existsSync(probe), 'Existing test marker: ' + probe);
    if (enhanced) assert.doesNotMatch(fs.readFileSync(system, 'latin1'),
        /^\s*(?:PermSwapDOSDrive\s*=|32BitDiskAccess\s*=\s*(?:on|yes|true|1)\s*$)/im,
        'Enhanced guest must not access a physical disk or permanent swap file');
    const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
    assert(!/\s/.test(out), 'Observer evidence path must be short and whitespace-free');
    const inspector = CaptureWindows || SurfaceObserver || CloseSerialWarning ? await buildWindowInspector(out) : undefined;
    const pifLog = path.join(out, 'launch-pif.txt');
    const pifResult = await runOwned(path.join(repo, 'assets/release/PIF.EXE'), ['show', pif], {
        stdout: pifLog, timeout: 10000
    });
    assert.equal(pifResult.exit, 0, 'Invalid profile PIF');
    const mode = Windows95 ? '' : enhanced ? '/3' : '/S';
    const fields = fs.readFileSync(pifLog, 'utf8').toLowerCase().split(/\r?\n/);
    const program = path.join(guest, Windows95 ? 'COMMAND.COM' : 'WIN.COM');
    if (Windows95) {
        const startup = fs.readFileSync(path.join(patch, 'STARTWIN.BAT'), 'ascii').trim().split(/\r?\n/);
        const pending = fs.existsSync(path.join(install, 'WININIT.INI'));
        const setter = path.join(guestPatch, 'NLSSET.COM') + ' ';
        assert(startup[1].startsWith(setter));
        assert.match(startup[1].slice(setter.length), /^[1-9][0-9]* [1-9][0-9]*$/);
        assert.deepEqual(startup.slice(2), ['if errorlevel 1 goto end',
            ...(pending ? [path.join(guest, 'WININIT.EXE'), 'if errorlevel 1 goto end'] : []),
            path.join(guest, 'WIN.COM'), ':end']);
    }
    for (const field of ['PROGRAM=' + program, 'DIRECTORY=' + guest,
        'ARGUMENTS=' + (Windows95 ? '/c ' + path.join(guestPatch, 'STARTWIN.BAT') : mode), 'CONFIG=' + config, 'AUTOEXEC=' + autoexec]) {
        assert(fields.includes(field.toLowerCase()), 'Launch profile points to a different installation: ' + field);
    }

    const prep = [path.join(repo, 'test/integration/prepare-guest-probes.mjs'), 'win31', '--output-root', out];
    if (WindowsProbeImage) prep.push('--windows-probe-image', fs.realpathSync(WindowsProbeImage));
    const prepared = await runOwned(process.execPath, prep, { stdout: path.join(out, 'probe-prepare.txt'), timeout: 300000 });
    assert.equal(prepared.exit, 0, 'Desktop witness preparation failed');
    const dosOnly = Case.endsWith('1');
    const originals = [win, config, autoexec].map(file => fs.readFileSync(file));
    assert.equal(/^\s*dosonly\s*$/im.test(originals[1].toString('latin1')), dosOnly, 'Prepared DOSONLY setting differs');
    const report = path.join(out, Case + '.observer.txt');
    const stageOptions = { retireOwnedUsers: true };
    if (MatrixMonitor) {
        const monitor = path.join(out, 'matrix-monitor.exe');
        fs.copyFileSync(fs.realpathSync(MatrixMonitor), monitor, fs.constants.COPYFILE_EXCL);
        stageOptions.testFiles = [monitor];
        stageOptions.testBesideBinary = true;
    }
    let error;
    const matrix = { case: Case, dosonly: dosOnly, enhanced, observer: report };
    try {
        await runGuestCommand('prepare-win31-matrix', ['prepare', install, out, '0', '0'], out, 'matrix-prepare.log');
        await withPhysicalRuntimeStage(packageRoot, observer, async (stage, binary) => {
            const ntvdm = path.join(binary, 'ntvdm.exe');
            const monitor = MatrixMonitor ? path.join(binary, 'matrix-monitor.exe') : undefined;
            if (mapped) mapGuestDrive(stage, install);
            OnStage?.(stage);
            await RuntimeWatch?.beforeLaunch?.({ stage, binary, out, monitor, timeout: TimeoutMs, caseName: Case });
            // Win95 WIN.CMD puts its PATCH directory on the native launch PATH for addon DLLs.
            const hostPath = [binary, path.join(process.env.SystemRoot, 'System32'), process.env.SystemRoot];
            if (Windows95) hostPath.unshift(patch);
            const env = { ...ObserverEnvironment, PATH: hostPath.join(';'),
                TEMP: current, TMP: current, ...privateDesktop, MVDM_OBSERVER_SHORT_HISTORY: '1' };
            for (const key of ['MVDM_OBSERVER_OWN_JOB', 'MVDM_OBSERVER_MILESTONE_INPUT', 'MVDM_OBSERVER_WINDOW_INPUT',
                'MVDM_OBSERVER_FULLSCREEN_READY', 'MVDM_OBSERVER_PROMPT_PAIR', 'MVDM_OBSERVER_FULLSCREEN_ROUNDTRIP']) delete env[key];
            delete env.MVDM_OBSERVER_SERIAL_NTVDM;
            if (enhanced && !CloseSerialWarning) env.MVDM_OBSERVER_SERIAL_NTVDM = ntvdm;
            if (FatLog) env.NTVDM_FAT_LOG = FatLog;
            const args = [path.join(process.env.SystemRoot, 'System32/cmd.exe'), install, report, '/d', '/c', 'call',
                path.join(binary, 'run16.exe'), pif, '--observation-timeout-ms', String(TimeoutMs)];
            if (RuntimeWatch?.consoleClose)
                args.push('--observe-console-input-marker', '(Y/N)?', '--observe-console-input-escaped', 'y\r');
            if (FullscreenRoundtrip || FullscreenKey || PromptPair) {
                if (FullscreenRoundtrip) env.MVDM_OBSERVER_FULLSCREEN_ROUNDTRIP = '1';
                if (PromptPair) env.MVDM_OBSERVER_PROMPT_PAIR = '1';
                env.MVDM_OBSERVER_WINDOW_INPUT = '1';
                env.MVDM_OBSERVER_FULLSCREEN_READY = path.join(patch, PromptPair ? 'B.RUN' : 'FULL.RUN');
                args.push('--observe-console-input-marker', 'S14_DOS_FULLSCREEN_READY', '--observe-console-input-escaped', 'k');
            }
            const inputs = { case: Case, package: packageRoot, stage, run16Id: process.pid,
                ntvdmSha256: hashFile(ntvdm), pifSha256: hashFile(pif), configSha256: hashFile(config), autoexecSha256: hashFile(autoexec),
                systemIniSha256: hashFile(system), winIniSha256: hashFile(win),
                windowsProbeSha256: hashFile(probes[0]), dosProbeSha256: hashFile(probes[1]) };
            writeJson(path.join(out, Case + '.inputs.json'), inputs);
            if (fs.existsSync(path.join(stage, 'ntvdm64.ini'))) {
                fs.copyFileSync(path.join(stage, 'ntvdm64.ini'), path.join(out, Case + '.effective-drives.ini'));
            }
            let observerPid, done = false;
            const controller = new AbortController();
            const started = Date.now();
            const pending = runOwned(observer, args, {
                env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: TimeoutMs + 15000,
                signal: controller.signal, onSpawn: pid => { observerPid = pid; }
            }).then(result => ({ result }), error => ({ error })).finally(() => { done = true; });
            let serialClosed = false;
            try {
                const surface = (SurfaceObserver || TimeoutSurface) && fs.realpathSync(SurfaceObserver || TimeoutSurface);
                const frontend = path.join(binary, 'ntcon.exe').toLowerCase();
                let surfaceCount = 0;
                let registryCaptured = false;
                while (!done && (inspector || TimeoutSurface || RuntimeWatch || (RegistrySnapshotMonitor && !registryCaptured))) {
                    if (inspector && observerPid && !done) {
                        const windows = readPrivateDesktopWindows(inspector, observerPid, CloseSerialWarning && !serialClosed ? 8 : 0);
                        if (windows !== undefined && (CaptureWindows || SurfaceObserver)) {
                            fs.appendFileSync(path.join(out, Case + '.windows.txt'), new Date().toISOString() + '\r\n' + windows);
                        }
                        if (windows && /^serial-close=True\r?$/m.test(windows)) {
                            fs.appendFileSync(path.join(out, Case + '.serial-dialogs.txt'), windows);
                            serialClosed = true;
                        }
                    }
                    if (RegistrySnapshotMonitor && !registryCaptured && fs.existsSync(RegistrySnapshotMarker)) {
                        const snapshot = path.join(out, Case + '.registry.json');
                        const result = await runOwned(monitor, ['--tree-json'],
                            { stdout: snapshot, stderr: snapshot + '.err', timeout: 10000 });
                        assert.equal(result.exit, 0, 'Read-only registry snapshot failed');
                        registryCaptured = true;
                    }
                    if (RuntimeWatch && observerPid) await RuntimeWatch.sample(stage, binary, observerPid);
                    // Capture the guest before the observer retires a timed-out desktop.
                    if (surface && observerPid && !done && (SurfaceObserver ? surfaceCount < 40 :
                        !surfaceCount && Date.now() - started >= TimeoutMs - 10000)) {
                        const rows = runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'));
                        const current = rows.filter(([, image]) => image?.toLowerCase() === frontend);
                        if (current.length === 1) {
                            ++surfaceCount;
                            const frame = await captureSurface(surface, current[0][0], 'NTVDMConsoleTest-' + observerPid);
                            if (frame.length) console.log(Case, 'surface', surfaceCount, surfaceHash(frame));
                        }
                    }
                    if (!done) await delay(500);
                }
                assert(!RegistrySnapshotMonitor || registryCaptured, 'Registry readiness marker was not observed');
                const completed = await pending;
                const ended = Date.now();
                if (completed.error) throw completed.error;
                assert.equal(completed.result.exit, 0, 'Desktop observer failed');
                const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
                assert(status.includes('result=exited'), 'Desktop observer did not report a real exit');
                matrix.normalExit = status.includes('exit=0x00000000');
                matrix.knownExitOne = Win95ExitBoundary && status.includes('exit=0x00000001');
                matrix.exitAccepted = matrix.normalExit || matrix.knownExitOne;
                if (CloseSerialWarning) {
                    matrix.serialClosed = serialClosed;
                    assert(serialClosed && !status.includes('exit=0x00000078'), 'No successful serial warning termination was observed');
                    return;
                }
                const interruption = RuntimeWatch?.interruption;
                if (interruption) {
                    matrix[interruption] = true;
                    matrix.normalExit = false;
                    matrix.exitAccepted = true;
                }
                assert(matrix.exitAccepted, 'Unexpected Windows launcher exit');
                if (Win95ExitBoundary) {
                    const deadline = Date.now() + 10000;
                    const retired = new Set();
                    let users;
                    do {
                        users = runtimePackageUsers(observer, stage);
                        for (const row of users.split(/\r?\n/).filter(Boolean)) retired.add(Number(row.split('\t')[0]));
                        if (users) await delay(100);
                    } while (users && Date.now() < deadline);
                    writeJson(path.join(out, Case + '.natural-retirement.json'), {
                        beforeScopeCleanup: true, observed: [...retired], survivors: users ? users.split(/\r?\n/) : []
                    });
                    assert(!users, 'Windows 95 runtime did not naturally retire');
                }
                if (RetiredNativeCommandMarker) {
                    const remaining = processRowsForCommand(RetiredNativeCommandMarker);
                    writeJson(path.join(out, Case + '.native-retirement.json'), {
                        marker: RetiredNativeCommandMarker, beforeScopeCleanup: true, remaining
                    });
                    assert(!remaining.length, 'Native command remains alive before scope cleanup');
                }
                RuntimeWatch?.verify();
                const [, , dosResult, boot, ready] = probes;
                matrix.probeStarted = fs.existsSync(boot);
                if (matrix.normalExit && matrix.probeStarted && !FullscreenRoundtrip && !PromptPair && !FullscreenKey && !RuntimeWatch) {
                    matrix.timing = {started, boot: fs.statSync(boot).mtimeMs, ready: fs.statSync(ready).mtimeMs, ended};
                }
                const dos = fs.readFileSync(dosResult);
                const desktop = fs.readFileSync(ready);
                assert(dos.length === 5 && dos.toString('ascii', 0, 4) === 'D31C', 'Missing DOSONLY receipt');
                assert(desktop.length === 10 && desktop.toString('ascii', 0, 4) === 'W31C', 'Missing actual desktop and mode receipt');
                matrix.observedDosOnly = dos[4];
                matrix.flags = desktop.readUInt32LE(4);
                matrix.hwnd = desktop.readUInt16LE(8);
                matrix.progmanAndMode = Boolean(matrix.hwnd) && Boolean(matrix.flags & 0x20) === enhanced && dos[4] === Number(dosOnly);
                fs.copyFileSync(dosResult, path.join(out, Case + '.dosonly.bin'));
                fs.copyFileSync(ready, path.join(out, Case + '.ready.bin'));
                assert(matrix.probeStarted && matrix.progmanAndMode, 'Windows did not enter the expected desktop and DOS mode');
            } catch (failure) {
                if (RegistrySnapshotMonitor) {
                    const snapshot = path.join(out, Case + '.failure-registry.json');
                    try {
                        const result = await runOwned(monitor, ['--tree-json'],
                            { stdout: snapshot, stderr: snapshot + '.err', timeout: 10000 });
                        fs.writeFileSync(snapshot + '.exit', String(result.exit) + '\n');
                    } catch (captureError) {
                        fs.writeFileSync(snapshot + '.capture-error.txt', captureError.message + '\n');
                    }
                }
                throw failure;
            } finally {
                controller.abort();
                await pending;
                await RuntimeWatch?.close?.();
            }
        }, stageOptions);
        matrix.passed = true;
    } catch (failure) {
        matrix.passed = false;
        matrix.error = failure.message;
        error = failure;
    } finally {
        try {
            if (fs.existsSync(path.join(out, 'matrix-prepared'))) {
                await runGuestCommand('prepare-win31-matrix', ['restore', install, out, '0', '0'], out, 'matrix-restore.log');
                [win, config, autoexec].forEach((file, index) => {
                    assert(fs.readFileSync(file).equals(originals[index]), 'Restored profile differs: ' + file);
                });
            }
        } finally {
            for (const probe of probes) if (fs.existsSync(probe)) fs.unlinkSync(probe);
            writeJson(path.join(out, 'matrix-results.json'), [matrix]);
        }
    }
    if (error) throw error;
    console.log('PASS ' + Case + (RuntimeWatch?.interruption ? ' ' + RuntimeWatch.interruption + ' and observed exits' :
        matrix.serialClosed ? ' serial warning termination' : ' desktop and exit=' + (matrix.knownExitOne ? 1 : 0)));
    return matrix;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const options = fixtureOptions(['PackageRoot', 'InstallRoot', 'Observer', 'OutputRoot', 'Case'],
        ['WindowsProbeImage', 'RegistrySnapshotMonitor', 'RegistrySnapshotMarker', 'SurfaceObserver',
            'TimeoutMs', 'RetireNativeCommand', 'CaptureWindows', 'CloseSerialWarning', 'Windows95',
            'Win95ExitBoundary', 'FullscreenRoundtrip', 'FullscreenKey', 'PromptPair']);
    const flags = ['RetireNativeCommand', 'CaptureWindows', 'CloseSerialWarning',
        'Windows95', 'Win95ExitBoundary', 'FullscreenRoundtrip', 'FullscreenKey', 'PromptPair'];
    for (const flag of flags) {
        const value = options[flag] ?? '0';
        assert(value === '0' || value === '1', 'Expected 0 or 1 for ' + flag);
        options[flag] = value === '1';
    }
    assert(!options.Win95ExitBoundary || options.Windows95, 'Win95 exit boundary requires Windows95');
    if (options.RetireNativeCommand) options.RetiredNativeCommandMarker =
        path.join(fs.realpathSync(options.InstallRoot), 'PATCH', 'NATIVE.OK');
    if (options.TimeoutMs !== undefined) options.TimeoutMs = Number(options.TimeoutMs);
    await runPreparedWindowsDesktop(options);
}
