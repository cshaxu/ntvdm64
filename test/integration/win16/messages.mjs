import { win16Image } from './images.mjs';
import { services } from './services.mjs';
import { documents } from './documents.mjs';
import { separateIdle } from './idle.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { guestMedia, testMedia } from '../../support/test-media.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { checkedPath } from '../../support/output-path.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import { assertWowReplyPayload } from '../../support/wow-reply-payload.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { verifyUserProfile } from '../observation/verify-wow32-client-view-gap.mjs';

const { PackageRoot, Observer, OutputRoot, Case } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case']);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const out = file => path.join(root, file);
const observer = fs.realpathSync(Observer);
const cache = path.join(repo, 'build/.ninja');
const peer = (...parts) => path.join(repo, 'assets/test/host', ...parts);
const copy = (src, dst) => fs.copyFileSync(src, dst, fs.constants.COPYFILE_EXCL);
const text = file => fs.readFileSync(file, 'utf8');
const words = (b, start, length) => Array.from({ length }, (_, i) => b.readUInt16LE(start + i * 2));

function packet(file, sig, length) {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.length, length, file);
    assert.equal(bytes.toString('ascii', 0, 4), sig, file);
    return bytes;
}

function dwords(file, sig, count) {
    const b = packet(file, sig, 4 + count * 4);
    return Array.from({ length: count }, (_, i) => b.readUInt32LE(4 * i + 4));
}

// Only the expected reverse-callback failure needs a disposable job.
// Run it before opening the shared service on the suite desktop.
function session(stage, bin) {
    const launcher = path.join(bin, 'run16.exe');
    return async (label, files, program, args = []) => {
        const work = path.join(stage, 'tests', label);
        fs.mkdirSync(work, { recursive: true });
        const file = name => path.join(work, name);
        // Only peers that the guest opens by fixed name belong in the
        // working directory. Launch the selected image from its input.
        const image = files[program] ? guestPayload(work, files[program], program) : program;
        for (const [name, src] of Object.entries(files)) if (name !== program) copy(src, file(name));
        const report = out(label + '.txt');
        const isolated = label === 'nonblock';
        const trace = isolated ? undefined : out('tasks.trace');
        const begin = trace ? fs.statSync(trace, {throwIfNoEntry: false})?.size ?? 0 : 0;
        const options = {
            cwd: work, timeout: 70000,
            env: { ...process.env, MVDM_WOW_WINDOW_TRACE_PATH: trace,
                PATH: [bin, stage, path.join(process.env.SystemRoot, 'System32')].join(';') }
        };
        if (label === 'separate') options.onOutput = chunk => process.stdout.write(chunk);
        const started = performance.now();
        let result;
        const params = args.map(a => a.startsWith('@') ? file(a.slice(1)) :
            a.startsWith(win16Image('') + path.sep) ? guestPayload(work, a) : a);
        if (isolated) {
            Object.assign(options.env, privateDesktop);
            result = await runOwned(observer, [launcher, work, report, '--wait', image,
                ...params,
                '--observation-timeout-ms', '60000', '--observer-own-job'], options);
        } else {
            result = await runOwned(launcher, ['--wait', image, ...params], options);
        }
        console.log(label, 'ms', Math.round(performance.now() - started));
        const records = () => fs.existsSync(trace) ? fs.readFileSync(trace).subarray(begin).toString() : '';
        if (result.exit && label === 'separate' && fs.existsSync(file('native.txt')))
            throw Error(result.stderr + text(file('native.txt')));
        assert.equal(result.exit, 0, label + ' exit ' + result.exit + ' ' + result.stderr);
        if (!isolated) return {file, trace: records};
        const observed = text(report);
        assert.match(observed, /^result=exited\r?$/m);
        assert.match(text(file('MSGPEER-FAIL.txt')), /FAIL reverse callback before blocked send returned/);
    };
}

function retirement(task, pid) {
    const id = task.toString(16).padStart(8, '0');
    return new RegExp('^' + (pid || '\\d+') + ' TaskRetirement .*task=' + id +
        ' stage=complete status=0\\r?$', 'gim');
}

