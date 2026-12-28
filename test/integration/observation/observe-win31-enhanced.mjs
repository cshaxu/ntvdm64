import { privateDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { pathToFileURL } from 'node:url';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { pinTestProcess, stageProcessRows, testProcessDescendants } from './pinned-test-process.mjs';
import { buildWindowInspector, readPrivateDesktopWindows } from './private-desktop-windows.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from './runtime-package.mjs';
import { bindPagedMap, buildPagedSnapshot, capturePagedSnapshot } from './read-ccpu-paged.mjs';

export function surfaceHash(file, region) {
    if (!region) return hashFile(file);
    const parts = region.split(',');
    assert(parts.length === 4 && parts.every(part => /^\s*\d+\s*$/.test(part)),
        'Desktop rectangle requires left,top,right,bottom');
    const [left, top, right, bottom] = parts.map(Number);
    const bmp = fs.readFileSync(file);
    assert(bmp.length >= 54 && bmp.toString('ascii', 0, 2) === 'BM' &&
        bmp.readUInt32LE(14) >= 40 && bmp.readUInt16LE(26) === 1 &&
        bmp.readUInt16LE(28) === 32 && bmp.readUInt32LE(30) === 0, 'Readiness requires uncompressed 32-bit BMP');
    const offset = bmp.readUInt32LE(10);
    const width = bmp.readInt32LE(18), height = -bmp.readInt32LE(22);
    assert(offset >= 54 && width > 0 && height > 0 && left < right && top < bottom && right <= width && bottom <= height &&
        width * height <= (bmp.length - offset) / 4, 'Invalid top-down BMP/crop extent');
    const hash = createHash('sha256');
    for (let y = top; y < bottom; y++) {
        const row = offset + y * width * 4;
        hash.update(bmp.subarray(row + left * 4, row + right * 4));
    }
    return hash.digest('hex').toUpperCase();
}

function readOptions(argv) {
    const switches = ['IgnoreDeniedDiskWarning', 'IgnoreIllegalOpcodeWarning', 'QuiescedGuestSnapshot',
        'EarlyGuestSnapshot', 'MouseExitSequence', 'PagedGuestSnapshot'];
    const split = argv.indexOf('--');
    const args = split < 0 ? argv : argv.slice(0, split);
    const flags = {}, named = [];
    for (let i = 0; i < args.length; ++i) {
        const flag = switches.find(name => ['-' + name.toLowerCase(),
            '--' + name.replace(/[A-Z]/g, (c, index) => (index ? '-' : '') + c.toLowerCase())].includes(args[i].toLowerCase()));
        if (flag) {
            assert(!flags[flag], 'Duplicate switch: ' + args[i]);
            flags[flag] = true;
        } else named.push(args[i], args[++i]);
    }
    return { ...fixtureOptions(['Observer', 'PackageRoot', 'Pif', 'BuildRoot'],
        ['SurfaceObserver', 'GuestObserver', 'GuestMap', 'GuestWorkerInput', 'RequiredTempDirectory', 'RunNotepadProbe',
            'DesktopReadyHash', 'DesktopReadyRegion', 'NotepadReadyHashes', 'MouseProbeRoot', 'ExitConfirmProbe',
            'ExitDialogRegion', 'ExitDialogHash', 'RetainAfterControllerExitMs', 'ObservationTimeoutMs'], named),
        ...flags, observerArguments: split < 0 ? [] : argv.slice(split + 1) };
}

export async function observeWin31Enhanced(options) {
    const { PackageRoot, Observer, Pif, BuildRoot, RequiredTempDirectory, IgnoreDeniedDiskWarning, IgnoreIllegalOpcodeWarning,
        SurfaceObserver, GuestObserver, GuestMap, GuestWorkerInput, PagedGuestSnapshot,
        QuiescedGuestSnapshot, EarlyGuestSnapshot, RunNotepadProbe,
        DesktopReadyHash, DesktopReadyRegion, NotepadReadyHashes, MouseProbeRoot, MouseExitSequence,
        ExitConfirmProbe, ExitDialogRegion, ExitDialogHash, observerArguments = [] } = options;
    const timeout = Number(options.ObservationTimeoutMs ?? 30000);
    const retention = Number(options.RetainAfterControllerExitMs ?? 0);
    assert(Number.isInteger(timeout) && timeout >= 10000 && timeout <= 600000, 'Invalid observation timeout');
    assert(Number.isInteger(retention) && retention >= 0 && retention <= 600000, 'Invalid controller retention');
    assert(!MouseProbeRoot || (!RunNotepadProbe && SurfaceObserver && DesktopReadyHash),
        'Mouse observation requires surface/desktop readiness and no concurrent keyboard sequence');
    assert(!MouseExitSequence || MouseProbeRoot, 'Exit mouse sequence requires mouse probe');
    assert(!ExitConfirmProbe || (MouseExitSequence && ExitDialogRegion && ExitDialogHash),
        'Exit confirmation requires an observed specific dialog rectangle/hash');
    const requiredTemp = RequiredTempDirectory && fs.realpathSync(RequiredTempDirectory);
    assert(!requiredTemp || fs.statSync(requiredTemp).isDirectory(), 'Missing direct launcher TEMP prerequisite');

    const observer = fs.realpathSync(Observer), pif = fs.realpathSync(Pif);
    const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
    const at = name => path.join(out, name);
    const log = (name, line) => fs.appendFileSync(at(name), line + '\r\n');
    if (requiredTemp) log('launch-precondition.txt', 'existing-temp=' + requiredTemp);
    const inspector = await buildWindowInspector(out);
    const actions = 1 | (IgnoreDeniedDiskWarning ? 2 : 0) | (IgnoreIllegalOpcodeWarning ? 4 : 0);
    const surface = SurfaceObserver && fs.realpathSync(SurfaceObserver);
    const guestProbe = GuestObserver && fs.realpathSync(GuestObserver);
    const map = GuestMap && fs.realpathSync(GuestMap);
    const paged = PagedGuestSnapshot || QuiescedGuestSnapshot;
    assert(!paged || map, 'Paged snapshots require --guest-map for the exact worker');
    const pagedHelper = paged && await buildPagedSnapshot(at('paged-snapshot-build.txt'));
    const mouseProbe = MouseProbeRoot && fs.realpathSync(MouseProbeRoot);
    const notepad = RunNotepadProbe && fs.realpathSync(RunNotepadProbe);
    const exitProbe = ExitConfirmProbe && fs.realpathSync(ExitConfirmProbe);
    const notepadHashes = (NotepadReadyHashes ?? '').toUpperCase().split(',');
    const extra = { retireOwnedUsers: true };

    return withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        saveRuntimeManifest(stage, at('runtime-manifest.json'));
        const pagedMap = paged && bindPagedMap(stage, map, GuestWorkerInput);
        const env = { ...process.env, ...privateDesktop };
        const report = at('observation.txt');
        const control = new AbortController();
        const pins = new Map();
        let owner, done = false;
        let nextDiscovery = 0, nextSnapshot = performance.now() + 5000, sample = 0;
        let last = '', inputPosted = false, textPosted = false, mousePosted = false, exitConfirmed = false;
        const pending = runOwned(observer, [path.join(binary, 'run16.exe'), stage, report, pif,
            '--observation-timeout-ms', String(timeout), ...observerArguments], {
            env, stdout: at('controller.stdout'), stderr: at('controller.stderr'), timeout: timeout + 15000,
            signal: control.signal, onSpawn(pid) { owner = pid; writeJson(at('controller.json'), { pid, stage }); }
        }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { done = true; });
        const fromStage = image => path.dirname(image).toLowerCase() === binary.toLowerCase();

        async function discover() {
            const staged = stageProcessRows(stage, owner).filter(row => fromStage(row.image));
            const descendants = testProcessDescendants(owner).filter(row => row.image.toLowerCase() === observer.toLowerCase());
            for (const row of [...staged, ...descendants]) {
                if (pins.has(row.pid)) continue;
                try {
                    const pin = await pinTestProcess(observer, row.pid, row.image, at('pin-' + row.pid + '.txt'),
                        { watchMs: timeout + retention + 15000 });
                    pins.set(row.pid, { pin, recordedModule: false, recordedExit: false });
                    if (EarlyGuestSnapshot && row.image.toLowerCase() === path.join(binary, 'ntvdm.exe').toLowerCase())
                        nextSnapshot = performance.now();
                } catch (error) {
                    log('probe-errors.txt', 'pid=' + row.pid + ' exact pin unavailable: ' + error.message);
                }
            }
            nextDiscovery = performance.now() + (EarlyGuestSnapshot ? 100 : 1000);
        }
        function recordPins() {
            for (const entry of pins.values()) {
                const { pin } = entry;
                const { base, size, exit } = pin.diagnostics();
                if (!entry.recordedModule && base && size) {
                    log('process-pins.txt', 'pid=' + pin.pid + ' image=' + pin.image + ' base=' + base + ' size=' + size);
                    entry.recordedModule = true;
                }
                if (!entry.recordedExit && exit !== undefined) {
                    log('process-exits.txt', 'pid=' + pin.pid + ' image=' + pin.image +
                        ' exit=0x' + exit.toString(16).toUpperCase().padStart(8, '0'));
                    entry.recordedExit = true;
                }
            }
        }
        async function probe(file, args, evidence, required = false) {
            const result = await runOwned(file, args.map(String), { stdout: evidence, timeout: 10000 });
            if (required) assert.equal(result.exit, 0, 'Probe failed: ' + evidence);
            return result.exit === 0;
        }
        function capture(pid, desktop, name, evidence) {
            return probe(surface, [pid, desktop, name], evidence);
        }
        async function sendMouse(pid, desktop, initial) {
            const input = [['corner', 1000, 1000, 0], ['file', -552, -400, 0], ['down', 0, 0, 1], ['up', 0, 0, 0]];
            if (MouseExitSequence) input.push(['exit-move', 25, 159, 0], ['exit-down', 0, 0, 1], ['exit-up', 0, 0, 0]);
            let previous = hashFile(initial);
            for (const [name, dx, dy, buttons] of input) {
                await probe(path.join(mouseProbe, 'probe.exe'),
                    [pid, desktop, path.join(mouseProbe, 'mouse-hook.dll'), dx, dy, buttons, at('mouse-' + name + '.txt')],
                    at('mouse-' + name + '.log'), true);
                const deadline = performance.now() + 3000;
                let attempt = 0, image, changed = false;
                do {
                    image = at('mouse-' + name + '-' + attempt++ + '.bmp');
                    if (await capture(pid, desktop, image, image + '.txt') && fs.existsSync(image)) {
                        const fresh = hashFile(image);
                        if (fresh !== previous) { previous = fresh; changed = true; break; }
                    }
                    await delay(50);
                } while (performance.now() < deadline);
                log('mouse-observations.txt', name + ' fresh-pixels=' + changed + ' capture=' + image);
            }
            if (MouseExitSequence) console.log('Exit sequence posted; waiting for the exact guest dialog: ' + desktop);
        }
        async function snapshot() {
            const desktop = 'NTVDMConsoleTest-' + owner;
            const active = [...pins.values()].map(entry => entry.pin).filter(pin => pin.alive() && fromStage(pin.image));
            const frontends = active.filter(pin => pin.image.toLowerCase() === path.join(binary, 'ntcon.exe').toLowerCase());
            const workers = active.filter(pin => pin.image.toLowerCase() === path.join(binary, 'ntvdm.exe').toLowerCase());
            if (surface && frontends.length === 1) {
                const [{ pid }] = frontends;
                const frame = at('surface-' + sample + '.bmp');
                if (await capture(pid, desktop, frame, at('surface-' + sample + '.txt')) && fs.existsSync(frame)) {
                    if (mousePosted && !exitConfirmed && exitProbe &&
                        surfaceHash(frame, ExitDialogRegion) === ExitDialogHash.toUpperCase()) {
                        await probe(exitProbe, [pid, desktop, '--enter'], at('exit-confirmation.txt'), true);
                        exitConfirmed = true;
                    }
                    const ready = DesktopReadyHash && (mouseProbe || notepad) &&
                        surfaceHash(frame, DesktopReadyRegion) === DesktopReadyHash.toUpperCase();
                    if (ready && mouseProbe && !mousePosted) {
                        await sendMouse(pid, desktop, frame);
                        mousePosted = true;
                    }
                    if (ready && notepad && !inputPosted) {
                        await probe(notepad, [pid, desktop], at('notepad-input.txt'), true);
                        inputPosted = true;
                    } else if (inputPosted && !textPosted && notepadHashes.includes(hashFile(frame))) {
                        await probe(notepad, [pid, desktop, 'enhanced-ok'], at('notepad-text-input.txt'), true);
                        textPosted = true;
                    }
                }
            }
            if ((guestProbe || pagedHelper) && map && workers.length === 1) {
                const [pin] = workers;
                const { cpuSeconds } = pin.diagnostics();
                log('cpu-times.txt', new Date().toISOString() + ' sample=' + sample + ' pid=' + pin.pid +
                    ' cpu=' + (cpuSeconds ?? 'unavailable'));
                if (guestProbe) await probe(guestProbe, [pin.pid, map], at('guest-' + sample + '.txt'));
                if (pagedHelper) {
                    const { exit } = await capturePagedSnapshot(pagedHelper, pin, pagedMap, at('paged-' + sample + '.json'),
                        { freeze: Boolean(QuiescedGuestSnapshot) });
                    log('paged-snapshot-results.txt', 'sample=' + sample + ' pid=' + pin.pid + ' exit=' + exit);
                }
            }
            sample++;
            nextSnapshot = performance.now() + 5000;
        }

        try {
            while (!done) {
                if (owner && performance.now() >= nextDiscovery) await discover();
                recordPins();
                if (owner && !done) {
                    let windows;
                    try {
                        windows = readPrivateDesktopWindows(inspector, owner, actions,
                            [...pins.values()].filter(entry => entry.pin.alive()).map(entry => entry.pin.pid));
                    } catch (error) {
                        log('probe-errors.txt', new Date().toISOString() + ' ' + error.message);
                    }
                    if (windows !== undefined && windows !== last) {
                        fs.appendFileSync(at('transitions.txt'), new Date().toISOString() + '\r\n' + windows);
                        process.stdout.write(windows);
                        last = windows;
                    }
                    if (windows !== undefined && performance.now() >= nextSnapshot) await snapshot();
                }
                if (!done) await delay(100);
            }
            const result = await pending;
            if (result.error) throw result.error;
            if (retention) {
                fs.writeFileSync(at('controller-retention.txt'), 'controller-exited=true\r\nretain-ms=' + retention + '\r\n');
                await delay(retention);
            }
            recordPins();
            log('controller-exit.txt', result.receipt.exit);
            const observation = fs.readFileSync(report, 'utf8');
            process.stdout.write(observation);
            if (fs.existsSync(report + '.console.txt')) process.stdout.write(fs.readFileSync(report + '.console.txt', 'utf8'));
            assert.equal(result.receipt.exit, 0, 'Native observer failed');
            assert.match(observation, /^result=exited\r?$/m, 'Guest exit was not observed');
        } finally {
            control.abort();
            await pending;
            await Promise.all([...pins.values()].map(entry => entry.pin.close()));
        }
    }, extra);
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href)
    await observeWin31Enhanced(readOptions(process.argv.slice(2)));
