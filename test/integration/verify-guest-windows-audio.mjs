import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from './prepare-guest-probe-copy.mjs';
import { runtimeWorkerPid } from './observation/runtime-package.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from './run-prepared-windows-desktop.mjs';
import { verifyBiosGrid, captureDosFullscreenRoundtrip, prepareDosFullscreenRoundtrip, verifyDosFullscreenRoundtrip } from './verify-guest-desktop-startup.mjs';

const { Version, Kind, PackageRoot, InstallSource, Observer, OutputRoot, ProbeInstallRoot, SurfaceObserver,
    LfnAddonRoot, MidiPort = '-1', FullscreenRoundtrip = '0' } =
    fixtureOptions(['Version', 'Kind', 'PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'],
        ['ProbeInstallRoot', 'SurfaceObserver', 'MidiPort', 'FullscreenRoundtrip', 'LfnAddonRoot']);
assert(['31', '95'].includes(Version) && ['wav', 'midi', 'both'].includes(Kind), 'Unknown Windows audio case');
assert(FullscreenRoundtrip === '0' || (FullscreenRoundtrip === '1' && Kind === 'both'), 'Fullscreen roundtrip requires paired audio');
const roundtrip = FullscreenRoundtrip === '1';
const timeout = roundtrip ? 210000 : 150000;
const kinds = Kind === 'both' ? ['wav', 'midi'] : [Kind];
const midi = kinds.includes('midi');
const port = Number(MidiPort);
assert(Number.isInteger(port) && port >= -1 && port <= 31 && (midi || port === -1), 'Invalid MIDI port for the selected case');
const windows95 = Version === '95';
const driverWitness = windows95 && roundtrip;
const source = fs.realpathSync(InstallSource);
const observer = fs.realpathSync(Observer);
const release = path.join(repo, 'assets/release');
const destination = path.resolve(ProbeInstallRoot ?? freshGuestProbePath(Version, source));
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const copyRoot = path.join(out, 'copy');
assert(!fs.existsSync(destination), 'Use a fresh owned installation');
const cases = kinds.map(kind => {
    const prefix = Kind === 'both' && kind === 'midi' ? 'M' : '';
    const evidence = Kind === 'both' ? path.join(out, kind) : out;
    if (evidence !== out) fs.mkdirSync(evidence);
    return { kind, marker: path.join(destination, prefix + 'SNDACT.BIN'),
        ready: path.join(destination, prefix + 'SNDRDY.BIN'),
        mci: path.join(destination, prefix + 'MCI.BIN'), evidence,
        port: kind === 'midi' ? port : -1 };
});

async function observeEndpoint(stage, endpoint, { marker, ready, mci, evidence }, signal) {
    const deadline = Date.now() + timeout + 30000;
    while (!fs.existsSync(marker)) {
        assert(Date.now() < deadline, 'Guest MCI start marker timed out');
        await delay(50, undefined, { signal });
    }
    const start = performance.now();
    const timing = [];
    let finished = false, seen = 0;
    const controller = new AbortController();
    const pid = runtimeWorkerPid(observer, stage);
    assert(pid, 'No guest worker at MCI start');
    const audio = runOwned(endpoint, [ready, pid], {
        signal: AbortSignal.any([signal, controller.signal]), stdout: path.join(evidence, 'audio-output.txt'), stderr: path.join(evidence, 'audio-output.err'), timeout: 70000,
        onSpawn: pid => writeJson(path.join(evidence, 'audio-process.json'), { pid, path: endpoint, ready, start: new Date().toISOString() })
    }).then(result => ({ result }), error => ({ error })).finally(() => { finished = true; });
    try {
        while (!finished) {
            const records = Math.floor((fs.statSync(mci, { throwIfNoEntry: false })?.size ?? 0) / 20);
            if (records > seen) {
                timing.push({ records, hostElapsedMs: Math.round(performance.now() - start) });
                seen = records;
            }
            await delay(20, undefined, { signal });
        }
    } finally {
        controller.abort();
        await audio;
        writeJson(path.join(evidence, 'host-mci-timing.json'), timing);
    }
    const { result, error } = await audio;
    if (error) throw error;
    assert.equal(result.exit, 0, 'Expected rendered 500Hz/1000Hz sequence was not observed');
}

