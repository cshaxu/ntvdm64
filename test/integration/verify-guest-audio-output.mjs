import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { capturedTool, spawnSync, privateDesktop } from '../support/integration-process.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { findWorkers, reuseDesktopPreflight, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot, Case = 'all', DebugObserver } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['Case', 'DebugObserver']);
const variants = {
    media: { file: 'MEDPROBE.EXE', source: 'win16_media_probe.asm', environment: '25', group: 'shell', target: 'win16-shell-probes' },
    dosaudio: { file: 'SBAUDIO.COM', source: 'dos_audio_probe.asm', environment: '9', group: 'dos-audio', target: 'guest-dos-audio' }
};
assert(Case === 'all' || Object.hasOwn(variants, Case), 'Expected media, dosaudio or all');
const selected = Case === 'all' ? Object.entries(variants) : [[Case, variants[Case]]];
const observer = fs.realpathSync(Observer);
const runtime = fs.realpathSync(PackageRoot);
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const casePath = name => Case === 'all' ? path.join(root, name) : root;
const debuggerImage = DebugObserver ? fs.realpathSync(DebugObserver) : undefined;

const token = spawnSync('whoami.exe', ['/groups', '/fo', 'csv', '/nh'], { ...capturedTool, encoding: 'utf8', timeout: 10000 });
assert(!token.error && token.status === 0 && /\bS-1-16-8192\b/.test(token.stdout), 'Require desktop-capable medium token');
writeJson(path.join(root, 'runner-context.json'), { pid: process.pid, integrity: 'S-1-16-8192' });

for (const [name, item] of selected) {
    const out = casePath(name);
    if (out !== root) fs.mkdirSync(out);
    if (reuseDesktopPreflight(Number(item.environment))) continue;
    const environment = path.join(out, 'environment.txt');
    const result = await runOwned(observer, ['--environment-check', item.environment, environment],
        { stdout: environment + '.stdout', stderr: environment + '.stderr', timeout: 15000 });
    if (result.exit) throw new Error('ENVIRONMENT_BLOCKED audio prerequisites: ' + environment);
}
const guests = selected.map(([, item]) => ['x86', item.target]);
for (const [arch, target] of [...guests, ['x64', 'logon-environment'], ['x64', 'audio-output-observer']]) {
    const built = await buildFixture([arch, target], { stdout: path.join(root, 'build-' + target + '.log') });
    assert.equal(built.exit, 0, 'Fixture build failed: ' + target);
}
const audioImage = path.join(repo, 'build/.ninja/fixtures-x64/audio-output-observer.exe');
const envImage = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes');
const baseEnv = await logonEnvironmentVariables(envImage, path.join(root, 'environment-process.json'));

function pcmWave() {
    const wave = Buffer.alloc(844, 128);
    wave.write('RIFF', 0);
    wave.writeUInt32LE(836, 4);
    wave.write('WAVEfmt ', 8);
    wave.writeUInt32LE(16, 16);
    wave.writeUInt16LE(1, 20);
    wave.writeUInt16LE(1, 22);
    wave.writeUInt32LE(8000, 24);
    wave.writeUInt32LE(8000, 28);
    wave.writeUInt16LE(1, 32);
    wave.writeUInt16LE(8, 34);
    wave.write('data', 36);
    wave.writeUInt32LE(800, 40);
    return wave;
}

function dosResult(bytes) {
    assert.equal(bytes.length, 11);
    assert.equal(bytes.toString('ascii', 0, 4), 'SBA2');
    assert.deepEqual([...bytes.subarray(4, 7)], [170, 2, 1], 'DOS DSP reset/version mismatch');
    const irqCount = bytes.readUInt16LE(7);
    assert(irqCount, 'DMA completion IRQ absent');
    assert.equal(bytes.readUInt16LE(9), 1, 'Expected exactly one F2 delayed IRQ');
    return { reset: 170, version: '2.01', irqCount, probeIrqCount: 1, renderedTones: [500, 1000] };
}

function mediaResult(bytes) {
    assert.equal(bytes.length, 142);
    assert.equal(bytes.toString('ascii', 0, 4), 'MED1');
    const u16 = offset => bytes.readUInt16LE(offset);
    const words = (offset, count) => Array.from({ length: count }, (_, n) => u16(offset + 2 * n));
    const values = words(4, 11);
    assert.deepEqual(values.slice(5, 8), [2, 2, 257], 'Original multimedia failure contract');
    assert(values[8] && !values[9] && !values[10], 'Handle ownership mismatch');
    assert(![0, 165].includes(bytes[26]) && bytes[90] === 165 && bytes[91] === 165, 'Error buffer/guard mismatch');
    assert(values[0] && values[4] === 0, 'Wave device or PCM format unavailable');
    for (const offset of [92, 94, 96, 100, 102, 104]) assert.equal(u16(offset), 0, 'Tone wave operation failed');
    const done = flags => (flags & 3) === 3 && (flags & 16) === 0;
    assert(done(u16(98)), 'Tone header was not completed and dequeued');
    const lifecycle = words(124, 9);
    for (const index of [0, 1, 5, 7, 8]) assert.equal(lifecycle[index], 0, 'Wave lifecycle operation failed');
    assert((lifecycle[2] & 18) === 18 && (lifecycle[2] & 1) === 0, 'Second buffer was not still queued');
    assert.deepEqual(lifecycle.slice(3, 5), [33, 33], 'Pending operations must report WAVERR_STILLPLAYING');
    assert(done(lifecycle[6]), 'Reset did not return queued guest header');
    const midi = words(108, 3);
    if (values[2] > 0) assert.deepEqual(midi.slice(0, 2), [0, 0], 'MIDI open/close failed');
    const mciOpen = bytes.readUInt32LE(114);
    const mciClose = bytes.readUInt32LE(118);
    const mciDevice = u16(122);
    assert(mciOpen === 0 && mciClose === 0 && mciDevice, 'MCI waveaudio open/close failed');
    return { values, errorText: [...bytes.subarray(26, 92)], wave: words(92, 8), midi, mciOpen, mciClose, mciDevice, lifecycle };
}

