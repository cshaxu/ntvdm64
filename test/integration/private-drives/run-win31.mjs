import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { scratchDirectory, buildOwnedPath, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { processRowsForImage } from '../observation/pinned-test-process.mjs';
import { saveRuntimeManifest } from '../observation/runtime-package.mjs';
import { createGuestInstall, freshGuestProbePath, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';

const flags = ['NoMapping', 'StartupOnly', 'DisablePaging', 'CaptureSurface', 'CaptureWindows', 'CloseSerialWarning', 'SnapshotAfterPairInput',
    'VmPair', 'NativePair', 'ExecParent', 'NoUmb', 'LowDos', 'InstanceDriver'];
const args = process.argv.slice(2);
const options = {};
const named = [];
for (let i = 0; i < args.length; i++) {
    const flag = flags.find(name => ['-' + name.toLowerCase(),
        '--' + name.replace(/[A-Z]/g, (letter, offset) => (offset ? '-' : '') + letter.toLowerCase())].includes(args[i].toLowerCase()));
    if (flag) {
        assert(!options[flag], 'Duplicate switch: ' + args[i]);
        options[flag] = true;
    } else named.push(args[i], args[++i]);
}
const { PackageRoot, InstallSource = 'O:\\w31', SnapshotMap, FirstVm = 'A' } =
    fixtureOptions(['PackageRoot'], ['InstallSource', 'SnapshotMap', 'FirstVm'], named);
const { NoMapping, StartupOnly, DisablePaging, CaptureSurface, CaptureWindows, CloseSerialWarning, SnapshotAfterPairInput, VmPair, NativePair,
    ExecParent, NoUmb, LowDos, InstanceDriver } = options;
assert(['A', 'B'].includes(FirstVm), 'FirstVm requires A or B');
assert(!NativePair || (VmPair && ExecParent && InstanceDriver && !NoMapping), 'Native pair requires mapped VM pair, EXEC parent and instance driver');
assert(!VmPair || !StartupOnly, 'VM pair requires its controller');
assert(!CloseSerialWarning || (!VmPair && !SnapshotMap), 'Serial close requires a standalone startup case');
assert(!SnapshotAfterPairInput || (VmPair && SnapshotMap), 'Pair-input snapshot requires VmPair and SnapshotMap');

const fixtures = path.join(repo, 'build/private-drives');
const observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe');
const source = fs.realpathSync(InstallSource);
const runtime = fs.realpathSync(PackageRoot);
const map = SnapshotMap && fs.realpathSync(SnapshotMap);
assert(fs.existsSync('C:\\Windows\\win.ini'), 'Hidden-host-file control is absent');
assert(fs.existsSync(path.join(fixtures, 'W31MAP.EXE')), 'Run build-guest.cmd first');
buildOwnedPath(path.join(fixtures, 'win31-output'));
const output = scratchDirectory('win31');
const install = freshGuestProbePath('31');
const out = name => path.join(output, name);
const guest = name => path.join(install, name);
const patch = name => guest('PATCH/' + name);
const drive = name => guest('drivec/' + name);
const has = name => fs.existsSync(patch(name));
const save = (file, name) => fs.copyFileSync(file, out(name));
const mark = (file, value) => fs.writeFileSync(file, value, { flag: 'wx' });
const record = (name, value) => writeJson(out(name), value);

async function fixtureCommand(name, args, log, timeout = 120000) {
    const script = path.join(repo, 'test/integration/private-drives', name + '.cmd');
    const result = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(script, args)],
        { stdout: out(log), windowsVerbatimArguments: true, timeout });
    assert.equal(result.exit, 0, 'Fixture command failed: ' + name);
}

function verifyDriver(name, receipt) {
    const source = hashFile(path.join(repo, 'assets/release', name));
    const installed = hashFile(patch(name));
    assert.equal(installed, source, 'Guest driver differs: ' + name);
    record(receipt, { source, installed });
}

