import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { win16Image } from './images.mjs';
import { services } from './services.mjs';
import { verifyUserProfile } from '../observation/verify-wow32-client-view-gap.mjs';
import { repo } from '../../support/fixture-process.mjs';
import { packet, words, retirement, awaitRetirement, checkRetirement } from './receipts.mjs';

async function checkControl(report, trace) {
    // The shared WOW launcher can return before the last checkpoint is visible.
    const first = fs.readFileSync(report);
    const id = first.readUInt16LE(26);
    const records = await awaitRetirement(trace, id);
    const b = fs.readFileSync(report);
    assert.equal(b.length, 9 * 38, 'CTLPROBE last phase/error ' + words(b, b.length - 34, 2));
    const task = b.readUInt16LE(26);
    assert(task && task === id);
    for (let i = 0; i < 9; i++) {
        const offset = 38 * i;
        assert.equal(b.toString('ascii', offset, offset + 4), 'CTL1');
        const row = words(b, offset + 4, 17);
        assert.deepEqual(row.slice(0, 2), [i, 0]);
        assert.equal(row[11], task);
        if (i === 8) {
            assert.deepEqual(row.slice(2, 11), [14, 1, 1, 1, 1, 3, 1, 12, 2]);
            assert(row[12] && row[13] === row[12] && (row[14] & 3) === 3);
            assert.deepEqual(row.slice(15), [1, 2]);
        }
    }
    checkRetirement(records, task);
    return Number(records.match(retirement(task))[0].split(' ')[0]);
}

async function clipboard(run) {
    for (const format of [49153, 49154]) for (const ole of [false, true]) {
        const exe = win16Image('CLIPREJ-' + format + (ole ? '-ole' : '') + '.EXE');
        const { file } = await run('o' + format + +ole, { 'CLIPREJ1.EXE': exe }, 'CLIPREJ1.EXE');
        const values = words(packet(file('CLIPREJ1.BIN'), 'CRJ1', 18), 4, 7);
        assert.deepEqual(values.slice(1, 4), [ole ? 15 : 0, 1, 0]);
        assert(values.slice(4).every(Boolean));
    }
}

async function hooks(shell) {
    const caret = await shell('CARETPRB');
    const c = words(packet(caret('CARETPRB.BIN'), 'CAR1', 24), 4, 10);
    assert.deepEqual(c.slice(0, 8), [1, 1, 1, 1, 1, 1, 7, 9]);
    assert(c[8] && c[9]);
    for (const leave of [false, true]) {
        const file = await shell('CBTPROB', leave ? 'CBTPROB-stay' : 'CBTPROB');
        const b = packet(file('CBTPROB.BIN'), 'CBT1', 600);
        for (const [index, phase] of [0, 1, 2, 4].entries()) {
            const offset = index * 22;
            assert.equal(b.toString('ascii', offset, offset + 4), 'CBT1');
            assert.deepEqual(words(b, offset + 4, 2), [phase, 0]);
        }
        assert.deepEqual(words(b, 74, 7), [4, 4, 1, 1, 3, Number(!leave), Number(!leave)]);
    }
    const word = await shell('WORDPROB');
    const w = words(packet(word('WORDPROB.BIN'), 'WWP1', 22), 4, 9);
    assert.deepEqual(w.slice(0, 4), [0x5a39, 0, 0x5a39, 0x5a39]);
    assert(w[4] && w[5]);
    assert.deepEqual(w.slice(6), [2, 0x5a39, 0x6b4a]);
}

async function shellChild(shell) {
    const file = await shell('SHLPROBE', 'SHLPROBE', { 'SHLCHILD.EXE': win16Image('SHLCHILD.EXE') });
    const b = packet(file('SHLPROBE.BIN'), 'SHL1', 42);
    const parent = b.readUInt16LE(12);
    for (let i = 0; i < 3; i++) {
        const offset = i * 14;
        assert.equal(b.toString('ascii', offset, offset + 4), 'SHL1');
        const [phase, errors, success, failure, task] = words(b, offset + 4, 5);
        assert.deepEqual([phase, errors, task], [i, 0, parent]);
        if (i === 2) assert(success > 32 && failure <= 32);
    }
    const child = packet(file('SHLCHILD.BIN'), 'SHL1', 14);
    assert.equal(child.readUInt16LE(4), 3);
    const task = child.readUInt16LE(12);
    assert(parent && task && task !== parent);
}

async function keyboard(shell) {
    const keys = await shell('KEYPROBE');
    const k = packet(keys('KEYPROBE.BIN'), 'KBP1', 144);
    const result = words(k, 4, 12);
    const bytes = (offset, count) => Array.from(k.subarray(offset, offset + count));
    for (const o of [28, 36]) assert.deepEqual(bytes(o, 8), [65, 98, 57, 0, 165, 165, 165, 165]);
    for (const o of [44, 52]) assert.deepEqual(bytes(o, 8), [65, 0, 90, 57, 165, 165, 165, 165]);
    assert(bytes(60, 8).every(v => v === 165));
    assert(result[6] === 32 && result.slice(7, 10).every(Boolean) && result[11] === 1 && result[5] === result[8], 'KEYPROBE words ' + result);
    assert(result[10] >= 1 && result[10] <= 31 && k[68 + result[10]] === 0 && k[102] === 32);
    assert([100, 101, 106, 107].every(i => k[i] === 165));
    assert(words(k, 108, 5).every(v => v === 0));
    for (const o of [118, 122, 130, 134]) assert.deepEqual(bytes(o, 4), [0, 165, 165, 165]);
    assert([...bytes(126, 4), ...bytes(142, 2)].every(v => v === 165));
}

// The caret/OLE providers and the clock share one WOW worker.
export async function controls({run, bin}) {
    verifyUserProfile(repo, path.join(bin, 'USER.EXE'));
    const shell = async (name, source = name, peers = {}) => {
        const exe = name + '.EXE';
        const { file } = await run(source.slice(-8), { [exe]: win16Image(source + '.EXE'), ...peers }, exe);
        return file;
    };
    const embed = await shell('EMBTEST');
    const b = packet(embed('EMBTEST.BIN'), 'EMB1', 24);
    assert.equal(b.toString('ascii', 12, 16), 'EMB1');
    assert.deepEqual(words(b, 16, 2), [2, 0]);
    assert.equal(b.readUInt16LE(22), 6);
    const control = await run('CTLPROBE', { 'CTLPROBE.EXE': win16Image('CTLPROBE.EXE') }, 'CTLPROBE.EXE');
    const worker = await checkControl(control.file('CTLPROBE.BIN'), control.trace);
    for (const name of ['KERNTEST', 'PALTEST']) {
        const file = await shell(name);
        const b = packet(file(name + '.BIN'), name === 'KERNTEST' ? 'KRN1' : 'PAL1', 12);
        const [errors, count, requested, returned] = words(b, 4, 4);
        assert(!errors && count && requested === count + 3 && returned === count);
    }
    await clipboard(run);
    await services(run, bin);
    await hooks(shell);
    await shellChild(shell);
    await keyboard(shell);
    return worker;
}
