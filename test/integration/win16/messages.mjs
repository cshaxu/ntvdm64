import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { win16Image } from './images.mjs';
import { guestMedia, testMedia } from '../../support/test-media.mjs';
import { assertWowReplyPayload } from '../../support/wow-reply-payload.mjs';
import { hashFile } from '../../support/fixture-process.mjs';
import { text, packet, words, awaitRetirement, checkRetirement } from './receipts.mjs';

function dwords(file, sig, count) {
    const b = packet(file, sig, 4 + count * 4);
    return Array.from({ length: count }, (_, i) => b.readUInt32LE(4 * i + 4));
}

const variants = {
    external: { mask: 'EXTERNAL', provider: 'MSGHOST.DLL', signature: 'MSG6', words: 20, tail: 2 },
    cross: { mask: 70, provider: 'MSGHOSTCROSS.DLL', signature: 'MSG7', words: 23, tail: 1 },
    nonblock: { mask: 134, provider: 'MSGHOST_nonblock.DLL' }, // observer failure only
    local: { mask: 'LOCAL', signature: 'MSGA', words: 37, tail: 6 },
    loss: { mask: 1542, signature: 'MSG6', words: 30, tail: 5 }
};

// Every guest writes a typed phase stream, including the client version
// actually seen by USER16 while its peer is alive in the same process.
function task(file, receiver, {mask, signature, words: count}) {
    const dual = mask === 'EXTERNAL';
    const phases = receiver ? [0, 5, 6] : dual ? [0, 1, 2, 7, 3, 4, 6] : mask === 1542 ? [0, 1, 2, 3] : [0, 1, 2, 3, 4, 6];
    const bytes = fs.readFileSync(file(receiver ? 'MSGRECV.BIN' : 'MSGSEND.BIN'));
    const stride = 4 + count * 2;
    if (bytes.length !== stride * phases.length) {
        const records = Array.from({length: Math.floor(bytes.length / stride)}, (_, i) =>
            words(bytes, i * stride + 4, 3).map(value => value.toString(16)).join('/'));
        const peer = file(receiver ? 'MSGSEND.BIN' : 'MSGRECV.BIN');
        const other = fs.existsSync(peer) ? fs.readFileSync(peer) : Buffer.alloc(0);
        const last = other.length >= stride ? words(other, other.length - stride + 4, count) : [];
        assert.fail(`mask=${mask} receiver=${receiver} bytes=${bytes.length}/${stride * phases.length} role/phase/error=${records} last=${bytes.subarray(-stride).toString("hex")} peer=${last}`);
    }
    const version = receiver ? 0x300 : 0x30a;
    const rows = phases.map((phase, i) => {
        const offset = stride * i;
        assert.equal(bytes.toString('ascii', offset, offset + 4), signature);
        const row = words(bytes, offset + 4, count);
        if (row[2]) {
            const peer = file('MSGPEER-FAIL.txt');
            const reason = fs.existsSync(peer) ? text(peer).trim().replace(/\s+/g, ' ').slice(0, 256) : '';
            assert.fail(`mask=${mask} role=${row[0]} phase=${row[1]} error=0x${row[2].toString(16)} extra=${row.slice(20)} ${reason}`);
        }
        assert.deepEqual(row.slice(0, 3), [Number(receiver), phase, 0]);
        assert.deepEqual(row.slice(15, 17), [version, version]);
        return row;
    });
    const last = rows.at(-1);
    if (mask === 'LOCAL') {
        const retired = last.at(-1);
        assert(retired, 'Missing DestroyWindow receipt');
        for (const row of rows) assert.equal(row.at(-1), row[1] === 6 || row[1] === 4 ? retired : 0);
    }
    assert(last[3] && rows.every(row => row[3] === last[3]));
    assert(last[17] >= 12);
    assert.deepEqual(last.slice(18, 20), dual ? (receiver ? [5, 1] : [7, 2]) : [4, mask === 'LOCAL' && !receiver ? 3 : 1]);
    if (receiver) assert.deepEqual(last.slice(5, 9), [1, 1, 1, 1]);
    else {
        const first = dual ? rows[3] : last;
        assert.deepEqual(first.slice(6, 13), [2, 1, 1, 2, 1, 1, 1]);
        if (dual) {
            assert.equal(first[13], 7);
            assert.deepEqual(first.slice(18, 20), [4, 1]);
            assert.deepEqual(last.slice(6, 13), [3, 2, 1, 3, 1, 1, 1]);
        }
        assert.equal(last[14], Number(mask !== 1542));
        if (mask !== 1542) assert.equal(last[13], dual ? 14 : mask === 'LOCAL' ? 9 : 7);
    }
    return { id: last[3], peer: last[4], extra: last.slice(20) };
}