const second = FirstVm === 'A' ? 'B' : 'A';
const packageRoot = out('package');
let owned = false;
let pairReleased = false;
let pairSecond = false;
let pairDone = false;
let sampled = false;
let started;
try {
    const environment = await runOwned(observer, ['--environment-check', '9', out('environment.txt')],
        { stdout: out('environment.log'), timeout: 10000 });
    record('environment-process.json', environment);
    assert.equal(environment.exit, 0, 'Win31 test environment preflight failed: ' + out('environment.txt'));

    const entries = fs.readdirSync(source, { recursive: true, withFileTypes: true });
    assert(entries.every(entry => !entry.isSymbolicLink() && !['.git', '.hg', '.svn'].includes(entry.name.toLowerCase())),
        'Guest source contains links or version-control entries');
    createGuestInstall(install, output, source);
    owned = true;
    mark(guest('.private-drives-test-owner'), output);
    const identities = [];
    const sourcePattern = new RegExp(source.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'), 'gi');
    for (const entry of entries) {
        if (entry.isDirectory()) {
            fs.mkdirSync(guest(path.relative(source, path.join(entry.parentPath, entry.name))), { recursive: true });
            continue;
        }
        assert(entry.isFile(), 'Unsupported guest source entry: ' + entry.name);
        if (['.ntvdm64-guest-owner', '.private-drives-test-owner'].includes(entry.name.toLowerCase())) continue;
        const original = path.join(entry.parentPath, entry.name);
        const relative = path.relative(source, original);
        const file = guest(relative);
        fs.mkdirSync(path.dirname(file), { recursive: true });
        if (/\.(ini|nt)$/i.test(entry.name)) {
            mark(file, Buffer.from(fs.readFileSync(original, 'latin1').replace(sourcePattern, () => install), 'latin1'));
        } else {
            fs.copyFileSync(original, file, fs.constants.COPYFILE_EXCL);
            const sha256 = hashFile(original);
            assert.equal(hashFile(file), sha256, 'Guest copy identity mismatch: ' + relative);
            identities.push({ path: relative, sha256 });
        }
    }
    record('guest-copy-identities.json', identities);
    await fixtureCommand('create-win31-profile', [install, DisablePaging ? 'nopaging' : 'default'], 'profile.log');
    if (InstanceDriver) {
        await fixtureCommand('enable-instance', [install], 'instance-preparation.log');
        verifyDriver('INSIGNIA.386', 'instance-driver.json');
    }
    if (NativePair) {
        const release = name => path.join(repo, 'assets/release', name);
        await runGuestCommand('prepare-guest-ini', [install, 'Drivers', output, '31',
            release('mltitask.386'), release('INSIGNIA.386'), '-', '-', '-'], output, 'native-driver-preparation.log');
        verifyDriver('MLTITASK.386', 'native-driver.json');
    }
    save(patch('WIN.PIF'), 'WIN.PIF');
    save(guest('SYSTEM.INI'), 'SYSTEM.INI');
    const pif = await runOwned(path.join(repo, 'assets/release/PIF.EXE'), ['show', patch('WIN.PIF')],
        { stdout: out('pif-profile.txt'), timeout: 10000 });
    assert.equal(pif.exit, 0, 'Invalid Win31 profile');

    await fixtureCommand('copy-win31-package', [runtime, packageRoot], 'package-copy.log');
    saveRuntimeManifest(packageRoot, out('components.json'));
    fs.mkdirSync(drive(''));
    mark(drive('MARKER.TXT'), 'MAPPED');
    if (!NoMapping) {
        fs.writeFileSync(path.join(packageRoot, 'ntvdm64.ini'), '[Drives]\r\nC=' + drive('') + '\r\n', 'ascii');
        save(path.join(packageRoot, 'ntvdm64.ini'), 'ntvdm64.ini');
    }
    if (VmPair) {
        for (const role of ['A', 'B']) fs.mkdirSync(drive(role));
        await fixtureCommand('prepare-vm-pair', [install, output, NoMapping ? 'native' : 'mapped',
            ExecParent ? 'exec' : 'batch', LowDos ? 'low' : NoUmb ? 'noumb' : 'default', NativePair ? 'host' : 'dos'], 'pair-build.log');
        if (NativePair) {
            fs.copyFileSync(path.join(fixtures, 'HOSTPAIR.EXE'), drive('HOST.EXE'), fs.constants.COPYFILE_EXCL);
            record('native-helper.json', { path: drive('HOST.EXE'), sha256: hashFile(drive('HOST.EXE')) });
        }
    }

    const workers = binary => processRowsForImage(path.join(binary, 'ntvdm.exe'));
    function release(role) {
        if (NativePair) mark(drive(role + '/HOST.GO'), 'go');
        mark(patch(role + '.GO'), 'go');
    }
    const RuntimeWatch = (VmPair || map) ? {
        async sample(_stage, binary) {
            started ??= performance.now();
            if (VmPair) {
                for (const role of ['A', 'B']) assert(!has(role + '.ERR'), 'VM ' + role + ' reported failure');
                if (!pairSecond) assert(!has(second + '.RET'), 'Unreleased VM ' + second + ' has a COMMAND return marker');
                if (!pairReleased && ['A', 'B'].every(role => has(role + '.RUN') &&
                        (!NativePair || fs.existsSync(drive(role + '/HOST.RUN'))))) {
                    const handles = ['A', 'B'].map(role => {
                        const bytes = fs.readFileSync(patch(role + '.RUN'));
                        assert.equal(bytes.length, 3, 'Invalid VM handle witness');
                        save(patch(role + '.RUN'), role + '.RUN');
                        if (NativePair) assert.equal(fs.readFileSync(drive(role + '/HOST.RUN'), 'ascii'), role, 'Native cwd identity mismatch');
                        return bytes.readUInt16LE(1);
                    });
                    assert.notEqual(...handles, 'Not two distinct guest VM handles');
                    const rows = workers(binary);
                    record('both-vm-workers.json', rows);
                    assert.equal(rows.length, 1, 'Two VM markers must be attributed to a single worker');
                    release(FirstVm);
                    pairReleased = true;
                }
                if (pairReleased && !pairSecond && has(FirstVm + '.END') && has(FirstVm + '.RET')) {
                    assert(!has(second + '.END'), 'Second VM finished before release');
                    if (NativePair) assert(fs.existsSync(drive(FirstVm + '/HOST.END')) &&
                        !fs.existsSync(drive(second + '/HOST.END')), 'Native completion order mismatch');
                    release(second);
                    pairSecond = true;
                }
                if (pairSecond && !pairDone && has(second + '.END') && has(second + '.RET')) {
                    for (const role of ['A', 'B']) {
                        assert.equal(fs.readFileSync(patch(role + '.RET'), 'ascii').trim(), 'OK', 'VM ' + role + ' return code witness failed');
                        for (const suffix of ['.END', '.RET']) save(patch(role + suffix), role + suffix);
                    }
                    mark(patch('ALL.DON'), 'done');
                    pairDone = true;
                }
            }
            if (map && !sampled && performance.now() - started > 15000 && (!SnapshotAfterPairInput || has('PAIR9.STP'))) {
                const rows = workers(binary);
                if (rows.length === 1) {
                    const [worker] = rows;
                    record('snapshot-target.json', worker);
                    const receipt = await runOwned(path.join(fixtures, 'ccpu-snapshot.exe'), [String(worker.pid), map],
                        { stdout: out('ccpu-snapshot.log'), stderr: out('ccpu-snapshot.err'), timeout: 10000 });
                    record('snapshot-process.json', receipt);
                    sampled = true;
                }
            }
        },
        verify() { assert(!VmPair || pairDone, 'Desktop exited before completing the VM pair'); }
    } : undefined;

    const matrix = await runPreparedWindowsDesktop({
        PackageRoot: packageRoot, InstallRoot: install, Observer: observer, OutputRoot: out('matrix'),
        Case: '386-dosonly0', TimeoutMs: 90000, RuntimeWatch, CaptureWindows, CloseSerialWarning,
        WindowsProbeImage: CloseSerialWarning ? undefined : VmPair ? out('pair/controller.exe') : !NoMapping && !StartupOnly ? path.join(fixtures, 'W31MAP.EXE') : undefined,
        SurfaceObserver: CaptureSurface ? path.join(fixtures, 'surface.exe') : undefined
    });
    if (CloseSerialWarning) {
        assert(matrix.serialClosed, 'No real serial warning termination');
        record('result.json', { passed: true, serialClosed: true, desktopAccepted: false });
        console.log('PASS Win31 serial warning termination: ' + output);
    } else {
        const result = drive('W31MAP.TXT');
        const guestFile = fs.existsSync(result);
        if (guestFile) save(result, 'guest-result.txt');
        const passed = matrix.normalExit && (VmPair ? pairDone : matrix.probeStarted && matrix.progmanAndMode &&
            (NoMapping || StartupOnly ? !guestFile : guestFile && fs.readFileSync(result, 'ascii') === 'WIN31-MAP-OK\r\n'));
        record('result.json', { passed, vmPair: !!VmPair, nativePair: !!NativePair, pairDone, firstVm: FirstVm,
            noMapping: !!NoMapping, startupOnly: !!StartupOnly, pagingDisabled: !!DisablePaging, execParent: !!ExecParent,
            lowDos: !!LowDos, noUmb: !!NoUmb, guestFile, matrixExit: 0 });
        assert(passed, 'Win31 mapped-drive assertions failed: ' + output);
        console.log('PASS Win31 enhanced mapped-drive assertions: ' + output);
    }
} catch (failure) {
    fs.writeFileSync(out('failure.txt'), failure.stack + '\n');
    if (owned) for (const role of ['A', 'B']) for (const ext of ['RUN', 'END', 'ERR', 'RET', 'PAR', 'DBG']) {
        if (has(role + '.' + ext)) save(patch(role + '.' + ext), role + '.' + ext);
    }
    if (!fs.existsSync(out('result.json'))) record('result.json', { passed: false, pairDone, error: failure.message });
    throw failure;
} finally {
    try {
        if (owned) {
            if (NativePair) for (const role of ['A', 'B']) if (fs.existsSync(drive(role))) {
                fs.cpSync(drive(role), out('native-' + role), { recursive: true, force: false, errorOnExist: true });
            }
            if (VmPair && fs.existsSync(guest('PATCH'))) for (const name of fs.readdirSync(guest('PATCH'))) {
                if (/^(?:PAIR.*\.ST.*|.*\.PAR)$/i.test(name)) save(patch(name), name);
            }
        }
    } finally {
        try {
            if (owned) removeGuestProbeCopy(install, output, source);
            fs.rmSync(packageRoot, { recursive: true, force: true });
        }
        finally { fs.writeFileSync(path.join(fixtures, 'latest-win31-run.txt'), output + '\n'); }
    }
}