function checkRetirement(trace, task, pid) {
    assert.equal(trace.match(retirement(task, pid))?.length, 1, 'Expected one retirement for ' + task);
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

async function exchange(run, bin, label) {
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

async function messages(run, bin, stage, retire) {
    for (const label of ['nonblock', 'cross', 'x86', 'x64', 'pending', 'lifetime', 'create'])
        await exchange(run, bin, label);
    await exchange(run, bin, 'dde');
    // Queued INITIATE can leave a WOW initiator keyed by a recycled HWND16.
    // Start the task-loss witness with an independent conversation table.
    await retire();
    await exchange(run, bin, 'loss');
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

async function controls(run, bin) {
    verifyUserProfile(repo, path.join(bin, 'USER.EXE'));
    for (const name of ['EMBTEST', 'CTLPROBE', 'KERNTEST', 'PALTEST']) {
        const exe = name + '.EXE';
        const { file, trace } = await run(name, { [exe]: win16Image(exe) }, exe);
        const report = file(name + '.BIN');
        if (name === 'CTLPROBE') {
            // The shared WOW launcher can return before the last checkpoint is visible.
            const first = fs.readFileSync(report);
            const id = first.readUInt16LE(26);
            const until = performance.now() + 10000;
            let records;
            while (!(records = trace()).match(retirement(id)) && performance.now() < until)
                await delay(50);
            const b = packet(report, 'CTL1', 9 * 38);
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
        } else if (name === 'EMBTEST') {
            const b = packet(report, 'EMB1', 24);
            assert.equal(b.toString('ascii', 12, 16), 'EMB1');
            assert.deepEqual(words(b, 16, 2), [2, 0]);
            assert.equal(b.readUInt16LE(22), 6);
        } else {
            const b = packet(report, name === 'KERNTEST' ? 'KRN1' : 'PAL1', 12);
            const [errors, count, requested, returned] = words(b, 4, 4);
            assert(!errors && count && requested === count + 3 && returned === count);
        }
    }
    for (const format of [49153, 49154]) for (const ole of [false, true]) {
        const exe = win16Image('CLIPREJ-' + format + (ole ? '-ole' : '') + '.EXE');
        const { file } = await run('o' + format + +ole, { 'CLIPREJ1.EXE': exe }, 'CLIPREJ1.EXE');
        const values = words(packet(file('CLIPREJ1.BIN'), 'CRJ1', 18), 4, 7);
        assert.deepEqual(values.slice(1, 4), [ole ? 15 : 0, 1, 0]);
        assert(values.slice(4).every(Boolean));
    }
    await services(run, bin);
    const shell = async (name, source = name, peers = {}) => {
        const exe = name + '.EXE';
        const { file } = await run(source.slice(-8), { [exe]: win16Image(source + '.EXE'), ...peers }, exe);
        return file;
    };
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
    const caret = await shell('CARETPRB');
    const c = words(packet(caret('CARETPRB.BIN'), 'CAR1', 24), 4, 10);
    assert.deepEqual(c.slice(0, 8), [1, 1, 1, 1, 1, 1, 7, 9]);
    assert(c[8] && c[9]);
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

    const keys = await shell('KEYPROBE');
    const k = packet(keys('KEYPROBE.BIN'), 'KBP1', 144);
    const result = words(k, 4, 12);
    const bytes = (offset, count) => Array.from(k.subarray(offset, offset + count));
    for (const o of [28, 36]) assert.deepEqual(bytes(o, 8), [65, 98, 57, 0, 165, 165, 165, 165]);
    for (const o of [44, 52]) assert.deepEqual(bytes(o, 8), [65, 0, 90, 57, 165, 165, 165, 165]);
    assert(bytes(60, 8).every(v => v === 165));
    assert(result[6] === 32 && result.slice(7, 10).every(Boolean) && result[11] === 1 && result[5] === result[8]);
    assert(result[10] >= 1 && result[10] <= 31 && k[68 + result[10]] === 0 && k[102] === 32);
    assert([100, 101, 106, 107].every(i => k[i] === 165));
    assert(words(k, 108, 5).every(v => v === 0));
    for (const o of [118, 122, 130, 134]) assert.deepEqual(bytes(o, 4), [0, 165, 165, 165]);
    assert([...bytes(126, 4), ...bytes(142, 2)].every(v => v === 165));
}

const cases = { messages, controls,
    documents: (_, bin, stage) => documents({stage, bin, observer, out, tool: peer, profile}),
    idle: (run, bin) => separateIdle(run, bin, peer('wow-idle-workers.exe'), out('tasks.trace'))
};
assert(Object.hasOwn(cases, Case));
const provider = path.join(cache, 'msvc-x86-release/wow32');
const nativePeers = [];
if (Case === 'controls') {
    nativePeers.push(path.join(cache, 'fixtures-x86-ole/guest-probes/shell/OLEHOST.DLL'));
    nativePeers.push(peer('CARHOST.DLL'));
}
// The XP registry and profile APIs each resolve one file relative to the
// installation. A single case owns each new file until its workers retire.
let profile;
await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, bin, retire) => {
    if (Case === 'controls') profile = checkedPath(path.join(bin, 'NTVDM.REG'));
    if (Case === 'documents') profile = checkedPath(path.join(path.dirname(bin), 'PROGMAN.INI'));
    if (profile) assert(!fs.existsSync(profile), 'Occupied WOW profile ' + profile);
    if (Case === 'controls') assert.equal(hashFile(path.join(bin, 'WOW32.DLL')), hashFile(path.join(provider, 'wow32.dll')));
    try { await cases[Case](session(stage, bin), bin, stage, retire); }
    catch (error) {
        console.error('FAIL', Case, error.stack.replace(/\r?\n/g, ' ').slice(0,480));
        throw error;
    }
}, { retireOwnedUsers: true, serialRetirement: Case === 'messages', nativePeers });
if (profile) fs.unlinkSync(profile);
