import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from './prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from './run-prepared-windows-desktop.mjs';

const { Version, Kind, PackageRoot, InstallSource, Observer, OutputRoot, ProbeInstallRoot, SurfaceObserver, MidiPort = '-1' } =
    fixtureOptions(['Version', 'Kind', 'PackageRoot', 'InstallSource', 'Observer', 'OutputRoot'],
        ['ProbeInstallRoot', 'SurfaceObserver', 'MidiPort']);
assert(['31', '95'].includes(Version) && ['wav', 'midi'].includes(Kind), 'Unknown Windows audio case');
const midi = Kind === 'midi';
const port = Number(MidiPort);
assert(Number.isInteger(port) && port >= -1 && port <= 31 && (midi || port === -1), 'Invalid MIDI port for the selected case');
const windows95 = Version === '95';
const source = fs.realpathSync(InstallSource);
const observer = fs.realpathSync(Observer);
const release = path.join(repo, 'assets/release');
const destination = path.resolve(ProbeInstallRoot ?? freshGuestProbePath(Version, source));
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const copyRoot = path.join(out, 'copy');
const mci = path.join(destination, 'MCI.BIN');
assert(!fs.existsSync(destination), 'Use a fresh owned installation');

async function observeEndpoint(endpoint, signal) {
    const marker = path.join(destination, 'SNDACT.BIN');
    const ready = path.join(destination, 'SNDRDY.BIN');
    const deadline = Date.now() + 180000;
    while (!fs.existsSync(marker)) {
        assert(Date.now() < deadline, 'Guest MCI start marker timed out');
        await delay(50, undefined, { signal });
    }
    const start = performance.now();
    const timing = [];
    let finished = false, seen = 0;
    const controller = new AbortController();
    const audio = runOwned(endpoint, [ready], {
        signal: AbortSignal.any([signal, controller.signal]), stdout: path.join(out, 'audio-output.txt'), stderr: path.join(out, 'audio-output.err'), timeout: 70000,
        onSpawn: pid => writeJson(path.join(out, 'audio-process.json'), { pid, path: endpoint, ready, start: new Date().toISOString() })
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
        writeJson(path.join(out, 'host-mci-timing.json'), timing);
    }
    const { result, error } = await audio;
    if (error) throw error;
    assert.equal(result.exit, 0, 'Expected rendered 500Hz/1000Hz sequence was not observed');
}

function readOperations() {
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

const preflight = await runOwned(observer, ['--environment-check', midi ? '25' : '9', path.join(out, 'environment.txt')],
    { stdout: path.join(out, 'environment.stdout'), timeout: 15000 });
assert.equal(preflight.exit, 0, 'Windows audio environment unavailable: ' + path.join(out, 'environment.txt'));
const build = await buildFixture(['x64', 'audio-output-observer'], { stdout: path.join(out, 'audio-build.txt') });
assert.equal(build.exit, 0, 'Audio endpoint observer build failed');
const controller = new AbortController();
let audio;
try {
    const copy = await prepareGuestProbeCopy({ Version, InstallSource: source, InstallRoot: destination, OutputRoot: copyRoot,
        DriverImage: path.join(release, 'ntvdm64.386'), InstanceDriver: path.join(release, 'insignia.386') });
    if (port >= 0) fs.writeFileSync(path.join(destination, 'MIDIPORT.CMD'), 'set probe port ' + port, 'ascii');
    writeJson(path.join(out, 'routing.json'), { midiPort: port, defaultMapper: port === -1 });
    const selection = [destination, copy.Task, Version, '0', '0', 'install'];
    if (!windows95) selection.push('2');
    await runGuestCommand('select-guest-launch', selection, out, 'select.txt');
    const profileLog = path.join(out, 'profile-build.txt');
    const profile = await buildFixture(['x86', 'win31-profile', destination], { stdout: profileLog });
    assert.equal(profile.exit, 0, 'MCI witnesses did not build');
    const cache = /^NTVDM_PROFILE_BIN=(.+)\r?$/m.exec(fs.readFileSync(profileLog, 'utf8'))?.[1].trim();
    assert(cache, 'Missing guest fixture output directory');
    const image = path.join(cache, Kind.toUpperCase() + '.EXE');
    const media = midi ? path.join(cache, 'AUDIO.MID') : path.join(repo, 'test/integration/win95-sound/TADA.WAV');
    const endpoint = path.join(repo, 'build/.ninja/fixtures-x64/audio-output-observer.exe');
    fs.copyFileSync(media, path.join(destination, midi ? 'AUDIO.MID' : 'AUDIO.WAV'));
    if (midi) fs.copyFileSync(path.join(cache, 'MIDIOK.EXE'), path.join(destination, 'MIDIOK.EXE'));
    const inputs = { version: Version, kind: Kind, probe: hashFile(image), media: hashFile(media), endpoint: hashFile(endpoint),
        startupSource: hashFile(path.join(repo, 'test/observation/win31_startup_contract.asm')),
        audioSource: hashFile(path.join(repo, 'test/observation/win31_audio.inc')) };
    writeJson(path.join(out, 'inputs.json'), inputs);
    if (midi) writeJson(path.join(out, 'midi-inputs.json'), {
        image: hashFile(path.join(destination, 'MIDIOK.EXE')),
        source: hashFile(path.join(repo, 'test/observation/win31_midi_warning.inc')),
        mediaSource: hashFile(path.join(repo, 'test/observation/midi_tones.asm'))
    });
    audio = observeEndpoint(endpoint, controller.signal).then(() => null, error => error);
    const matrix = await runPreparedWindowsDesktop({
        PackageRoot, InstallRoot: destination, Observer: observer, OutputRoot: path.join(out, 'runtime'),
        Case: '386-dosonly0', Windows95: windows95, WindowsProbeImage: image, SurfaceObserver
    });
    const operations = readOperations();
    writeJson(path.join(out, 'operations.json'), operations);
    const audioError = await audio;
    if (audioError) throw audioError;
    writeJson(path.join(out, 'result.json'), {
        result: 'pass', version: Version, kind: Kind, mciOperations: operations.length, midiPort: port,
        reopenRounds: 2, endpoint: '500Hz then1000Hz', probeSha256: inputs.probe, mediaSha256: inputs.media,
        normalExit: matrix.normalExit, knownExitOne: matrix.knownExitOne,
        scope: 'Installed guest MCI and rendered endpoint; no process-exclusive capture claim'
    });
} finally {
    controller.abort();
    await audio;
    try {
        for (const name of ['MIDIDEV.BIN', 'MIDIACK.BIN', 'MCI.BIN']) {
            const file = path.join(destination, name);
            if (fs.existsSync(file)) fs.copyFileSync(file, path.join(out, name));
        }
    } finally {
        removeGuestProbeCopy(destination, copyRoot, InstallSource);
    }
}