function readOperations({ mci, port }) {
    const bytes = fs.readFileSync(mci);
    const phases = port >= 0 ? [1, 6, 2, 3, 4] : [1, 2, 3, 4];
    assert.equal(bytes.length, 40 * phases.length, 'Expected two complete rounds of MCI records');
    const operations = [];
    for (let index = 0; index < 2 * phases.length; index++) {
        const at = index * 20;
        const round = 1 + Math.floor(index / phases.length);
        const phase = phases[index % phases.length];
        assert(bytes.toString('ascii', at, at + 4) === 'MCI2' && bytes.readUInt16LE(at + 4) === round &&
            bytes.readUInt16LE(at + 6) === phase && bytes.readUInt32LE(at + 8) === 0,
            'MCI operation ' + index + ' failed or was out of order');
        const guestElapsedMs = (bytes.readUInt32LE(at + 16) - bytes.readUInt32LE(at + 12)) >>> 0;
        operations.push({ round, phase, guestElapsedMs });
    }
    return operations;
}

function verifyWin95Drivers() {
    const patch = path.join(destination, 'PATCH');
    const instance = fs.readFileSync(path.join(patch, 'INSTANCE.BIN'));
    assert.equal(instance.length, 8, 'Incomplete DOS mouse instance receipt');
    assert.deepEqual([instance.readUInt16LE(0), instance.readUInt16LE(2), instance.readUInt16LE(6)],
        [1, 0, 0], 'INSIGNIA mouse instance or callback query failed');
    assert(instance.readUInt16LE(4) > 0 && instance.readUInt16LE(4) < 0xa000, 'Invalid callback segment');
    const receipt = fs.readFileSync(path.join(patch, 'W95DRV.BIN'));
    assert.equal(receipt.length, 60, 'Incomplete Win95 driver receipt');
    const dword = offset => receipt.readUInt32LE(offset);
    assert.deepEqual([dword(0), dword(4), dword(8)], [0x434d4d52, 1, 1], 'RMM DDT/list queries not witnessed');
    assert.deepEqual([dword(20), dword(24), dword(36)], [0x41525354, 1, 1], 'IOS TSR table publication not witnessed');
    assert(dword(28) && dword(32), 'IOS caller or previous table missing');
    assert.deepEqual([dword(40), dword(44), dword(48)], [0x50424450, 63, 0], 'PDB initialization incomplete or faulted');
    assert(dword(52) > 0, 'PDB PSP service calls not witnessed');
    const images = ['w9xcore.386', 'w9xlfn.386', 'W9XLFN.DLL', 'insignia.386'].map(name => {
        const sha256 = hashFile(path.join(patch, name));
        const expectedRoot = LfnAddonRoot && ['w9xlfn.386', 'W9XLFN.DLL'].includes(name) ? LfnAddonRoot : release;
        assert.equal(sha256, hashFile(path.join(expectedRoot, name)), 'Wrong staged driver: ' + name);
        return { name, sha256 };
    });
    writeJson(path.join(out, 'win95-drivers.json'), { images, mouseInstance: { registered: true, callback: true },
        rmm: { ddt: dword(4), list: dword(8) },
        ios: { publications: dword(24), canariesIntact: dword(36) === 1 },
        pdb: { readiness: dword(44), faults: dword(48), pspCalls: dword(52) } });
    const lfn = fs.readFileSync(path.join(patch, 'LFS.DON'));
    assert.equal(lfn.length, 128, 'Incomplete Win95 long filename receipt');
    const stat = index => lfn.readUInt32LE(index * 4);
    assert.equal(stat(24) & 0xffff, 4, 'The Win32 fixture did not execute inside Win95');
    assert.deepEqual([stat(0), stat(1), stat(10), stat(11), stat(20)], [0x314e464c, 1, 0x314e464c, 1, 1],
        `LFNCMP95 readiness or file I/O failed, guest error ${stat(21)}, initial query ${stat(22)}, bytes ${stat(23)}`);
    const requests = stat(12) - stat(2), successes = stat(13) - stat(3);
    assert(requests > 0 && successes > 0, 'The representative Win32 operation did not use the LFN driver');
    assert.equal(stat(25), 1, `Win95 volume query failed: ${stat(26)}`);
    const volume = { passed: true, serial: stat(27) };
    assert.deepEqual([stat(28), stat(29), stat(30), stat(31)], [0, 0, 65566, 1],
        `Guest LFN regression failed at stage ${stat(28)}, error ${stat(29)}`);
    const expected = Buffer.from(Array.from({ length: 65573 }, (_, i) => (i * 31 + 7) & 255));
    assert.deepEqual(fs.readFileSync(path.join(patch, 'LFRSRC.BIN')), expected);
    assert.deepEqual(fs.readFileSync(path.join(patch, 'LFRCOPY.BIN')), expected.subarray(3, -4));
    assert(fs.readdirSync(patch).includes('Sample directory'));
    for (const directory of ['Sample directory', 'SAMPLE~1']) {
        assert.deepEqual(fs.readFileSync(path.join(patch, directory, 'witness.bin')), Buffer.from('LFN-data'));
    }
    assert(!fs.existsSync(path.join(patch, '!$LFR$.TMP')));
    assert(!fs.existsSync(path.join(patch, 'LFN delete witness.tmp')));
    const regressions = { mappedSourceBytes: stat(30), renamedShortPath: true, singleFileDelete: true };
    const name = 'Long filename test.tmp';
    assert(fs.readdirSync(patch).includes(name), 'Host did not receive the exact long file name');
    assert.deepEqual(fs.readFileSync(path.join(patch, name)), Buffer.from('LFN-data'), 'Wrong long file contents');
    writeJson(path.join(out, 'win95-lfn.json'), { name, requests, successes, volume, regressions });
}

