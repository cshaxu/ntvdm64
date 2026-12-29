import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { findWorkers, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, OutputRoot, Case } = fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case']);
const observer = fs.realpathSync(Observer);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const evidence = name => path.join(root, name);
const probe = file => path.join(repo, 'build/.ninja/fixtures-x86/guest-probes', file);
const copy = (file, target) => fs.copyFileSync(file, target, fs.constants.COPYFILE_EXCL);

async function application(bin, work, name, report, signal) {
    const start = performance.now();
    const log = evidence(report + '.txt');
    const env = { ...process.env, ...privateDesktop, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') };
    if (report !== 'playback' && report !== 'lfn-COM') {
        const run = await runOwned(path.join(bin, 'run16.exe'), ['--wait', path.join(work, name)],
            {cwd: work, env, signal, timeout: 55000, stdout: log + '.out', stderr: log + '.err'});
        assert.equal(run.exit, 0, report);
        console.log(report, 'ms', Math.round(performance.now() - start));
        return;
    }
    const result = await runOwned(observer, [path.join(bin, 'run16.exe'), work, log, '--wait',
        path.join(work, name), '--observation-timeout-ms', '45000'], {
        cwd: work, env, signal, timeout: 55000, stdout: log + '.out', stderr: log + '.err'
    });
    assert.equal(result.exit, 0, report + ' observer failed');
    const text = fs.readFileSync(log, 'utf8');
    assert.match(text, /^result=exited\r?$/m);
    assert.match(text, /^exit=0x00000000\r?$/m);
    console.log(report, 'ms', Math.round(performance.now() - start));
}

// Keep both directories alive on the same broker until both independent
// workers have two open searches. Separate names avoid sharing the barrier.
async function filenames(stage, bin) {
    const pending = [], folders = [];
    let completed = false;
    const controller = new AbortController();
    try {
        for (const ext of ['COM', 'EXE']) {
            const work = path.join(stage, 'tests', 'LFN' + ext);
            fs.mkdirSync(work, { recursive: true });
            const name = 'LFNTEST.' + ext;
            copy(ext === 'COM' ? path.join(repo, 'assets/test', name) : probe('lfn/' + name), path.join(work, name));
            folders.push(work);
            const job = application(bin, work, name, 'lfn-' + ext, controller.signal);
            job.then(() => { completed = true; }, () => { completed = true; });
            pending.push(job);
            const ready = path.join(work, 'READY.BIN');
            const end = performance.now() + 20000;
            while (fs.statSync(ready, { throwIfNoEntry: false })?.size !== 4) {
                assert(performance.now() < end, 'LFN search was not opened by ' + name);
                if (completed) await Promise.race(pending);
                assert(!completed, 'LFN search ended before both clients were ready');
                await delay(25);
            }
            const handles = fs.readFileSync(ready);
            assert.notEqual(handles.readUInt16LE(0), handles.readUInt16LE(2));
        }
        assert(!completed, 'Concurrent search barrier lost a client');
        for (const work of folders) fs.writeFileSync(path.join(work, 'GO'), '', { flag: 'wx' });
        await Promise.all(pending);
        for (const dir of folders) {
            const result = fs.readFileSync(path.join(dir, 'RESULT.BIN'));
            assert.equal(result.length, 652);
            assert.equal(result.toString('ascii', 0, 4), 'LFN1');
            assert.equal(result.readUInt16LE(4), 7);
            assert([437, 850].includes(result.readUInt16LE(650)));
            const expected = 'Long file caf\x82 renamed by guest.txt\0';
            assert.equal(result.toString('latin1', 54, 54 + expected.length), expected);
            assert(!fs.existsSync(path.join(dir, 'Long directory created by guest')));
        }
    } finally {
        controller.abort();
        await Promise.allSettled(pending);
    }
}

function wave() {
    // A tenth of a second of silent mono PCM for MCI open and close.
    // MEDPROBE produces the two audible tones through waveOut separately.
    const pcm = Buffer.alloc(844, 128);
    pcm.write('RIFF', 0);
    pcm.writeUInt32LE(pcm.length - 8, 4);
    pcm.write('WAVEfmt ', 8);
    pcm.writeUInt32LE(16, 16);
    pcm.writeUInt16LE(1, 20);
    pcm.writeUInt16LE(1, 22);
    pcm.writeUInt32LE(8000, 24);
    pcm.writeUInt32LE(8000, 28);
    pcm.writeUInt16LE(1, 32);
    pcm.writeUInt16LE(8, 34);
    pcm.write('data', 36);
    pcm.writeUInt32LE(pcm.length - 44, 40);
    return pcm;
}

function checkWave(bytes) {
    assert.equal(bytes.length, 142);
    assert.equal(bytes.toString('ascii', 0, 4), 'MED1');
    const word = offset => bytes.readUInt16LE(offset);
    const done = offset => assert.equal(word(offset) & 19, 3, 'Expected a returned wave header');
    assert(word(4) && word(12) === 0 && word(20));
    assert.deepEqual([word(14), word(16), word(18)], [2, 2, 257]);
    assert(![0, 165].includes(bytes[26]) && word(90) === 0xa5a5);
    for (const offset of [22, 24, 92, 94, 96, 100, 102, 104, 124, 126, 134, 138, 140])
        assert.equal(word(offset), 0, 'Wave operation at byte ' + offset);
    done(98);
    assert.equal(word(128) & 19, 18);
    assert.deepEqual([word(130), word(132)], [33, 33]);
    done(136);
    if (word(8)) assert.equal(bytes.readUInt32LE(108), 0, 'MIDI open or close failed');
    assert(bytes.readUInt32LE(114) === 0 && bytes.readUInt32LE(118) === 0 && word(122));
}

async function hear(bin, work) {
    const controller = new AbortController();
    const { signal } = controller;
    const guest = application(bin, work, 'MEDPROBE.EXE', 'playback', signal);
    const audio = (async () => {
        let workers;
        const end = performance.now() + 30000;
        while (!(workers = findWorkers(observer, bin)).length) {
            assert(performance.now() < end, 'No owned audio worker');
            await delay(20, undefined, { signal });
        }
        assert.equal(workers.length, 1, 'Ambiguous guest worker in private stage');
        const log = evidence('tones.txt');
        const result = await runOwned(path.join(path.dirname(observer), 'audio-output-observer.exe'),
            [log + '.ready', workers[0]], { signal, stdout: log, stderr: log + '.err', timeout: 65000 });
        assert.equal(result.exit, 0, 'Audio observer failed');
        assert.match(fs.readFileSync(log, 'utf8'), /result=PASS .*tones=2/);
    })();
    try {
        await Promise.all([audio, guest.then(async () => {
            await Promise.race([audio, delay(5000, null, { signal }).then(() => assert.fail('Audio capture outlived playback'))]);
        })]);
        checkWave(fs.readFileSync(path.join(work, 'MEDPROBE.BIN')));
    } finally {
        controller.abort();
        await Promise.allSettled([guest, audio]);
    }
}

function checkTimer(result, mode, stage, bin) {
    if (mode === 'user') {
        assert.equal(result.length, 66);
        for (let i = 0; i < 3; ++i) {
            const at = 22 * i;
            assert.equal(result.toString('ascii', at, at + 4), 'TMR1');
            assert.equal(result.readUInt32LE(at + 4), i);
        }
        assert.equal(result.readUInt32LE(30), 1);
        assert.deepEqual(Array.from({ length: 7 }, (_, i) => result.readUInt16LE(52 + 2 * i)), [1, 1, 2, 1, 1, 2, 2]);
        return;
    }
    if (mode === 'no-timer') {
        assert.equal(result.length, 288);
        assert.deepEqual(result.subarray(276), Buffer.alloc(12), 'Callback before timer start');
        result = result.subarray(0, 276);
    }
    assert.equal(result.length, 276);
    assert.equal(result.toString('ascii', 0, 4), 'MMT1');
    const [timer, before, stop, settled, final, bad] = Array.from({ length: 6 }, (_, i) => result.readUInt16LE(4 + 2 * i));
    const end = result.indexOf(0, 16);
    assert(end >= 16);
    if (mode === 'local' || mode === 'no-timer') return assert(timer && before >= 17 && !stop && final === settled && !bad, [mode,timer,before,stop,settled,final,bad].join(' '));
    assert(timer >= 32 && before >= 32);
    const ole = mode === 'olesvr';
    const original = ole ? path.join(stage, 'system/OLESVR.DLL') : path.join(bin, 'MCIOLE16.DLL');
    assert.equal(hashFile(result.toString('ascii', 16, end)), hashFile(original));
    assert(!bad && (ole ? settled === 0x1001 && stop === 18 : stop === 7 && !final));
}

async function media(stage, bin, retire) {
    const original = path.join(stage, 'system/MMSYSTEM.DLL');
    const work = path.join(stage, 'tests');
    fs.mkdirSync(work, { recursive: true });
    if (Case === 'media') {
        copy(probe('shell/MEDPROBE.EXE'), path.join(work, 'MEDPROBE.EXE'));
        copy(original, path.join(work, 'MMSYSTEM.DLL'));
        fs.writeFileSync(path.join(work, 'T478.WAV'), wave(), { flag: 'wx' });
        await hear(bin, work);
    }
    const modes = Case === 'media' ? ['local', 'user', 'mciole', 'olesvr'] : ['no-timer'];
    for (const mode of modes) {
        const name = mode === 'user' ? 'TMRPROBE' : 'MMTPROB';
        const suffix = ['user', 'local'].includes(mode) ? '' : '-' + mode;
        const dir = path.join(work, mode === 'no-timer' ? 'idle' : mode);
        fs.mkdirSync(dir);
        copy(probe('win16/' + name + suffix + '.EXE'), path.join(dir, name + '.EXE'));
        if (mode !== 'user') copy(probe('win16/MMTPROBE.DLL'), path.join(dir, 'MMTPROBE.DLL'));
        if (mode === 'local') {
            await retire();
            copy(original, path.join(dir, 'MMSYSTEM.DLL'));
        }
        await application(bin, dir, name + '.EXE', mode);
        checkTimer(fs.readFileSync(path.join(dir, name + '.BIN')), mode, stage, bin);
    }
}

assert(['media', 'providers', 'lfn'].includes(Case));
await withPhysicalRuntimeStage(PackageRoot, observer, Case === 'lfn' ? filenames : media, { retireOwnedUsers: true, serialRetirement: true });