function workerPair(witness, bin, sender, receiver, first, second, tx, rx) {
    assert(first && second && first !== second);
    assert.match(witness, /PASS cross-worker normal process retirement/);
    for (const [role, pid, tid, local, foreign, ready] of [
        ['sender', first, tx, sender, receiver, 1], ['receiver', second, rx, receiver, sender, 0]
    ]) {
        assert.equal(witness.match(new RegExp('^worker role=' + role + ' ', 'gm'))?.length, 1);
        assert(local.peer);
        assert.deepEqual(local.extra, [foreign.id, local.peer, ready]);
        const row = new RegExp('^worker role=' + role + ' pid=' + pid + ' tid=' + tid +
            ' hwnd=[0-9a-f]+ created=[0-9a-f]{16} image=(.+)$', 'gim');
        const hits = [...witness.matchAll(row)];
        assert.equal(hits.length, 1);
        assert.equal(hits[0][1].trim().toLowerCase(), path.join(bin, 'ntvdm.exe').toLowerCase());
        assert.equal(witness.match(new RegExp('^launch role=' + role + ' returned_pid=\\d+ flags=00000800$', 'gm'))?.length, 1);
        const exit = new RegExp('^worker-exited role=' + role + ' pid=' + pid + ' exit=0 windowAlive=0$', 'gm');
        assert.equal(witness.match(exit)?.length, 1);
    }
}