const controller = new AbortController();
let audio;
let desktopStarted = false;
try {
    const preflight = await runOwned(observer, ['--environment-check', midi ? '25' : '9', path.join(out, 'environment.txt')],
        { stdout: path.join(out, 'environment.stdout'), timeout: 15000 });
    assert.equal(preflight.exit, 0, 'Windows audio environment unavailable: ' + path.join(out, 'environment.txt'));
    const build = await buildFixture(['x64', 'audio-output-observer'], { stdout: path.join(out, 'audio-build.txt') });
    assert.equal(build.exit, 0, 'Audio endpoint observer build failed');
    const copy = await prepareGuestProbeCopy({ Version, InstallSource: source, InstallRoot: destination, OutputRoot: copyRoot,
        DriverImage: path.join(release, 'mltitask.386'), InstanceDriver: path.join(release, 'insignia.386') });
    if (port >= 0) fs.writeFileSync(path.join(destination, 'MIDIPORT.CMD'), 'set probe port ' + port, 'ascii');
    writeJson(path.join(out, 'routing.json'), { midiPort: port, defaultMapper: port === -1 });
    const selection = [destination, copy.Task, Version, '0', '0', 'install'];
    if (!windows95) selection.push('2');
    await runGuestCommand('select-guest-launch', selection, out, 'select.txt');
    if (LfnAddonRoot) {
        assert(windows95, 'LFN candidate input is only valid for the Windows 95 gate');
        const lfnRoot = fs.realpathSync(LfnAddonRoot);
        const files = ['w9xlfn.386', 'W9XLFN.DLL'];
        await runGuestCommand('prepare-test-inputs', ['-GuestPatch', destination, copy.Task,
            ...files.flatMap(name => [path.join(lfnRoot, name), name])], out, 'lfn-candidate-staging.txt');
        writeJson(path.join(out, 'lfn-candidate-inputs.json'), files.map(name => {
            const sha256 = hashFile(path.join(lfnRoot, name));
            assert.equal(hashFile(path.join(destination, 'PATCH', name)), sha256);
            return { name, source: path.join(lfnRoot, name), sha256 };
        }));
    }
    const profileLog = path.join(out, 'profile-build.txt');
    const profile = await buildFixture(['x86', 'win31-profile', destination], { stdout: profileLog });
    assert.equal(profile.exit, 0, 'MCI witnesses did not build');
    const cache = /^NTVDM_PROFILE_BIN=(.+)\r?$/m.exec(fs.readFileSync(profileLog, 'utf8'))?.[1].trim();
    assert(cache, 'Missing guest fixture output directory');
    if (driverWitness) {
        const image = path.join(repo, 'build/.ninja/fixtures-x86/win95-lfncmp95/LFNTEST.EXE');
        const built = await buildFixture(['x86', 'win95-lfncmp95'], { stdout: path.join(out, 'lfn-build.txt') });
        assert.equal(built.exit, 0, 'Win95 LFN fixture build failed');
        await runGuestCommand('prepare-test-inputs', ['-GuestPatch', destination, copy.Task, image, 'LFNTEST.EXE'], out, 'lfn-stage.txt');
    }
    if (roundtrip) await prepareDosFullscreenRoundtrip({ cache, out, task: copy.Task, destination, packageRoot: PackageRoot,
        dosProbe: driverWitness ? 'ROUND95K.COM' : undefined });
    const image = path.join(cache, driverWitness ? 'ROUND95.EXE' : roundtrip ? 'ROUNDAUD.EXE' : Kind.toUpperCase() + '.EXE');
    const endpoint = path.join(repo, 'build/.ninja/fixtures-x64/audio-output-observer.exe');
    for (const testCase of cases) {
        const media = testCase.kind === 'midi' ? path.join(cache, 'AUDIO.MID') : path.join(repo, 'test/integration/win95-sound/TADA.WAV');
        fs.copyFileSync(media, path.join(destination, testCase.kind === 'midi' ? 'AUDIO.MID' : 'AUDIO.WAV'));
        testCase.mediaSha256 = hashFile(media);
    }
    if (midi) fs.copyFileSync(path.join(cache, 'MIDIOK.EXE'), path.join(destination, 'MIDIOK.EXE'));
    const inputs = { version: Version, kind: Kind, probe: hashFile(image),
        media: Kind === 'both' ? Object.fromEntries(cases.map(item => [item.kind, item.mediaSha256])) : cases[0].mediaSha256,
        endpoint: hashFile(endpoint),
        startupSource: hashFile(path.join(repo, 'test/integration/observation/win31_startup_contract.asm')),
        audioSource: hashFile(path.join(repo, 'test/integration/observation/win31_audio.inc')) };
    writeJson(path.join(out, 'inputs.json'), inputs);
    if (midi) writeJson(path.join(out, 'midi-inputs.json'), {
        image: hashFile(path.join(destination, 'MIDIOK.EXE')),
        source: hashFile(path.join(repo, 'test/integration/observation/win31_midi_warning.inc')),
        mediaSource: hashFile(path.join(repo, 'test/integration/observation/midi_tones.asm'))
    });
    function startAudio(stage) {
        audio = observeCases(stage);
    }
    async function observeCases(stage) {
        for (const testCase of cases) {
            try { await observeEndpoint(stage, endpoint, testCase, controller.signal); }
            catch (error) { testCase.endpointError = error; }
        }
    }
    desktopStarted = true;
    const matrix = await runPreparedWindowsDesktop({
        OnStage: startAudio, PackageRoot, InstallRoot: destination, Observer: observer, OutputRoot: path.join(out, 'runtime'),
        Case: '386-dosonly0', Windows95: windows95, WindowsProbeImage: image, SurfaceObserver,
        FullscreenRoundtrip: roundtrip, TimeoutMs: timeout
    });
    await audio;
    const results = cases.map(testCase => {
        try {
            const operations = readOperations(testCase);
            writeJson(path.join(testCase.evidence, 'operations.json'), operations);
            if (testCase.endpointError) throw testCase.endpointError;
            return { result: 'pass', version: Version, kind: testCase.kind,
                mciOperations: operations.length, midiPort: testCase.port, reopenRounds: 2,
                endpoint: '500Hz then1000Hz', probeSha256: inputs.probe, mediaSha256: testCase.mediaSha256,
                normalExit: matrix.normalExit, knownExitOne: matrix.knownExitOne,
                scope: 'Installed guest MCI and rendered worker process tree' };
        } catch (error) { return { result: 'fail', kind: testCase.kind, error: error.message }; }
    });
    for (const [index, result] of results.entries()) writeJson(path.join(cases[index].evidence, 'result.json'), result);
    if (roundtrip) {
        verifyDosFullscreenRoundtrip(matrix, destination, out);
        if (driverWitness) verifyWin95Drivers();
        writeJson(path.join(out, 'desktop-result.json'), { result: 'pass', fullscreenRoundtrip: true,
            normalExit: matrix.normalExit, knownExitOne: matrix.knownExitOne });
    }
    if (Kind === 'both') writeJson(path.join(out, 'result.json'), { version: Version, guestStarts: 1, fullscreenRoundtrip: roundtrip, cases: results });
    assert(results.every(result => result.result === 'pass'), 'Audio failed: ' + JSON.stringify(results.filter(result => result.result !== 'pass')));
} catch (error) {
    const results = cases.map(({ kind, marker, evidence }) => {
        const resultPath = path.join(evidence, 'result.json');
        if (fs.existsSync(resultPath)) return JSON.parse(fs.readFileSync(resultPath, 'utf8'));
        const result = { kind, result: fs.existsSync(marker) ? 'incomplete' : 'not-run', error: error.message };
        writeJson(resultPath, result);
        return result;
    });
    if (Kind === 'both') writeJson(path.join(out, 'result.json'), { version: Version, desktopAttempted: desktopStarted, cases: results });
    throw error;
} finally {
    controller.abort();
    await audio;
    try {
        if (roundtrip) captureDosFullscreenRoundtrip(destination, out, false);
        if (driverWitness) for (const name of ['W95DRV.BIN', 'LFS.DON', 'INSTANCE.BIN', 'LFRSRC.BIN', 'LFRCOPY.BIN']) {
            const file = path.join(destination, 'PATCH', name);
            if (fs.existsSync(file)) fs.copyFileSync(file, path.join(out, name));
        }
        for (const name of ['MIDIDEV.BIN', 'MIDIACK.BIN', ...cases.map(item => path.basename(item.mci))]) {
            const file = path.join(destination, name);
            if (fs.existsSync(file)) fs.copyFileSync(file, path.join(out, name));
        }
    } finally {
        removeGuestProbeCopy(destination, copyRoot, InstallSource);
    }
}
if (roundtrip && !windows95) await verifyBiosGrid(PackageRoot, source, observer, out);