async function observeAudio(name, item) {
    const out = casePath(name);
    const file = path.join(cache, item.group, item.file);
    const sources = [file, path.join(repo, 'test/integration/observation', item.source), envImage, audioImage,
        path.join(repo, 'test/integration/audio-output/audio_output_observer.c'), observer];
    writeJson(path.join(out, 'inputs.json'), sources.map(file => ({ file, sha256: hashFile(file) })));
    await withPhysicalRuntimeStage(runtime, observer, async (stage, binary) => {
        saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
        const tests = path.join(stage, 'tests');
        if (name === 'media') {
            const source = path.join(stage, 'system/MMSYSTEM.DLL');
            const local = path.join(tests, 'MMSYSTEM.DLL');
            fs.copyFileSync(source, local, fs.constants.COPYFILE_EXCL);
            assert.equal(hashFile(local), hashFile(source), 'App-local MMSYSTEM differs from the guest library');
            writeJson(path.join(out, 'guest-library.json'), { sha256: hashFile(local) });
            fs.writeFileSync(path.join(tests, 'T478.WAV'), pcmWave());
        }
        const env = { ...baseEnv, TEMP: stage, TMP: stage, ...privateDesktop,
            MVDM_WOW_WINDOW_TRACE_PATH: path.join(out, 'windows.txt') };
        writeJson(path.join(out, 'environment-shape.json'), Object.entries(env).map(([name, value]) => ({
            name, characters: name.length + value.length + 2
        })));
        const ready = path.join(out, 'audio-ready.txt');
        const output = path.join(out, 'audio-output.txt');
        const controller = new AbortController();
        let audio, guest, ended = false;
        try {
            const report = path.join(out, 'observer.txt');
            const args = [path.join(binary, 'run16.exe'), tests, report, '--wait', path.join(tests, item.file),
                '--observation-timeout-ms', '45000'];
            if (debuggerImage) {
                assert(args.every(arg => !arg.includes(String.fromCharCode(34))), 'Unsupported diagnostic argument');
                const exceptions = path.join(out, 'exceptions.txt');
                const command = args.map(arg => String.fromCharCode(34) + arg + String.fromCharCode(34)).join(' ');
                await runOwned(debuggerImage, ['--exe', observer, command, exceptions], {
                    env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 135000
                });
                throw new Error('Diagnostic debugger run; inspect exceptions');
            }
            guest = runOwned(observer, args,
                { env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 55000, signal: controller.signal })
                .then(result => ({ result }), error => ({ error })).finally(() => { ended = true; });
            const started = performance.now();
            let pid;
            while (!pid) {
                const workers = findWorkers(observer, binary);
                assert(workers.length <= 1, 'Ambiguous audio worker in private stage');
                [pid] = workers;
                if (!pid) {
                    assert(!ended && performance.now() - started < 30000, 'Missing audio worker');
                    await delay(20);
                }
            }
            audio = runOwned(audioImage, [ready, pid], {
                stdout: output, stderr: output + '.stderr', timeout: 65000, signal: controller.signal
            }).then(result => ({ result }), error => ({ error }));
            const {result, error} = await guest;
            if (error) throw error;
            writeJson(path.join(out, 'observer-process.json'), result);
            const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(result.exit === 0 && lines.includes('result=exited') && lines.includes('exit=0x00000000'), 'Guest/launcher failed');
            const deadline = new AbortController();
            let finished;
            try {
                finished = await Promise.race([audio, delay(5000, undefined, { signal: deadline.signal })]);
            } finally { deadline.abort(); }
            assert(finished, 'Audio observer did not finish within 5 s of guest exit');
            if (finished.error) throw finished.error;
            writeJson(path.join(out, 'audio-process.json'), finished.result);
            assert.equal(finished.result.exit, 0, 'Audio observer failed, see audio-process.json and audio-output.txt');
            assert.match(fs.readFileSync(output, 'utf8'), /result=PASS/);
            const bytes = fs.readFileSync(path.join(tests, item.file.replace(/\.[^.]+$/, '.BIN')));
            fs.writeFileSync(path.join(out, 'guest-report.bin'), bytes);
            writeJson(path.join(out, 'guest-report.json'), name === 'media' ? mediaResult(bytes) : dosResult(bytes));
        } finally {
            controller.abort();
            await Promise.all([audio, guest]);
        }
    }, { testFiles: [file], retireOwnedUsers: true });
    const witness = 'PASS ' + name + ' guest verdict and rendered tone sequence';
    fs.writeFileSync(path.join(out, 'result.txt'), witness + '\n');
    console.log(witness);
}

for (const [name, item] of selected) await observeAudio(name, item);
