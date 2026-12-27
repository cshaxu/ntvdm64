import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, repo, runOwned } from '../support/fixture-process.mjs';
import { packageBinaryRoot } from './observation/runtime-package.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from './prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from './run-prepared-windows-desktop.mjs';
import { runWin31Identity } from './ntvdm64-386/verify-win31-identity.mjs';

export async function prepareDosFullscreenRoundtrip({ cache, out, task = out, destination, packageRoot, dosProbe = 'ROUNDKEY.COM' }) {
    const patch = path.join(destination, 'PATCH');
    const release = path.join(repo, 'assets/release');
    await runGuestCommand('prepare-test-inputs', ['-GuestPatch', destination, task,
        path.join(packageBinaryRoot(packageRoot), 'COMMAND.COM'), 'COMMAND.COM'], out, 'fullscreen-command.log');
    await runGuestCommand('prepare-test-inputs', ['-GuestRoot', destination, task, path.join(cache, dosProbe), 'FULLKEY.COM'],
        out, 'fullscreen-key.log');
    const args = ['create', path.join(destination, 'DOSCHECK.PIF'), '--title', 'DOS fullscreen roundtrip',
        '--program', path.join(patch, 'COMMAND.COM'), '--directory', destination, '--arguments', '/c ' + path.join(destination, 'FULLKEY.COM'),
        '--config', '', '--autoexec', '', '--close-on-exit', '--w386-flags', '0x21002', '--min-memory', '128', '--max-memory', '640'];
    const pif = await runOwned(path.join(release, 'PIF.EXE'), args, { stdout: path.join(out, 'fullscreen-pif.log'), timeout: 15000 });
    assert.equal(pif.exit, 0, 'Cannot configure windowed DOS prompt');
}

export function captureDosFullscreenRoundtrip(destination, out, required) {
    const error = path.join(destination, 'PATCH', 'ROUND.ERR');
    if (fs.existsSync(error)) {
        const data = fs.readFileSync(error);
        fs.writeFileSync(path.join(out, 'ROUND.ERR'), data);
        const detail = data.length === 12 && data.toString('ascii', 0, 4) === 'RND1'
            ? { file: ['WINDOW.BIN', 'RETURN.FOC'][data.readUInt16LE(4) - 1],
                handle: data.readInt16LE(6), written: data.readInt16LE(8), closed: data.readInt16LE(10) }
            : { incompleteBytes: data.length };
        console.error('DOS roundtrip receipt failed', detail);
        if (required) assert.fail(JSON.stringify(detail));
    }
    for (const name of ['WINDOW.BIN', 'FULL.RUN', 'RETURN.REQ', 'RETURN.FOC', 'RETURN.KEY', 'EXEC.TXT']) {
        const file = path.join(destination, 'PATCH', name);
        if (required) assert(fs.existsSync(file), 'Missing guest handshake: ' + name);
        if (fs.existsSync(file)) fs.copyFileSync(file, path.join(out, name));
    }
}

export function verifyDosFullscreenRoundtrip(matrix, destination, out) {
    const witness = fs.readFileSync(matrix.observer + '.roundtrip.txt', 'utf8').trim();
    assert.equal(witness, 'window-input=1 fullscreen-text=1 returned-window-input=1 second-fullscreen=1 same-window=1',
        'Missing actual DOS window/fullscreen roundtrip');
    captureDosFullscreenRoundtrip(destination, out, true);
    const window = fs.readFileSync(path.join(out, 'WINDOW.BIN'));
    assert.equal(window.toString('ascii', 0, 4), 'WND1');
    assert.deepEqual(fs.readFileSync(path.join(out, 'RETURN.FOC')), window, 'Invalid return focus receipt');
    assert(window.length === 14 && window.readUInt16LE(4) !== 0 &&
        window.readInt16LE(10) > window.readInt16LE(6) && window.readInt16LE(12) > window.readInt16LE(8), 'Invalid guest window geometry');
}

