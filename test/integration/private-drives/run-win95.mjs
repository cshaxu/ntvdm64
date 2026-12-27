import assert from 'node:assert/strict';
import { startsIndicator } from '../observation/w9x-indicator.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, withEvidence, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { packageBinaryRoot, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { guestWindowsPath, mappedInstall, defaultGuestInstallRoots, freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';

function checkWin95Resets(log, normalExit) {
    // WIN.COM walks the BIOS fixed disks twice. AL is unspecified on AH=00h.
    const disks = new Set();
    let resets = 0;
    for (const [, bios, op, status] of log.matchAll(/bios=(\w+) dx=\w+ kind=0013 ax=(\w\w)\w\w .* status=(\d+)/g)) {
        if (status === '0') disks.add(bios);
        if (op === '00') ++resets;
    }
    assert(disks.has('80') && disks.has('81'), 'Missing BIOS C/D requests');
    assert(resets <= 2 * disks.size, `WIN.COM issued ${resets} resets for ${disks.size} BIOS disks`);
    if (normalExit) assert.equal(resets, 2 * disks.size, 'Incomplete BIOS disk reset passes');
    return { biosDisks: disks.size, resets };
}

const { PackageRoot, InstallSource = defaultGuestInstallRoots['95'], OutputRoot, Observer, FatDriver, W9xfat = '0', NoMapping = '0' } =
    fixtureOptions(['PackageRoot'], ['InstallSource', 'OutputRoot', 'Observer', 'FatDriver', 'W9xfat', 'NoMapping']);
assert(/^[01]$/.test(W9xfat) && /^[01]$/.test(NoMapping) && !(W9xfat === '1' && NoMapping === '1'),
    'FATCMP95 requires directory mappings');
