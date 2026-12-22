import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { scratchDirectory, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { packageBinaryRoot, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { mappedInstall, defaultGuestInstallRoots, freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';

const { PackageRoot, InstallSource = defaultGuestInstallRoots['95'], OutputRoot, Observer, W9xfat = '0', NoMapping = '0' } =
    fixtureOptions(['PackageRoot'], ['InstallSource', 'OutputRoot', 'Observer', 'W9xfat', 'NoMapping']);
assert(/^[01]$/.test(W9xfat) && /^[01]$/.test(NoMapping) && !(W9xfat === '1' && NoMapping === '1'),
    'FATCMP95 requires directory mappings');
const w9xfat = W9xfat === '1';
const noMapping = NoMapping === '1';
const fixtureRoot = path.join(repo, 'build/private-drives');
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const source = fs.realpathSync(InstallSource);
const packageRoot = fs.realpathSync(PackageRoot);
const destination = freshGuestProbePath('95', source);
const release = path.join(repo, 'assets/release');
const image = noMapping ? undefined : fs.realpathSync(path.join(fixtureRoot, w9xfat ? 'setup-addon/MULTIPM.EXE' : 'W31MAP.EXE'));
assert(fs.existsSync(path.join(process.env.SystemRoot, 'win.ini')), 'Hidden-host-file control is absent');
const out = OutputRoot ? freshEvidence('OutputRoot', ['--output-root', OutputRoot]) : scratchDirectory('win95');
const copyRoot = path.join(out, 'install');
const stage = path.join(out, 'package');
const preflight = await runOwned(observer, ['--environment-check', '9', path.join(out, 'environment.txt')],
    { stdout: path.join(out, 'environment.stdout'), timeout: 15000 });
assert.equal(preflight.exit, 0, 'Windows desktop environment unavailable: ' + path.join(out, 'environment.txt'));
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
    let matrix;
    try {
        matrix = await runPreparedWindowsDesktop({
            PackageRoot: stage, InstallRoot: destination, Observer: observer, OutputRoot: path.join(out, 'matrix'),
            Case: '386-dosonly0', Windows95: true, WindowsProbeImage: image, TimeoutMs: 90000,
            FatLog: w9xfat ? path.join(out, 'w9xfat.log') : undefined
        });
    } finally {
        if (fs.existsSync(witness)) fs.copyFileSync(witness, path.join(out, 'guest-result.txt'));
    }
    const guestFile = fs.existsSync(witness);
    const mapped = noMapping ? !guestFile : guestFile && (w9xfat
        ? /^WIN95 PM C=80 D=81 FILE=FAT BOOT=PRIVATE\r\nINDICATOR_SYNC=[01]\r\n$/.test(fs.readFileSync(witness, 'ascii'))
        : fs.readFileSync(witness, 'ascii') === 'WIN31-MAP-OK\r\n');
    assert(!fs.readdirSync(out).some(name => /\.boot$/i.test(name)), 'Unexpected persistent boot state');
    writeJson(path.join(out, 'result.json'), {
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