export async function verifyGuestDesktopStartup(options) {
    const { Case, PackageRoot, InstallSource, Observer, OutputRoot, ProbeInstallRoot,
        DosFullscreenRoundtrip = '0', ExitReturnTrace = '0', ExitWaitTrace = '0', SurfaceObserver, NoExitSound = '0' } = options;
    assert(['win30-enhanced', 'win31-standard', 'win31-enhanced', 'win95'].includes(Case), 'Unknown Windows desktop case');
    for (const value of [DosFullscreenRoundtrip, ExitReturnTrace, ExitWaitTrace, NoExitSound]) assert(/^[01]$/.test(value), 'Switch expects 0 or 1');
    assert(ExitReturnTrace === '0' || DosFullscreenRoundtrip === '1', 'ExitReturnTrace requires fullscreen roundtrip');
    assert(ExitWaitTrace === '0' || ExitReturnTrace === '1', 'ExitWaitTrace requires ExitReturnTrace');
    assert(Case !== 'win31-standard' || DosFullscreenRoundtrip === '0', 'DOS fullscreen roundtrip requires enhanced mode');
    const version = Case === 'win95' ? '95' : Case === 'win30-enhanced' ? '30' : '31';
    const standard = Case === 'win31-standard';
    const source = fs.realpathSync(InstallSource);
    const observer = fs.realpathSync(Observer);
    const packageRoot = fs.realpathSync(PackageRoot);
    const destination = path.resolve(ProbeInstallRoot ?? freshGuestProbePath(version, source));
    const out = path.resolve(OutputRoot);
    const patch = path.join(destination, 'PATCH');
    const release = path.join(repo, 'assets/release');

    function quietExitSound() {
        const ini = path.join(destination, 'WIN.INI');
        const original = fs.readFileSync(ini);
        const text = original.toString('latin1');
        const sounds = /^\[sounds\][^\r\n]*(?:\r?\n)((?:(?!^\[)[\s\S])*)/im;
        const section = sounds.exec(text);
        assert(section && [...section[1].matchAll(/^SystemExit=[^\r\n]*/gim)].length === 1, 'Expected one SystemExit setting in Sounds');
        const update = text.replace(sounds, (_whole, body) =>
            section[0].slice(0, section[0].length - body.length) + body.replace(/^SystemExit=[^\r\n]*/im, 'SystemExit='));
        fs.writeFileSync(path.join(out, 'exit-sound-before.ini'), original);
        fs.writeFileSync(ini, update, 'latin1');
        fs.copyFileSync(ini, path.join(out, 'exit-sound-after.ini'));
    }

    async function prepareProfile() {
        const log = path.join(out, 'profile-build.log');
        const build = await buildFixture(['x86', 'win31-profile', destination], { stdout: log });
        assert.equal(build.exit, 0, 'Fullscreen witnesses did not build');
        const cache = /^NTVDM_PROFILE_BIN=(.+)\r?$/m.exec(fs.readFileSync(log, 'utf8'))?.[1].trim();
        assert(cache, 'Missing fullscreen witness build directory');
        if (DosFullscreenRoundtrip === '0') return path.join(cache, 'BOOT30.EXE');
        await prepareDosFullscreenRoundtrip({ cache, out, destination, packageRoot });
        const image = ExitWaitTrace === '1' ? 'ROUNDWAIT.EXE' : ExitReturnTrace === '1' ? 'ROUNDTRACE.EXE'
            : version === '30' ? 'ROUND30.EXE' : 'ROUND.EXE';
        return path.join(cache, image);
    }

    assert(!fs.existsSync(destination) && !fs.existsSync(out), 'Use a fresh owned installation and log root');
    try {
        const copy = await prepareGuestProbeCopy({ Version: version, InstallSource: source, InstallRoot: destination, OutputRoot: out,
            DriverImage: path.join(release, 'mltitask.386'), InstanceDriver: path.join(release, 'insignia.386') });
        if (NoExitSound === '1') quietExitSound();
        const needWave = version === '95' || /^\s*(Wave|MIDI\d*)\s*=\s*[^;\s]/im.test(fs.readFileSync(path.join(source, 'SYSTEM.INI'), 'latin1'));
        const environment = await runOwned(observer, ['--environment-check', needWave ? '9' : '1', path.join(out, 'environment.txt')],
            { stdout: path.join(out, 'environment.stdout'), timeout: 15000 });
        if (environment.exit) throw new Error('ENVIRONMENT_BLOCKED see ' + path.join(out, 'environment.txt'));
        const selection = [destination, copy.Task, version, '0', '0', 'install'];
        if (version !== '95') selection.push(standard ? '1' : '2');
        await runGuestCommand('select-guest-launch', selection, out, 'select.log');
        const WindowsProbeImage = DosFullscreenRoundtrip === '1' || version === '30' ? await prepareProfile() : undefined;
        const matrix = await runPreparedWindowsDesktop({
            PackageRoot: packageRoot, InstallRoot: destination, Observer: observer, OutputRoot: path.join(out, 'runtime'),
            Case: (standard ? 'std' : '386') + '-dosonly0', Windows95: version === '95', WindowsProbeImage,
            FullscreenRoundtrip: DosFullscreenRoundtrip === '1', SurfaceObserver
        });
        if (DosFullscreenRoundtrip === '1') verifyDosFullscreenRoundtrip(matrix, destination, out);
    } finally {
        try {
            const exitTrace = path.join(patch, 'EXITRET.BIN');
            if (ExitReturnTrace === '1' && fs.existsSync(exitTrace)) fs.copyFileSync(exitTrace, path.join(out, 'EXITRET.BIN'));
            if (DosFullscreenRoundtrip === '1') captureDosFullscreenRoundtrip(destination, out, false);
        } finally {
            removeGuestProbeCopy(destination, out, InstallSource);
        }
    }
    if (Case === 'win31-enhanced' && DosFullscreenRoundtrip === '1')
        await verifyBiosGrid(packageRoot, source, observer, out);
}

export async function verifyBiosGrid(packageRoot, source, observer, out) {
    const release = path.join(repo, 'assets/release');
    const build = await buildFixture(['x86', 'drive-ordered-command'], { stdout: path.join(out, 'order-build.log') });
    assert.equal(build.exit, 0, 'Native resize witness did not build');
    await runWin31Identity({ PackageRoot: packageRoot, InstallSource: source, Observer: observer,
        OutputRoot: path.join(out, 'bios-grid'), DriverImage: path.join(release, 'mltitask.386'),
        InstanceDriver: path.join(release, 'insignia.386'), ExplicitVmd: true, ProductionNative: true,
        OrderedCommandImage: path.join(process.env.NTVDM_TEMP, 'private-drives/ORDER.exe'), VisibleResizeRoundTrip: true });
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    await verifyGuestDesktopStartup(fixtureOptions(['Case', 'PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'],
        ['ProbeInstallRoot', 'DosFullscreenRoundtrip', 'ExitReturnTrace', 'ExitWaitTrace', 'SurfaceObserver', 'NoExitSound']));
}