async function exchange(run, bin, label, peer) {
    const variant = variants[label];
    const {mask, provider, tail} = variant;
    const files = {
        'MSGSEND.EXE': win16Image('MSGSEND-' + mask + '.EXE'),
        'MSGRECV.EXE': win16Image('MSGRECV-' + mask + '.EXE'),
        'MSGHOST.DLL': peer(provider ?? 'MSGHOST-' + mask + '.DLL')
    };
    const cross = label === 'cross', external = label === 'external';
    if (external) {
        files['MSG32.EXE'] = peer('x86', 'MSGPEER.EXE');
        files['MSG64.EXE'] = peer('x64', 'MSGPEER.EXE');
    }
    const result = cross ? await run(label, files, peer('MSGXHOST.EXE'),
        ['@MSGSEND.EXE', '@MSGRECV.EXE', path.join(bin, 'ntvdm.exe'), '0'])
        : await run(label, files, 'MSGSEND.EXE');
    if (label === 'nonblock') return;
    const { file, trace } = result;
    const s = task(file, false, variant);
    // In loss the receiver can finish only after the sender goes away.
    const retired = label === 'loss' && await awaitRetirement(trace, s.peer, s.id);
    const r = task(file, true, variant);
    function report(width) {
        const [errors, pid, tx, rx, thread, ...effects] =
            dwords(file(width ? 'MSG' + width + '.BIN' : 'MSGHOST.BIN'), 'NMSG', 12 + tail);
        assert(!errors && pid && tx && rx && thread && new Set([tx, rx, thread]).size === 3);
        assert.deepEqual(effects.slice(0, 7), [4, 1, 1, 1, 0, 0, 6]);
        const extra = effects.slice(7);
        if (width) assert(extra[0] && extra[0] !== pid && extra[1] === width);
        return { pid, tx, rx, thread, extra };
    }
    const { pid, tx, rx, thread, extra } = report(external ? 32 : 0);
    if (cross) return workerPair(result.log, bin, s, r, pid, extra[0], tx, rx);
    assert(s.id !== r.id && s.peer === r.id);
    const records = retired || trace.read();
    for (const client of [s, r]) checkRetirement(records, client.id, pid);
    if (external) {
        const second = report(64);
        assert.deepEqual([second.pid, second.tx, second.rx], [pid, tx, rx]);
        return;
    }
    assert.deepEqual(s.extra.slice(0, 3), [1, 1, 1]);
    assert.deepEqual(s.extra.slice(4, 7), [1, 3, 1]);
    assert.deepEqual([r.extra[0], r.extra[4], r.extra[5]], [0, 0, 0]);
    assert.deepEqual(extra.slice(0, 4), [1, 1, 1, 1]);
    if (label === 'loss') {
        assert(s.extra[7] === 1 && r.extra[9] === 1 && extra[4] === 0);
        return;
    }
    assert.deepEqual(extra.slice(4), [1, 1]);
    assert.equal(s.extra.at(-1), r.extra.at(-1), 'Retired HWND mismatch');
    assert.deepEqual(s.extra.slice(7, -1), [1, 0, 3, 3, 1, 1, 3, 1, 1]);
    assert.deepEqual(r.extra.slice(7, 10), [0, 1, 0]);
    const wait = dwords(file('MSGWAIT.BIN'), 'WAIT', 14);
    assert.deepEqual(wait.slice(0, 6), [0, pid, tx, rx, thread, 0]);
    assert(wait[7] === 1 && wait[8]);
    assert.deepEqual(wait.slice(9), [0, 0, pid, 0x447a007e, 0x447a007c]);

    assert.deepEqual(dwords(file('MSGEXT.BIN'), 'GEXT', 9), [0, pid, tx, r.id, 0x447a0079, 0x447a0079, 1, 1, 1]);
    for (const timeout of [false, true]) {
        const reply = assertWowReplyPayload(fs.readFileSync(file(timeout ? 'MSGTIME.BIN' : 'MSGREPLY.BIN')), { timeout });
        assert.equal(reply.senderThread, thread);
        assert.equal(reply.receiverThread, tx);
    }
}

export async function messages({run, bin, retire, peer}) {
    for (const label of ['nonblock', 'cross', 'external', 'local'])
        await exchange(run, bin, label, peer);
    // Queued INITIATE can leave a WOW initiator keyed by a recycled HWND16.
    // Start the task-loss witness with an independent conversation table.
    await retire();
    await exchange(run, bin, 'loss', peer);
    await registration(run);
}

// The batch authenticates the source. Check what the guest actually loaded.
async function registration(run) {
    const image = guestMedia.test_files.find(row => row.path === 'WIN31/SYSTEM/DDEML.DLL').sha256.toUpperCase();
    const ddeml = path.join(testMedia('WIN31'), 'SYSTEM/DDEML.DLL');
    const { file } = await run('ddeml', { 'DDWORD.EXE': win16Image('DDWORD.EXE'), 'DDEML.DLL': ddeml }, 'DDWORD.EXE');
    const bytes = packet(file('DREG.BIN'), 'DDR2', 358);
    const end = bytes.indexOf(0, 26);
    assert(end >= 26 && end < 286);
    assert.equal(hashFile(bytes.toString('ascii', 26, end)).toUpperCase(), image);
    const instance = bytes.readUInt32LE(12);
    assert(instance && bytes.readUInt32LE(18) === instance);
    assert.deepEqual(words(bytes, 8, 2), [0x4006, 0]);
    assert(!bytes.readUInt16LE(16) && bytes.readUInt16LE(22) && !bytes.readUInt16LE(24));
    for (const self of [0, 1]) {
        const offset = 286 + self * 36;
        const row = words(bytes, offset, 18);
        assert(!row[0] && [2, 6, 10, 14].every(i => bytes.readUInt32LE(offset + i)));
        assert(row[9] && row[10]);
        assert.deepEqual(row.slice(11, 16), [2 + self, 1 + self, 2 + self, 0x80a2, 0x80d2]);
        assert(row[17] && row[16]);
        assert.equal(row[16], row[1]);
    }
}
