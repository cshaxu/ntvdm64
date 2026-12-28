import assert from 'node:assert/strict';
import { capturedTool, spawnSync, privateDesktop, observerJob } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { scratchDirectory, withEvidence, buildOwnedPath, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { findPackageProcess, pinTestProcess, stageProcessRows, stopTestPackageProcess } from '../observation/pinned-test-process.mjs';
import { inspectPhysicalRuntimeStage, retirePhysicalRuntimeUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { prepareProbeBatch } from '../dos/probe-batch.mjs';
import { observer } from './observe-private-dos.mjs';

const fixtures = path.join(process.env.NTVDM_TEMP, 'private-drives');
const system = path.join(process.env.SystemRoot, 'System32');
const command = path.join(system, 'cmd.exe');
const subst = path.join(system, 'subst.exe');
const switches = ['SetupSkipScan', 'SetupContinue', 'SetupForceDos', 'NoMapping', 'SkipBuild',
    'InvalidTarget', 'RequireBootCleanup', 'CancelOnReady', 'ForceKill', 'RetainSetup', 'MapRuntimeDrive', 'MirrorRuntimeFiles',
    'IsolateRawDisks', 'RuntimeBootFiles', 'ExpectRuntimeDriveRejection', 'NativeLaunchHostPathControl',
    'NativeLaunchCheck', 'OpenCreateOnly', 'PackageTemp', 'LfnPathCheck', 'LfnFileCheck', 'AddedDriveCheck', 'SubstCheck',
    'PifSearchCheck', 'InvalidSearchItem'];
const values = ['ProbeRoot', 'SetupPayload', 'SetupQualifyingWindows', 'SetupVdd', 'SetupAddon', 'SetupTimeoutMs', 'SetupMedia',
    'SystemTransferProgram', 'SystemTransferSource', 'SubstReleaseGate', 'NativeLaunchSnapshotMap'];

function options(args) {
    const flags = {};
    const named = [];
    for (let i = 0; i < args.length; ++i) {
        const name = switches.find(flag => ['-' + flag.toLowerCase(),
            '--' + flag.replace(/[A-Z]/g, (c, pos) => (pos ? '-' : '') + c.toLowerCase())].includes(args[i].toLowerCase()));
        if (!name) named.push(args[i], args[++i]);
        else {
            assert(!flags[name], 'Duplicate switch: ' + name);
            flags[name] = true;
        }
    }
    return { ...fixtureOptions(['PackageRoot'], values, named), ...flags };
}

function hostDrive(letter) {
    try {
        fs.statSync(letter + ':\\');
        return true;
    } catch (error) {
        if (error.code === 'ENOENT') return false;
        if (error.code === 'EACCES' || error.code === 'EPERM' || error.code === 'ENODEV') return true;
        throw error;
    }
}

function currentSubst() {
    const result = spawnSync(subst, [], { ...capturedTool, encoding: 'utf8', timeout: 5000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Could not query SUBST ownership');
    const entries = new Map();
    for (const line of result.stdout.split(/\r?\n/).filter(Boolean)) {
        const record = /^([A-Z]):\\?:\s*=>\s*(.+)$/i.exec(line);
        assert(record, 'Unexpected SUBST row: ' + line);
        entries.set(record[1].toUpperCase(), path.normalize(record[2].trim()));
    }
    return entries;
}

function files(root) {
    return fs.readdirSync(root, { recursive: true, withFileTypes: true }).map(entry => {
        const full = path.join(entry.parentPath, entry.name);
        return { full, path: '\\' + path.relative(root, full), directory: entry.isDirectory(),
            bytes: entry.isDirectory() ? 0 : fs.statSync(full).size };
    });
}

export async function runPrivateDos(input, session) {
    const { PackageRoot, PathBatch, SetupPayload, SetupQualifyingWindows, SetupVdd, SetupAddon, SetupMedia, SetupSkipScan,
        SetupContinue, SetupForceDos, NoMapping, SystemTransferProgram, SystemTransferSource, SubstReleaseGate,
        SkipBuild, InvalidTarget, RequireBootCleanup, CancelOnReady, ForceKill, RetainSetup,
        MapRuntimeDrive, MirrorRuntimeFiles, IsolateRawDisks, RuntimeBootFiles, ExpectRuntimeDriveRejection,
        NativeLaunchHostPathControl, NativeLaunchSnapshotMap, NativeLaunchCheck, OpenCreateOnly, PackageTemp,
        LfnPathCheck, LfnFileCheck, AddedDriveCheck, SubstCheck, PifSearchCheck, InvalidSearchItem } = input;
    const setupTimeout = Number(input.SetupTimeoutMs ?? 30000);
    assert(Number.isInteger(setupTimeout) && setupTimeout >= 30000 && setupTimeout <= 3600000, 'Invalid Setup timeout');
    assert(!(SetupSkipScan || SetupContinue || SetupForceDos) || SetupMedia, 'Setup options require media');
    assert(!SetupPayload || (SetupMedia && !SetupVdd && !SetupAddon && !SetupForceDos), 'Package Setup owns addon and ForceDOS selection');
    assert(!RetainSetup || SetupMedia, 'Retaining installation files requires Setup');
    assert(!SetupMedia || (IsolateRawDisks && !SystemTransferProgram), 'Setup requires raw-disk isolation and its own observer');
    assert(!SetupAddon || SetupMedia, 'Setup addon requires isolated Setup');
    assert(!SetupQualifyingWindows || SetupMedia, 'Qualification requires Setup');
    assert(!SetupVdd || SetupAddon, 'Setup VDD requires the addon');
    assert(!SetupContinue || SetupForceDos || SetupPayload, 'Setup continuation requires ForceDOS or the wrapper');
    assert(!SystemTransferSource || SystemTransferProgram, 'System source requires transfer observer');
    assert(!SystemTransferProgram || IsolateRawDisks, 'System transfer requires raw-disk isolation');
    assert(!IsolateRawDisks || (MapRuntimeDrive && MirrorRuntimeFiles && !NoMapping && !InvalidTarget),
        'Raw disk isolation requires a valid mapping and runtime-file mirror');
    assert(!OpenCreateOnly || !(LfnPathCheck || LfnFileCheck), 'LFN requires full DOS probe');
    assert(!PifSearchCheck || !(NoMapping || InvalidTarget || MapRuntimeDrive || OpenCreateOnly || LfnPathCheck || LfnFileCheck ||
        AddedDriveCheck || SubstCheck), 'PIF search requires standalone mapped case');
    assert(!InvalidSearchItem || PifSearchCheck, 'Invalid search item requires PIF search case');
    assert(!RuntimeBootFiles || (MapRuntimeDrive && !MirrorRuntimeFiles), 'Boot media cannot mirror all runtime files');
    assert(!RequireBootCleanup || !(NoMapping || InvalidTarget || PackageTemp), 'Boot cleanup requires valid mapping and default guest temp');
    assert(!CancelOnReady || (SubstCheck && RequireBootCleanup && !ExpectRuntimeDriveRejection), 'Cancel requires SUBST and boot cleanup');
    assert(!ForceKill || CancelOnReady, 'Force kill requires isolated cancellation');
    const gate = SubstReleaseGate ? buildOwnedPath(SubstReleaseGate) : undefined;
    assert(!gate || (SubstCheck && !CancelOnReady && !fs.existsSync(gate) && !fs.existsSync(gate + '.ready.json')),
        'Release gate requires a fresh ordinary SUBST test');
    assert(!AddedDriveCheck || !(OpenCreateOnly || LfnPathCheck || LfnFileCheck), 'Added-drive case must run separately');
    assert(!SubstCheck || !(AddedDriveCheck || OpenCreateOnly || LfnPathCheck || LfnFileCheck || NoMapping),
        'SUBST requires an isolated mapped run');
    assert(!(AddedDriveCheck || SubstCheck) || !hostDrive('R'), 'Guest drive test requires host R absent');
    assert(!NativeLaunchCheck || !(NoMapping || InvalidTarget || MapRuntimeDrive || SubstCheck || AddedDriveCheck || PifSearchCheck ||
        OpenCreateOnly || LfnPathCheck || LfnFileCheck), 'Native launch requires a standalone mapped case');
    assert(!NativeLaunchCheck || (!fs.existsSync('C:\\HOST.EXE') && !fs.existsSync('C:\\WORK')), 'Native host controls must be absent');
    assert(!NativeLaunchSnapshotMap || NativeLaunchCheck, 'Native snapshot requires NativeLaunchCheck');
    assert(!NativeLaunchHostPathControl || (NativeLaunchCheck && !NativeLaunchSnapshotMap),
        'Host path control requires native launch without snapshot');
    const probe = PathBatch ? 'PATHS.COM' : [
        [SetupMedia, 'DRVSETUP.COM'], [SystemTransferProgram, 'DRVSYS.COM'], [NativeLaunchHostPathControl, 'DRVNHST.COM'],
        [NativeLaunchSnapshotMap, 'DRVNOBS.COM'], [NativeLaunchCheck, 'DRVNAT.COM'], [SubstCheck, 'DRVSUB.COM'],
        [AddedDriveCheck, 'DRVADD.COM'], [LfnFileCheck, 'DRVLFIO.COM'], [LfnPathCheck, 'DRVLFN.COM'], [OpenCreateOnly, 'DRVOPEN.COM']
    ].find(([mode]) => mode)?.[1] ?? 'DRVTEST.COM';

    fs.mkdirSync(fixtures, { recursive: true });
    if (!SetupMedia) return withEvidence('dos', input.OutputRoot ?? (gate && gate + '.output'), observe);
    const output = scratchDirectory('dos');
    try { return await observe(output); }
    finally { fs.writeFileSync(path.join(fixtures, 'latest-dos-run.txt'), output + '\n'); }

    async function observe(output) {
        const out = name => path.join(output, name);
        const record = (name, value) => writeJson(out(name), value);
        function digest(file) {
            return { Path: file, Hash: hashFile(file), Algorithm: 'SHA256' };
        }
        async function cmdScript(script, args, label, timeout = 30000, stdin) {
            const receipt = await runOwned(command, ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, script), args)], {
                stdout: out(label + '.log'), stderr: out(label + '.err'), timeout, windowsVerbatimArguments: true, stdin
            });
            record(label + '-run.json', { ...receipt, script, args });
            assert.equal(receipt.exit, 0, 'Fixture command failed: ' + script);
        }
        if (!SkipBuild) await cmdScript('test/integration/private-drives/build-guest.cmd', [], 'build');
        const probeFile = path.join(input.ProbeRoot ?? fixtures, probe);
        const monitor = path.join(repo, 'build/.ninja/msvc-x64-release/monitor/monitor-rpc-test.exe');
        // The DOS parent checks each child's complete 0025h status. Separate
        // receipts prevent a later successful write from masking a missing one.
        const filesToStage = PathBatch ? prepareProbeBatch(output, probe,
            ['DRVOPEN.COM', 'DRVTEST.COM', 'DRVLFIO.COM', 'DRVNAT.COM', 'DRVNHST.COM'].map(name => ({
                file: path.join(input.ProbeRoot, name), exit: 37, args: 'B'
            })), 'tests\\') : [CancelOnReady ? monitor : probeFile];
        const execute = async (stage, binary) => {
            const drive = path.join(stage, 'drivec');
            const driveFile = name => path.join(drive, name);
            const has = name => fs.existsSync(driveFile(name));
            const copy = (name, to = name) => fs.copyFileSync(driveFile(name), out(to));
            const env = { ...process.env, ...privateDesktop };
            for (const name of Object.keys(env)) if (name.toUpperCase() === 'PATH') delete env[name];
            env.PATH = binary + ';' + system;
            let otherRoot;
            let hostLetter;
            let ownedMapping;
            let watcher;
            let child;
            const control = new AbortController();
            async function exactWorker() {
                return findPackageProcess(stageProcessRows(stage), binary, 'ntvdm.exe');
            }
            async function retire() {
                retirePhysicalRuntimeUsers(inspectPhysicalRuntimeStage(stage), observer);
            }
            try {
                if (CancelOnReady) {
                    const folder = path.join(stage, 'tests');
                    fs.mkdirSync(folder);
                    const stagedProbe = path.join(folder, probe);
                    fs.copyFileSync(probeFile, stagedProbe, fs.constants.COPYFILE_EXCL);
                    assert.equal(hashFile(stagedProbe), hashFile(probeFile));
                    record('cancel-client-hash.json', digest(path.join(binary, path.basename(monitor))));
                }
                saveRuntimeManifest(stage, out('components.json'));
                record('instance.json', { run16Id: process.pid });
                fs.writeFileSync(out('stage.txt'), stage + '\n');
                if (PackageTemp) {
                    env.TEMP = env.TMP = path.join(stage, 'hosttemp');
                    fs.mkdirSync(env.TEMP);
                }
                fs.mkdirSync(drive);
                fs.writeFileSync(driveFile('MARKER.TXT'), 'MAPPED', 'ascii');
                if (!NoMapping) {
                    const target = InvalidTarget ? path.join(stage, 'missing') : drive;
                    const lines = ['[Drives]', 'C=' + target];
                    if (AddedDriveCheck) lines.push('R=' + target);
                    if (MapRuntimeDrive) {
                        const other = path.join(stage, 'driveroot');
                        otherRoot = path.join(other, stage.slice(3));
                        const tests = path.join(otherRoot, 'tests');
                        fs.mkdirSync(tests, { recursive: true });
                        fs.copyFileSync(probeFile, path.join(tests, probe));
                        if (RuntimeBootFiles) {
                            const guestSystem = path.join(otherRoot, 'system32');
                            fs.mkdirSync(guestSystem);
                            const hashes = {};
                            for (const name of ['NTDOS.SYS', 'COMMAND.COM']) {
                                const source = path.join(binary, name);
                                const dest = path.join(guestSystem, name);
                                fs.copyFileSync(source, dest, fs.constants.COPYFILE_EXCL);
                                hashes[name] = hashFile(source);
                                assert.equal(hashFile(dest), hashes[name], name + ' identity mismatch');
                            }
                            record('runtime-boot-files.json', hashes);
                        }
                        if (MirrorRuntimeFiles) for (const name of ['system32', 'system', 'softpc', 'SYSTEM.INI']) {
                            const source = path.join(stage, name);
                            if (fs.existsSync(source)) fs.cpSync(source, path.join(otherRoot, name), { recursive: true });
                        }
                        lines.push(stage[0] + '=' + other);
                    }
                    if (IsolateRawDisks) for (const letter of 'ABCDEFGHIJKLMNOPQRSTUVWXYZ') {
                        if (letter !== 'C' && letter !== stage[0]) lines.push(letter + '=' + drive);
                    }
                    const ini = lines.join('\r\n') + '\r\n';
                    fs.writeFileSync(path.join(stage, 'ntvdm64.ini'), ini, 'ascii');
                    fs.writeFileSync(out('ntvdm64.ini'), ini, 'ascii');
                }
                if (SetupQualifyingWindows) {
                    const qualifier = fs.realpathSync(SetupQualifyingWindows);
                    fs.cpSync(qualifier, driveFile('W31'), { recursive: true,
                        filter: file => path.relative(qualifier, file).split(path.sep)[0].toLowerCase() !== 'patch' });
                    record('w31-qualifier-files.json', files(driveFile('W31')).filter(row => !row.directory)
                        .map(row => ({ relative: row.path, sha256: hashFile(row.full), bytes: row.bytes })));
                }
                if (SetupVdd) {
                    fs.copyFileSync(SetupVdd, path.join(binary, 'W9XFAT.DLL'));
                    fs.copyFileSync(SetupVdd, out('W9XFAT.DLL'));
                }
                if (SetupAddon) {
                    assert.equal(path.extname(SetupAddon).toLowerCase(), '.sys', 'Setup addon must be W9XFAT.SYS');
                    fs.copyFileSync(SetupAddon, driveFile('W9XFAT.SYS'));
                    copy('W9XFAT.SYS');
                    for (const dir of [binary, path.join(otherRoot, 'system32')]) {
                        fs.appendFileSync(path.join(dir, 'CONFIG.NT'), '\r\ndevice=C:\\W9XFAT.SYS\r\n', 'ascii');
                    }
                    record('addon-input.json', digest(out('W9XFAT.SYS')));
                }
                if (SetupMedia) {
                    fs.copyFileSync(probeFile, out(probe));
                    record('observer-input.json', digest(out(probe)));
                    fs.cpSync(SetupMedia, driveFile('SETUPIN'), { recursive: true });
                    record('setup-inputs.json', files(driveFile('SETUPIN')).filter(row => !row.directory).map(row => digest(row.full)));
                }
                if (SystemTransferProgram) {
                    fs.copyFileSync(SystemTransferProgram, driveFile('SYS.COM'));
                    record('system-transfer-input.json', digest(SystemTransferProgram));
                    if (SystemTransferSource) {
                        fs.cpSync(SystemTransferSource, driveFile('SYSIN'), { recursive: true });
                        record('system-source-inputs.json', fs.readdirSync(driveFile('SYSIN'), { withFileTypes: true })
                            .filter(entry => entry.isFile()).map(entry => digest(driveFile('SYSIN/' + entry.name))));
                    }
                }
                if (NativeLaunchCheck) {
                    fs.mkdirSync(driveFile('WORK'));
                    if (PathBatch) fs.mkdirSync(driveFile('WORK/ALT'));
                    fs.copyFileSync(path.join(fixtures, 'HOST.EXE'), driveFile('HOST.EXE'));
                    if (NativeLaunchHostPathControl) {
                        fs.writeFileSync(driveFile('IMAGE.TXT'), driveFile('HOST.EXE'), 'ascii');
                        copy('IMAGE.TXT', 'image-control.txt');
                    }
                    record('native-image.json', digest(driveFile('HOST.EXE')));
                }
                let sourcePatch;
                if (SetupPayload) {
                    Object.assign(env, observerJob);
                    assert.equal(fs.realpathSync(SetupPayload).toLowerCase(), fs.realpathSync(path.join(repo, 'assets/release')).toLowerCase(), 'APPLY uses assets/release');
                    fs.writeFileSync(out('apply.input.txt'), driveFile('SETUPIN') + '\r\n');
                    await cmdScript('tools/win95-setup/APPLY.CMD', [], 'apply', 120000, out('apply.input.txt'));
                    hostLetter = [...'ZYXWVUTSRQPONMLKJIHGFED'].find(letter => !hostDrive(letter) &&
                        !currentSubst().has(letter));
                    assert(hostLetter, 'No unused host letter for owned Setup drive');
                    const mounted = await runOwned(subst, [hostLetter + ':', drive], { stdout: out('setup-mount.log'), timeout: 5000 });
                    assert.equal(mounted.exit, 0, 'Could not map owned Setup drive');
                    ownedMapping = hostLetter + ':\\';
                    assert.equal(currentSubst().get(hostLetter)?.toLowerCase(), drive.toLowerCase(),
                        'Mounted Setup drive differs from the owned copy');
                    fs.writeFileSync(out('setup-host-drive.txt'), hostLetter + ':\n');
                    console.log('Choose ' + hostLetter + ':\\WINDOWS as the Setup destination.');
                    sourcePatch = path.join(ownedMapping, 'SETUPIN', 'PATCH');
                    env.PATH = sourcePatch + ';' + env.PATH;
                    record('source-patch.json', fs.readdirSync(sourcePatch, { withFileTypes: true })
                        .filter(entry => entry.isFile()).map(entry => digest(path.join(sourcePatch, entry.name))));
                }
                if (PifSearchCheck) {
                    fs.mkdirSync(driveFile('BIN'));
                    fs.mkdirSync(driveFile('EMPTY'));
                    fs.renameSync(path.join(stage, 'tests', probe), driveFile('BIN/' + probe));
                    const profile = path.join(stage, 'tests/DRVSRCH.PIF');
                    fs.copyFileSync(input.SearchPif ?? path.join(repo, 'test/integration/observation/fixtures/memory-profile.pif'),
                        profile, fs.constants.COPYFILE_EXCL);
                    if (!input.SearchPif) {
                        const pif = path.join(repo, 'assets/release/PIF.EXE');
                        const update = await runOwned(pif, ['update', profile, '--program', probe, '--directory', 'C:\\EMPTY',
                            '--config', path.join(binary, 'config.nt'), '--autoexec', path.join(binary, 'autoexec.nt'),
                            '--close-on-exit'], { stdout: out('pif-update.log'), timeout: 30000 });
                        assert.equal(update.exit, 0, 'PIF creation failed');
                        const show = await runOwned(pif, ['show', profile], { stdout: out('pif-prepare.log'), timeout: 30000 });
                        assert.equal(show.exit, 0, 'PIF readback failed');
                    }
                    fs.copyFileSync(profile, out('DRVSRCH.PIF'));
                    env.PATH = (InvalidSearchItem ? '"C:\\BIN";' : '') + 'C:\\BIN;' + env.PATH;
                    fs.writeFileSync(out('search-path.txt'), env.PATH + '\n');
                }
                const report = out('observer.txt');
                const run16 = path.join(binary, 'run16.exe');
                const guest = path.join(stage, 'tests', PifSearchCheck ? 'DRVSRCH.PIF' : probe);
                const forcedos = path.join(binary, 'FORCEDOS.EXE');
                const timeoutMs = SetupMedia ? setupTimeout : 30000;
                const args = sourcePatch
                    ? [command, stage, report, '/d', '/c', path.join(sourcePatch, 'SETUP.CMD')]
                    : [run16, stage, report, '--wait', ...(SetupForceDos ? [forcedos] : []), guest];
                if (SetupForceDos) record('forcedos-input.json', digest(forcedos));
                args.push('--observation-timeout-ms', String(timeoutMs));
                if (SetupContinue) {
                    args.push('--observe-console-input-marker', 'ESC to continue with Setup', '--observe-console-input-escaped', '\\e');
                    if (!SetupSkipScan) args.push('--observe-console-input-next-marker',
                        'To continue, press ENTER. To quit Setup, press ESC.', '--observe-console-input-next-escaped', '\\r');
                }
                const watcherReport = out('worker-exit.txt');
                watcher = runOwned(path.join(fixtures, 'worker-exit.exe'), [path.join(binary, 'ntvdm.exe'), watcherReport], {
                    stdout: out('watcher.log'), stderr: out('watcher.err'), signal: control.signal, timeout: 95000,
                    onSpawn: pid => record('watcher-run.json', { pid, start: new Date().toISOString() })
                }).then(receipt => ({ receipt }), error => ({ error }));
                for (let attempts = 0; !fs.existsSync(watcherReport); ++attempts) {
                    assert(attempts < 100, 'Worker watcher did not start');
                    await delay(25);
                }

                let finished = false;
                child = runOwned(observer, args, {
                    cwd: stage, env, stdout: out('observer.log'), stderr: out('observer.err'), signal: control.signal,
                    timeout: timeoutMs + 15000, onSpawn: pid => record('run.json', { pid, start: new Date().toISOString(), arguments: args })
                }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { finished = true; });
                async function sample(worker, map, label) {
                    const receipt = await runOwned(path.join(fixtures, 'ccpu-snapshot.exe'), [String(worker.pid), fs.realpathSync(map)], {
                        stdout: out(label + '.log'), stderr: out(label + '.err'), timeout: 10000
                    });
                    record(label + '-run.json', { ...receipt, worker: worker.pid, map });
                    fs.writeFileSync(out(label + '.exit'), String(receipt.exit) + '\n');
                    return receipt.exit;
                }
                if (NativeLaunchSnapshotMap) {
                    const deadline = Date.now() + 20000;
                    while (!has('EXECSTAT.BIN')) {
                        assert(!finished && Date.now() < deadline, 'Native EXEC witness unavailable before snapshot');
                        await delay(50);
                    }
                    assert.equal(await sample(await exactWorker(), NativeLaunchSnapshotMap, 'native-snapshot'), 0);
                    fs.writeFileSync(driveFile('NATIVE.ACK'), 'done');
                }
                const setupMap = path.join(PackageRoot, 'system32/ntvdm.exe.map');
                if (SetupSkipScan && fs.existsSync(setupMap)) {
                    const timer = new AbortController();
                    try {
                        await Promise.race([child, delay(15000, undefined, { signal: timer.signal })]);
                    } finally {
                        timer.abort();
                    }
                    if (!finished) {
                        const workers = stageProcessRows(stage).filter(row => row.image.toLowerCase() === path.join(binary, 'ntvdm.exe').toLowerCase());
                        if (workers.length === 1) await sample(workers[0], setupMap, 'setup-snapshot');
                    }
                }

                let substIsolationObserved = false;
                let cancelledPid;
                if (SubstCheck) {
                    while (!finished && !substIsolationObserved) {
                        if (has('SUBST.ON')) {
                            assert(!hostDrive('R'), 'Guest SUBST changed host R');
                            if (gate) {
                                if (!fs.existsSync(gate + '.ready.json')) writeJson(gate + '.ready.json',
                                    { stage, output, ready: new Date().toISOString() });
                                if (!fs.existsSync(gate)) {
                                    await delay(50);
                                    continue;
                                }
                            }
                            substIsolationObserved = true;
                            if (CancelOnReady) {
                                const worker = await exactWorker();
                                const pinned = await pinTestProcess(observer, worker.pid, worker.image, out('cancel-handle.txt'));
                                try {
                                    assert(!has('RESULT.TXT'), 'Guest completed before cancellation');
                                    record('cancel-target.json', { ProcessId: worker.pid, CreationFileTime: pinned.created, ExecutablePath: worker.image });
                                    const receipt = ForceKill
                                        ? await stopTestPackageProcess(observer, stage, 'worker', pinned, out('force-kill.log'))
                                        : await runOwned(path.join(binary, path.basename(monitor)), ['--terminate', String(worker.pid), '--id=' + process.pid], {
                                            cwd: stage, env, stdout: out('cancel.out'), stderr: out('cancel.err'), timeout: 18000
                                        });
                                    record(ForceKill ? 'force-kill.json' : 'cancel-run.json', { ...receipt, target: worker.pid });
                                    if (!ForceKill) fs.writeFileSync(out('cancel.exit'), String(receipt.exit) + '\n');
                                    assert.equal(receipt.exit, 0, 'Worker cancellation failed');
                                    fs.writeFileSync(out('cancel-worker.exit'), String(await pinned.exit()) + '\n');
                                    cancelledPid = worker.pid;
                                } finally {
                                    await pinned.close();
                                }
                            } else fs.writeFileSync(driveFile('SUBST.ACK'), 'host-R-absent');
                        }
                        await delay(50);
                    }
                }
                const completed = await child;
                if (completed.error) throw completed.error;
                const timer = new AbortController();
                let watched;
                try {
                    watched = await Promise.race([watcher, delay(5000, undefined, { signal: timer.signal })]);
                } finally {
                    timer.abort();
                }
                const workerText = watched?.receipt?.exit === 0 ? fs.readFileSync(watcherReport, 'utf8') : '';
                const workerExitObserved = /^worker-exit=[0-9a-f]{8}\r?$/mi.test(workerText);
                const text = fs.readFileSync(report, 'utf8');
                if (RetainSetup) await retire();
                const guestFile = has('RESULT.TXT');
                if (guestFile) copy('RESULT.TXT', 'guest-result.txt');
                const mapped = files(drive);
                record('mapped-tree.json', mapped.map(({ path, directory, bytes }) => ({ path, directory, bytes })));
                if (SetupMedia) record('mapped-file-hashes.json', mapped.filter(row => !row.directory)
                    .map(row => ({ path: row.path, sha256: hashFile(row.full), bytes: row.bytes })));
                if (NativeLaunchCheck) for (const [name, target] of [['EXECSTAT.BIN', 'exec-status.bin'], ['WORK/HOST.OK', 'native-result.txt']]) {
                    if (has(name)) copy(name, target);
                }
                if (AddedDriveCheck) assert(!hostDrive('R'), 'Host R appeared during mapped test');
                if (SystemTransferProgram || SetupMedia) for (const name of ['SYSOUT.TXT', 'SYSSTAT.BIN', 'SETUPOUT.TXT',
                    'SETUPSTA.BIN', 'SETUPLOG.TXT', 'DETLOG.TXT', 'INT21.BIN', 'INT13.BIN']) {
                    if (has(name)) copy(name);
                }
                const exited = /^result=exited\r?$/m.test(text);
                const exitIs = code => new RegExp('^exit=0x' + code + '\\r?$', 'mi').test(text);
                const expected = OpenCreateOnly ? 'DOS-OPEN-CREATE-OK\r\n' : 'DOS-MAP-OK\r\n';
                if (PathBatch) {
                    for (const file of ['EXECSTAT.BIN', 'CONTROL.BIN']) {
                        copy(file);
                        const status = fs.readFileSync(out(file));
                        assert.equal(status.length, 6);
                        assert.equal(status.readUInt16LE(2) & 1, 0, file + ' EXEC failed');
                        assert.equal(status.readUInt16LE(4), 42, file + ' child status');
                    }
                    for (const [file, text] of [['CREATE.TXT', 'DOS-OPEN-CREATE-OK'], ['LONG.TXT', 'DOS-MAP-OK'],
                        ['MAPPED.TXT', 'DOS-MAP-OK'], ['HOSTPATH.TXT', 'DOS-MAP-OK'], ['WORK/ALT/HOST.OK', 'NATIVE-CWD-OK']]) {
                        copy(file, path.basename(file));
                        assert.equal(fs.readFileSync(out(path.basename(file)), 'ascii'), text + '\r\n');
                    }
                }
                let passed = exited && exitIs(PathBatch ? '00000000' : '00000025') && guestFile && fs.readFileSync(out('guest-result.txt'), 'ascii') === expected;
                if (CancelOnReady) {
                    passed = !!cancelledPid && workerExitObserved && workerText.split(/\r?\n/).includes('pid=' + cancelledPid) &&
                        !guestFile && has('SUBST.ON') && !has('SUBST.ACK') && exited && exitIs(ForceKill ? '0000042b' : '00000000');
                    if (ForceKill) passed &&= /^worker-exit=000004c7\r?$/mi.test(workerText);
                }
                if (RequireBootCleanup) {
                    const tempExists = has('temp') && fs.statSync(driveFile('temp')).isDirectory();
                    const residual = tempExists ? fs.readdirSync(driveFile('temp')) : [];
                    const clean = workerExitObserved && tempExists && residual.length === 0;
                    record('boot-cleanup.json', { passed: clean, workerExitObserved, residual });
                    passed &&= clean;
                }
                if (NativeLaunchCheck) passed &&= fs.existsSync(out('native-result.txt')) &&
                    fs.readFileSync(out('native-result.txt'), 'ascii') === 'NATIVE-CWD-OK\r\n';
                if (SubstCheck) passed &&= substIsolationObserved && !hostDrive('R');
                if (NoMapping) passed = exited && exitIs('0000000a') && !guestFile;
                if (InvalidTarget || ExpectRuntimeDriveRejection) passed = exited && exitIs('0000042b') && !guestFile;
                passed &&= completed.receipt.exit === 0;
                if (InvalidTarget) passed &&= /^worker-exit=00000002\r?$/m.test(workerText);
                if (ExpectRuntimeDriveRejection) passed &&= workerExitObserved && /^worker-exit=00000032\r?$/m.test(workerText);
                const result = {
                    setupForceDos: !!SetupForceDos, setupSkipScan: !!SetupSkipScan, setupObserved: !!SetupMedia,
                    systemTransferObserved: !!SystemTransferProgram, rawDisksIsolated: !!IsolateRawDisks, nativeLaunchHostPathControl: !!NativeLaunchHostPathControl,
                    passed, substIsolationObserved, packageTemp: !!PackageTemp, openCreateOnly: !!OpenCreateOnly, probe, pifSearchCheck: !!PifSearchCheck,
                    invalidSearchItem: !!InvalidSearchItem, noMapping: !!NoMapping, invalidTarget: !!InvalidTarget, runtimeDriveMapped: !!MapRuntimeDrive,
                    runtimeDriveRejectionExpected: !!ExpectRuntimeDriveRejection, runtimeFilesMirrored: !!MirrorRuntimeFiles,
                    runtimeBootFiles: !!RuntimeBootFiles, workerExitObserved, observerExit: completed.receipt.exit, guestFile, end: new Date().toISOString()
                };
                record('result.json', result);
                if (SetupPayload) {
                    assert.equal(completed.receipt.exit, 0, 'Setup observer failed: ' + output);
                    assert.match(text, /^result=(?:exited|timeout)\r?$/m, 'Incomplete Setup observation');
                    console.log('Setup observation retained for stage1 verification: ' + output);
                }
                else {
                    assert(passed, 'DOS mapping failed: ' + output);
                    if (CancelOnReady) record('cancel-result.json', {
                        beforeScopeCleanup: true, managedCancel: !!cancelledPid && !ForceKill, forceKill: !!ForceKill,
                        workerExited: workerExitObserved, guestCompleted: guestFile, hostRAbsent: !hostDrive('R')
                    });
                    console.log('PASS DOS mapping test assertions: ' + output);
                }
                return { stage, output, result };
            } finally {
                control.abort();
                await Promise.all([child, watcher]);
                try {
                    if (ownedMapping) {
                        assert.equal(currentSubst().get(hostLetter)?.toLowerCase(), drive.toLowerCase(),
                            'Setup mapping ownership changed');
                        const removed = await runOwned(subst, [hostLetter + ':', '/d'], {
                            stdout: out('setup-unmount.log'), timeout: 5000
                        });
                        assert.equal(removed.exit, 0, 'Could not retire test Setup mapping');
                    }
                } finally {
                    if (RetainSetup && fs.existsSync(drive)) {
                        await retire();
                        fs.cpSync(drive, out('retained-drivec'), { recursive: true });
                        fs.writeFileSync(out('retained-drivec-status.txt'),
                            'Stopped installation state; inspect Setup logs before classifying completion.\n');
                    }
                }
            }
        };
        if (session) return session(filesToStage, execute);
        return withPhysicalRuntimeStage(PackageRoot, observer, execute, {
            testFiles: filesToStage, testBesideBinary: Boolean(CancelOnReady), retireOwnedUsers: true,
            removeOnExit: Boolean(gate)
        });
    }
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    await runPrivateDos(options(process.argv.slice(2)));
}
