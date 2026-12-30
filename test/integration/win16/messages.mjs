import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { win16Image } from './images.mjs';
import { guestMedia, testMedia } from '../../support/test-media.mjs';
import { assertWowReplyPayload } from '../../support/wow-reply-payload.mjs';
import { hashFile } from '../../support/fixture-process.mjs';
import { text, packet, words, checkRetirement } from './receipts.mjs';

function dwords(file, sig, count) {
    const b = packet(file, sig, 4 + count * 4);
    return Array.from({ length: count }, (_, i) => b.readUInt32LE(4 * i + 4));
}

const variants = {
    x86: [6, 'MSGHOST.DLL'], x64: [6, 'MSGHOST.DLL'],
    cross: [70, 'MSGHOSTCROSS.DLL'], pending: [134, 'MSGHOST_pending.DLL'],
    nonblock: [134, 'MSGHOST_nonblock.DLL'], lifetime: [31], create: [294],
    dde: [518], loss: [1542]
};

// Every guest writes a typed phase stream, including the client version
// actually seen by USER16 while its peer is alive in the same process.
function task(file, receiver, mask) {
    const signature = ({ 70: 'MSG7', 134: 'MSG8', 294: 'MSG9' })[mask] ?? 'MSG6';
    const count = 20 + (({ 70: 3, 134: 2, 294: 7, 518: 7, 1542: 10 })[mask] ?? 0);
    const phases = receiver ? [0, 5, 6] : mask === 1542 ? [0, 1, 2, 3] : [0, 1, 2, 3, 4, 6];
    const bytes = fs.readFileSync(file(receiver ? 'MSGRECV.BIN' : 'MSGSEND.BIN'));
    const stride = 4 + count * 2;
    if (bytes.length !== stride * phases.length) {
        const records = Array.from({length: Math.floor(bytes.length / stride)}, (_, i) =>
            words(bytes, i * stride + 4, 3).map(value => value.toString(16)).join('/'));
        assert.fail(`mask=${mask} receiver=${receiver} bytes=${bytes.length}/${stride * phases.length} role/phase/error=${records}`);
    }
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
        const version = receiver ? 0x300 : 0x30a;
        assert.deepEqual(row.slice(15, 17), [version, version]);
        return row;
    });
    const last = rows.at(-1);
    assert(last[3] && rows.every(row => row[3] === last[3]));
    assert(last[17] >= 12);
    assert.deepEqual(last.slice(18, 20), [4, mask === 31 && !receiver ? 3 : 1]);
    if (receiver) assert.deepEqual(last.slice(5, 9), [1, 1, 1, 1]);
    else {
        assert.deepEqual(last.slice(6, 13), [2, 1, 1, 2, 1, 1, 1]);
        assert.equal(last[14], Number(mask !== 1542));
        if (mask !== 1542) assert.equal(last[13], mask === 31 || mask === 518 ? 8 : 7);
    }
    return { id: last[3], peer: last[4], extra: last.slice(20) };
}

