import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { win16Image } from './images.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { checkRetirement } from './receipts.mjs';
import { findWorkers } from '../observation/runtime-package.mjs';

const copy = (file, target) => fs.copyFileSync(file, target, fs.constants.COPYFILE_EXCL);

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

async function hear({bin, observer, out, application}, work) {
    const controller = new AbortController();
    const { signal } = controller;
    const guest = application(bin, work, guestPayload(work, win16Image('MEDPROBE.EXE')), 'playback', signal);
    const audio = (async () => {
        let workers;
        const end = performance.now() + 30000;
        while (!(workers = findWorkers(observer, bin)).length) {
            assert(performance.now() < end, 'No owned audio worker');
            await delay(20, undefined, { signal });
        }
        assert.equal(workers.length, 1, 'Ambiguous guest worker in private stage');
        const result = await runOwned(path.join(repo, 'assets/test/host/audio-output-observer.exe'),
            ['-', workers[0]], { signal, timeout: 65000 });
        assert.equal(result.exit, 0, 'Audio observer failed ' + result.stderr + result.stdout);
        assert.match(result.stdout, /result=PASS .*tones=2/);
    })();
    try {
        await Promise.all([audio, guest.then(async () => {
            await Promise.race([audio, delay(5000, null, { signal }).then(() => assert.fail('Audio capture outlived playback'))]);
        })]);
        const receipt = fs.readFileSync(path.join(work, 'MEDPROBE.BIN'));
        checkWave(receipt.subarray(0, 142));
        checkTimer(receipt.subarray(142), 'local', bin);
    } finally {
        controller.abort();
        await Promise.allSettled([guest, audio]);
    }
}

function checkTimer(result, mode, bin) {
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
    const original = ole ? path.join(path.dirname(bin), 'system/OLESVR.DLL') : path.join(bin, 'MCIOLE16.DLL');
    assert.equal(hashFile(result.toString('ascii', 16, end)), hashFile(original));
    assert(!bad && (ole ? settled === 0x1001 && stop === 18 : stop === 7 && !final));
}

export async function media(context) {
    const {stage, bin, run} = context;
    const work = path.join(stage, 'tests');
    fs.mkdirSync(work, { recursive: true });
    copy(path.join(path.dirname(bin), 'system/MMSYSTEM.DLL'), path.join(work, 'MMSYSTEM.DLL'));
    fs.writeFileSync(path.join(work, 'T478.WAV'), wave(), { flag: 'wx' });
    copy(win16Image('MMTPROBE.DLL'), path.join(work, 'MMTPROBE.DLL'));
    await hear(context, work);
    // Verify ordinary and modal USER timers after the audio capture closes.
    await context.application(bin, work, guestPayload(work, win16Image('TMRPROBE.EXE')), 'user');
    checkTimer(fs.readFileSync(path.join(work, 'TMRPROBE.BIN')), 'user', bin);
    // Exercise load-only drivers after playback and USER timers in the same media session.
    for (const mode of ['mciole', 'olesvr']) {
        const {file} = await run(mode, {
            'MMTPROB.EXE': win16Image('MMTPROB-' + mode + '.EXE'),
            'MMTPROBE.DLL': win16Image('MMTPROBE.DLL')
        }, 'MMTPROB.EXE');
        checkTimer(fs.readFileSync(file('MMTPROB.BIN')), mode, bin);
    }
}

// One cooperative WOW VM. The timer task pumps USER messages while the
// foreground applications exercise the same worker, one at a time.
export async function timedControls(context, controls) {
    const {stage, bin, run} = context;
    const work = path.join(stage, 'tests');
    const report = path.join(work, 'clock', 'MMTPROB.BIN');
    const timer = run('clock', {
        'MMTPROB.EXE': win16Image('MMTPROB-NO-TIMER.EXE'),
        'MMTPROBE.DLL': win16Image('MMTPROBE.DLL')
    }, 'MMTPROB.EXE').then(({trace}) => trace());
    let ended = false;
    timer.then(() => { ended = true; }, () => { ended = true; });
    try {
        while (!ended && !fs.existsSync(report)) await delay(10);
        if (ended) {
            await timer;
            assert.fail('Timer exited before control session');
        }
        const worker = await controls(context);
        // A later application may reuse a retired 16-bit task handle.
        const records = await timer;
        const receipt = fs.readFileSync(report);
        assert.equal(receipt.length, 290);
        checkTimer(receipt.subarray(0, 288), 'no-timer', bin);
        assert(worker);
        checkRetirement(records, receipt.readUInt16LE(288), worker);
    } finally {
        await Promise.allSettled([timer]);
    }
}