const w9xfat = W9xfat === '1';
const noMapping = NoMapping === '1';
const fixtureRoot = path.join(process.env.NTVDM_TEMP, 'private-drives');
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const source = fs.realpathSync(InstallSource);
const packageRoot = fs.realpathSync(PackageRoot);
const release = path.join(repo, 'assets/release');
assert(fs.existsSync(path.join(process.env.SystemRoot, 'win.ini')), 'Hidden-host-file control is absent');
await withEvidence('win95', OutputRoot, async out => {
const image = noMapping ? undefined : w9xfat ? path.join(out, 'MULTIPM.EXE') : path.join(fixtureRoot, 'W31MAP.EXE');

const copyRoot = path.join(out, 'install');
const stage = path.join(out, 'package');
const preflight = await runOwned(observer, ['--environment-check', '9', path.join(out, 'environment.txt')],
    { stdout: path.join(out, 'environment.stdout'), timeout: 15000 });
assert.equal(preflight.exit, 0, 'Windows desktop environment unavailable: ' + path.join(out, 'environment.txt'));
const destination = freshGuestProbePath('95', source);
const exitTrace = path.join(destination, 'PATCH/EXITRET.BIN');
let copy;
try {
    copy = await prepareGuestProbeCopy({ Version: '95', InstallSource: source, InstallRoot: destination, OutputRoot: copyRoot,
        DriverImage: path.join(release, 'mltitask.386'), InstanceDriver: path.join(release, 'insignia.386') });
    const stageScript = path.join(repo, 'test/integration/private-drives/copy-win31-package.cmd');
    const staged = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(stageScript, [packageRoot, stage])],
        { stdout: path.join(out, 'package.log'), windowsVerbatimArguments: true, timeout: 180000 });
    assert.equal(staged.exit, 0, 'Build-owned package copy failed');
    saveRuntimeManifest(stage, path.join(out, 'components.json'));
    await withPhysicalRuntimeStage(stage, observer, async runtime => {
        await runGuestCommand('prepare-win95-patch', [destination, copy.Task, runtime], out, 'apply.log');
    }, { retireOwnedUsers: true });
    await runGuestCommand('select-guest-launch', [destination, copy.Task, '95', '0', '0', 'select'], out, 'select-launch.log');

    const mappedRoot = mappedInstall.test(destination);
    if (FatDriver) {
        assert(w9xfat && mappedRoot, 'Candidate driver requires a private Win95 boot disk');
        await runGuestCommand('prepare-test-inputs', ['-GuestPatch', destination, copy.Task,
            fs.realpathSync(FatDriver), 'W9XFAT.SYS'], out, 'fat-driver.log');
    }
    if (w9xfat && mappedRoot) {
        const driver = hashFile(path.join(destination, 'PATCH/W9XFAT.SYS'));
        assert.equal(driver, hashFile(FatDriver ?? path.join(release, 'W9XFAT.SYS')));
        writeJson(path.join(out, 'fat-driver.json'), { sha256: driver });
    }
    assert(!mappedRoot || !noMapping, 'A C:\\WINDOWS installation requires C: mapping; use a native installation for --no-mapping');
    const c = mappedRoot ? path.dirname(destination) : path.join(destination, 'drivec');
    if (!mappedRoot) fs.mkdirSync(c);
    for (const name of ['MARKER.TXT', 'MULTIPM.TXT', 'W31MAP.TXT'])
        assert(!fs.existsSync(path.join(c, name)), 'Stale drive witness: ' + name);
    fs.writeFileSync(path.join(c, 'MARKER.TXT'), w9xfat ? 'C' : 'MAPPED', 'ascii');
    const ini = path.join(stage, 'ntvdm64.ini');
    if (!noMapping) {
        fs.writeFileSync(ini, '[Drives]\r\nC=' + c + '\r\n', 'ascii');
        if (w9xfat) {
            const d = path.join(destination, 'drived');
            fs.mkdirSync(d);
            fs.writeFileSync(path.join(d, 'MARKER.TXT'), 'D', 'ascii');
            fs.appendFileSync(ini, 'D=' + d + '\r\n', 'ascii');
            fs.copyFileSync(path.join(release, 'W9XFAT.DLL'), path.join(packageBinaryRoot(stage), 'W9XFAT.DLL'));
            if (!mappedRoot) fs.copyFileSync(path.join(release, 'W9XFAT.SYS'), path.join(c, 'W9XFAT.SYS'));
            if (!mappedRoot) fs.appendFileSync(path.join(destination, 'PATCH/CONFIG.NT'), '\r\ndevice=C:\\W9XFAT.SYS\r\n', 'ascii');
        }
        fs.copyFileSync(ini, path.join(out, 'ntvdm64.ini'));
    }
    fs.copyFileSync(path.join(destination, 'SYSTEM.INI'), path.join(out, 'SYSTEM.INI'));
    fs.copyFileSync(path.join(destination, 'PATCH/WIN.PIF'), path.join(out, 'WIN.PIF'));
    const witness = path.join(c, w9xfat ? 'MULTIPM.TXT' : 'W31MAP.TXT');
    const waitIndicator = w9xfat && startsIndicator(destination, release);
    if (w9xfat) {
        assert(!fs.existsSync(exitTrace), 'Stale ExitWindows trace');
        const args = ['-f', 'bin', '-I', 'test/integration/observation/', '-DW31_EXIT_RETURN_TRACE',
            "-DW31_INSTALL='" + guestWindowsPath(destination) + "'", ...(waitIndicator ? ['-DMV_WAIT_INDICATOR'] : []),
            'test/integration/private-drives/multivol-win.asm', '-o', image];
        writeJson(path.join(out, 'probe.json'), { waitIndicator, args });
        assert.equal((await runOwned('nasm.exe', args, {stdout: path.join(out, 'assemble.log')})).exit, 0);
        assert.equal((await buildFixture(['x64', 'private-mouse-tools'], {stdout: path.join(out, 'surface-build.log')})).exit, 0);
    }
    let matrix;
    try {
        matrix = await runPreparedWindowsDesktop({
            PackageRoot: stage, InstallRoot: destination, Observer: observer, OutputRoot: path.join(out, 'matrix'),
            Case: '386-dosonly0', Windows95: true, WindowsProbeImage: image, TimeoutMs: 90000,
            TimeoutSurface: w9xfat ? path.join(repo, 'build/.ninja/fixtures-x64/mouse-tools/surface.exe') : undefined,
            FatLog: w9xfat ? path.join(out, 'w9xfat.log') : undefined
        });
    } finally {
        if (fs.existsSync(witness)) fs.copyFileSync(witness, path.join(out, 'guest-result.txt'));
        if (w9xfat && fs.existsSync(exitTrace)) fs.copyFileSync(exitTrace, path.join(out, 'EXITRET.BIN'));
    }
    if (w9xfat) assert.equal(fs.statSync(exitTrace).size, 2, 'Missing ExitWindows trace');
    if (waitIndicator) assert.match(fs.readFileSync(witness, 'ascii'), /INDICATOR_SYNC=1\r\n$/);
    const guestFile = fs.existsSync(witness);
    const mapped = noMapping ? !guestFile : guestFile && (w9xfat
        ? /^WIN95 PM C=80 D=81 FILE=FAT BOOT=PRIVATE\r\nINDICATOR_SYNC=[01]\r\n$/.test(fs.readFileSync(witness, 'ascii'))
        : fs.readFileSync(witness, 'ascii') === 'WIN31-MAP-OK\r\n');
    assert(!fs.readdirSync(out).some(name => /\.boot$/i.test(name)), 'Unexpected persistent boot state');
    writeJson(path.join(out, 'result.json'), {
        ...(w9xfat && checkWin95Resets(fs.readFileSync(path.join(out, 'w9xfat.log'), 'ascii'), matrix.normalExit)),
        passed: mapped, noMapping, guestFile, normalExit: matrix.normalExit, knownExitOne: matrix.knownExitOne, matrixExit: 0
    });
    assert(mapped, 'Win95 mapping assertions failed: ' + out);
    console.log('PASS Win95 mapping assertions: ' + out);
} catch (error) {
    fs.writeFileSync(path.join(out, 'failure.txt'), error.stack + '\n');
    throw error;
} finally {
    try {
        if (copy) {
            for (const row of copy.Original) {
                assert.equal(hashFile(copy.Source + row.path), row.sha256, 'Original installation changed: ' + row.path);
            }
            fs.writeFileSync(path.join(out, 'source-unchanged.txt'), 'PASS original installation hashes unchanged\n');
        }
    } finally {
        removeGuestProbeCopy(destination, copyRoot, InstallSource);
        fs.rmSync(stage, { recursive: true, force: true });
    }
}
});