function workerPair(file, bin, sender, receiver, first, second, tx, rx) {
    assert(first && second && first !== second);
    const witness = text(file('MSGXHOST.TXT'));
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
    const [mask, provider] = variants[label];
    const files = {
        'MSGSEND.EXE': win16Image('MSGSEND-' + mask + '.EXE'),
        'MSGRECV.EXE': win16Image('MSGRECV-' + mask + '.EXE'),
        'MSGHOST.DLL': peer(provider ?? 'MSGHOST-' + mask + '.DLL')
    };
    const cross = label === 'cross', external = ['x86', 'x64'].includes(label);
    if (external) files['MSGPEER.EXE'] = peer(label, 'MSGPEER.EXE');
    const result = cross ? await run(label, files, peer('MSGXHOST.EXE'),
        ['@MSGSEND.EXE', '@MSGRECV.EXE', '@MSGXHOST.TXT', path.join(bin, 'ntvdm.exe'), '0'])
        : await run(label, files, 'MSGSEND.EXE');
    if (label === 'nonblock') return;
    const { file, trace } = result;
    const s = task(file, false, mask), r = task(file, true, mask);
    const tail = external ? 2 : ({ 70: 1, 294: 2, 518: 4, 1542: 5 })[mask] ?? 0;
    const [errors, pid, tx, rx, thread, ...effects] = dwords(file('MSGHOST.BIN'), 'NMSG', 12 + tail);
    assert(!errors && pid && tx && rx && thread && new Set([tx, rx, thread]).size === 3);
    assert.deepEqual(effects.slice(0, 7), [4, 1, 1, 1, 0, 0, 6]);
    const extra = effects.slice(7);
    if (cross) return workerPair(file, bin, s, r, pid, extra[0], tx, rx);
    assert(s.id !== r.id && s.peer === r.id);
    const records = trace();
    for (const client of [s, r]) checkRetirement(records, client.id, pid);
    if (external) assert(extra[0] && extra[0] !== pid && extra[1] === (label === 'x86' ? 32 : 64));
    if (label === 'create') {
        // This local pair checks both fresh and borrowed native procedures before construction.
        assert.deepEqual(extra, [1, 1]);
        assert.deepEqual(s.extra, [3, 3, 1, 1, 3, 1, 1]);
        assert.equal(r.extra[0], 0);
    }
    if (label === 'pending') {
        assert.deepEqual(s.extra, [1, 0]);
        assert.deepEqual(r.extra, [0, 1]);
        const wait = dwords(file('MSGWAIT.BIN'), 'WAIT', 14);
        assert.deepEqual(wait.slice(0, 6), [0, pid, tx, rx, thread, 0]);
        assert(wait[7] === 1 && wait[8]);
        assert.deepEqual(wait.slice(9), [0, 0, pid, 0x447a007e, 0x447a007c]);
    }
    if (label === 'lifetime') {
        assert.deepEqual(dwords(file('MSGEXT.BIN'), 'GEXT', 9), [0, pid, tx, r.id, 0x447a0079, 0x447a0079, 1, 1, 1]);
        for (const timeout of [false, true]) {
            const reply = assertWowReplyPayload(fs.readFileSync(file(timeout ? 'MSGTIME.BIN' : 'MSGREPLY.BIN')), { timeout });
            assert.equal(reply.senderThread, thread);
            assert.equal(reply.receiverThread, tx);
        }
    }
    if (label === 'dde' || label === 'loss') {
        assert.deepEqual(s.extra.slice(0, 3), [1, 1, 1]);
        assert.deepEqual(s.extra.slice(4, 7), [1, 3, 1]);
        assert.deepEqual([r.extra[0], r.extra[4], r.extra[5]], [0, 0, 0]);
        assert.deepEqual(extra.slice(0, 4), [1, 1, 1, 1]);
        if (label === 'loss') assert(s.extra[7] === 1 && r.extra[9] === 1 && extra[4] === 0);
    }
}

export async function messages({run, bin, retire, peer}) {
    for (const label of ['nonblock', 'cross', 'x86', 'x64', 'pending', 'lifetime', 'create'])
        await exchange(run, bin, label, peer);
    await exchange(run, bin, 'dde', peer);
    // Queued INITIATE can leave a WOW initiator keyed by a recycled HWND16.
    // Start the task-loss witness with an independent conversation table.
    await retire();
    await exchange(run, bin, 'loss', peer);
    const image = guestMedia.test_files.find(row => row.path === 'WIN31/SYSTEM/DDEML.DLL').sha256.toUpperCase();
    const ddeml = path.join(testMedia('WIN31'), 'SYSTEM/DDEML.DLL');
    assert.equal(hashFile(ddeml).toUpperCase(), image);
    const variants = ['DDINIT', 'DDWORD', 'DDWORD-self'];
    for (const [i, variant] of variants.entries()) {
        const register = i !== 0;
        const name = register ? 'DDREG.EXE' : 'DDINIT.EXE';
        const { file } = await run('dd' + i, { [name]: win16Image(variant + '.EXE'), 'DDEML.DLL': ddeml }, name);
        const offset = register ? 40 : 26;
        const bytes = packet(file(register ? 'DREG.BIN' : 'DINIT.BIN'), register ? 'DDR1' : 'DDI1', offset + 260);
        const end = bytes.indexOf(0, offset);
        assert(end >= offset);
        assert.equal(hashFile(bytes.toString('ascii', offset, end)).toUpperCase(), image);
        if (!register) {
            const instance = bytes.readUInt32LE(12);
            assert(instance && bytes.readUInt32LE(18) === instance);
            assert.deepEqual(words(bytes, 8, 2), [0x4006, 0]);
            assert(!bytes.readUInt16LE(16) && bytes.readUInt16LE(22) && !bytes.readUInt16LE(24));
            continue;
        }
        const self = Number(variant.endsWith('-self'));
        assert.deepEqual(words(bytes, 30, 5), [2 + self, 1 + self, 2 + self, 0x80a2, 0x80d2]);
        assert(!bytes.readUInt16LE(8) && [10, 14, 18, 22].every(o => bytes.readUInt32LE(o)));
        assert(words(bytes, 26, 2).every(Boolean));
        const pre = packet(file('DPRE.BIN'), 'DDR1', 300);
        assert(pre.readUInt16LE(32) && pre.readUInt16LE(34));
        assert.equal(pre.readUInt16LE(34), pre.readUInt16LE(10));
    }
}
