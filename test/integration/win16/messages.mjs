import { services } from './services.mjs';
import { documents } from './documents.mjs';
import { separateIdle } from './idle.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { assertWowReplyPayload } from '../../support/wow-reply-payload.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { verifyUserProfile } from '../observation/verify-wow32-client-view-gap.mjs';

const { PackageRoot, Observer, OutputRoot, Case, DdemlImage, WindowsRoot } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case'], ['DdemlImage', 'WindowsRoot']);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const out = file => path.join(root, file);
const observer = fs.realpathSync(Observer);
const cache = path.join(repo, 'build/.ninja');
const guest = file => path.join(cache, 'fixtures-x86/guest-probes', file);
const peer = (file, arch = 'x86') => path.join(cache, 'fixtures-' + arch + '/message-probes', file);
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

// Reuse the suite desktop and service within a group. A second desktop
// isolates the classic DDE window classes and the two process controls.
function session(stage, bin) {
    const launcher = path.join(bin, 'run16.exe');
    return async (label, files, program, args = []) => {
        const work = path.join(stage, 'tests', label);
        fs.mkdirSync(work, { recursive: true });
        const file = name => path.join(work, name);
        for (const [name, src] of Object.entries(files)) copy(src, file(name));
        const report = out(label + '.txt');
        const isolated = ['cross', 'nonblock', 'dde', 'loss'].includes(label);
        const trace = out(isolated ? label + '.trace' : 'tasks.trace');
        const begin = fs.statSync(trace, {throwIfNoEntry: false})?.size ?? 0;
        const options = {
            cwd: work, timeout: 70000, stdout: report + '.out', stderr: report + '.err',
            env: { ...process.env, MVDM_WOW_WINDOW_TRACE_PATH: trace,
                PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') }
        };
        const started = performance.now();
        let result;
        const params = args.map(a => a.startsWith('@') ? file(a.slice(1)) : a);
        if (isolated) {
            Object.assign(options.env, privateDesktop);
            result = await runOwned(observer, [launcher, work, report, '--wait', file(program),
                ...params,
                '--observation-timeout-ms', '60000', '--observer-own-job'], options);
        } else {
            result = await runOwned(launcher, ['--wait', file(program), ...params], options);
        }
        console.log(label, 'ms', Math.round(performance.now() - started));
        const records = () => fs.existsSync(trace) ? fs.readFileSync(trace).subarray(begin).toString() : '';
        assert.equal(result.exit, 0, label + ' exit ' + result.exit);
        if (!isolated) return {file, trace: records};
        const observed = text(report);
        assert.match(observed, /^result=exited\r?$/m);
        if (label === 'nonblock') {
            assert.match(text(file('MSGPEER-FAIL.txt')), /FAIL reverse callback before blocked send returned/);
            return;
        }
        assert.match(observed, /^exit=0x00000000\r?$/mi);
        return { file, trace: records };
    };
}

function retirement(task, pid) {
    const id = task.toString(16).padStart(8, '0');
    return new RegExp('^' + (pid || '\\d+') + ' TaskRetirement .*task=' + id +
        ' stage=complete status=0\\r?$', 'gim');
}

function checkRetirement(trace, task, pid) {
    assert.equal(trace().match(retirement(task, pid))?.length, 1, 'Expected one retirement for ' + task);
}

const variants = {
    local: [6, 'MSGHOSTLOCAL.dll'], x86: [6, 'MSGHOST.dll'], x64: [6, 'MSGHOST.dll'],
    cross: [70, 'MSGHOSTCROSS.dll'], pending: [134, 'MSGHOST_pending.dll'],
    nonblock: [134, 'MSGHOST_nonblock.dll'], lifetime: [31], proc32: [38], create: [262],
    dde: [518], loss: [1542]
};

// Every guest writes a typed phase stream, including the client version
// actually seen by USER16 while its peer is alive in the same process.
function task(file, receiver, mask) {
    const signature = ({ 70: 'MSG7', 134: 'MSG8', 262: 'MSG9' })[mask] ?? 'MSG6';
    const count = 20 + (({ 70: 3, 134: 2, 262: 7, 518: 7, 1542: 10 })[mask] ?? 0);
    const phases = receiver ? [0, 5, 6] : mask === 1542 ? [0, 1, 2, 3] : [0, 1, 2, 3, 4, 6];
    const bytes = fs.readFileSync(file(receiver ? 'MSGRECV.BIN' : 'MSGSEND.BIN'));
    const stride = 4 + count * 2;
    assert.equal(bytes.length, stride * phases.length);
    const rows = phases.map((phase, i) => {
        const offset = stride * i;
        assert.equal(bytes.toString('ascii', offset, offset + 4), signature);
        const row = words(bytes, offset + 4, count);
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
    const source = name => guest('message/' + mask + '/' + name);
    const files = { 'MSGSEND.EXE': source('MSGSEND.EXE'), 'MSGRECV.EXE': source('MSGRECV.EXE'),
        'MSGHOST.DLL': provider ? peer(provider) : source('MSGHOST.DLL') };
    const cross = label === 'cross', external = ['x86', 'x64'].includes(label);
    if (external) files['MSGPEER.EXE'] = peer('MSGPEER.exe', label);
    if (cross) files['MSGXHOST.EXE'] = peer('MSGXHOST.exe', 'x64');
    const result = cross ? await run(label, files, 'MSGXHOST.EXE',
        ['@MSGSEND.EXE', '@MSGRECV.EXE', '@MSGXHOST.TXT', path.join(bin, 'ntvdm.exe'), '0'])
        : await run(label, files, 'MSGSEND.EXE');
    if (label === 'nonblock') return;
    const { file, trace } = result;
    const s = task(file, false, mask), r = task(file, true, mask);
    const tail = external ? 2 : ({ 70: 1, 38: 2, 518: 4, 1542: 5 })[mask] ?? 0;
    const [errors, pid, tx, rx, thread, ...effects] = dwords(file('MSGHOST.BIN'), 'NMSG', 12 + tail);
    assert(!errors && pid && tx && rx && thread && new Set([tx, rx, thread]).size === 3);
    assert.deepEqual(effects.slice(0, 7), [4, 1, 1, 1, 0, 0, 6]);
    const extra = effects.slice(7);
    if (cross) return workerPair(file, bin, s, r, pid, extra[0], tx, rx);
    assert(s.id !== r.id && s.peer === r.id);
    for (const client of [s, r]) checkRetirement(trace, client.id, pid);
    if (external) assert(extra[0] && extra[0] !== pid && extra[1] === (label === 'x86' ? 32 : 64));
    if (label === 'proc32') assert.deepEqual(extra, [1, 1]);
    if (label === 'create') {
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

async function messages(run, bin) {
    for (const arch of ['x86', 'x64']) {
        const capture = {};
        const result = await runOwned(peer('MSGDEATH.exe', arch), [], { cwd: root, capture, timeout: 30000 });
        assert.equal(result.exit, 0);
        for (const locality of ['same', 'cross']) {
            assert.match(capture.stdout, new RegExp('^case=' + locality + ' bits=' + (arch === 'x86' ? 32 : 64) +
                ' status=1 error=0 result=447A007C destroyed=1\\r?$', 'm'));
        }
    }
    for (const flag of ['', '--timeout', '--bad-reply']) {
        const report = out('payload' + flag + '.bin');
        const native = path.join(cache, 'fixtures-x86/wow-reply-payload.exe');
        const result = await runOwned(native, flag ? [report, flag] : [report],
            { cwd: root, timeout: 30000, stdout: report + '.log' });
        if (flag === '--bad-reply') {
            assert.equal(result.exit, 1);
            const bytes = packet(report, 'RPLY', 84);
            assert(bytes.readUInt32LE(4));
            assert.deepEqual([28, 32, 40].map(o => bytes.readUInt32LE(o)), [0x447a0052, 0, 1]);
            assert.throws(() => assertWowReplyPayload(bytes, { native: true }));
        } else {
            assert.equal(result.exit, 0);
            assertWowReplyPayload(fs.readFileSync(report), { native: true, timeout: flag === '--timeout' });
        }
    }
    for (const label of ['cross', 'nonblock', 'local', 'x86', 'x64', 'pending', 'lifetime', 'proc32', 'create'])
        await exchange(run, bin, label);
}

async function dde(run, bin) {
    for (const label of ['dde', 'loss']) await exchange(run, bin, label);
    const image = '6D86DE3A979AB3F4EEAC37EBFD8F43B33F7DC80E50EDE7112903E41DA77FC95B';
    assert.equal(hashFile(DdemlImage).toUpperCase(), image);
    const variants = ['DDINIT', 'DDREG', 'DDREG-self', 'DDWORD', 'DDWORD-self'];
    for (const [i, variant] of variants.entries()) {
        const register = i !== 0;
        const name = register ? 'DDREG.EXE' : 'DDINIT.EXE';
        const { file } = await run('dd' + i, { [name]: guest('win16/' + variant + '.EXE'), 'DDEML.DLL': DdemlImage }, name);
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
        if (variant.startsWith('DDWORD')) {
            const pre = packet(file('DPRE.BIN'), 'DDR1', 300);
            assert(pre.readUInt16LE(32) && pre.readUInt16LE(34));
            assert.equal(pre.readUInt16LE(34), pre.readUInt16LE(10));
        }
    }
}

async function controls(run, bin) {
    verifyUserProfile(repo, path.join(bin, 'USER.EXE'));
    assert(!fs.existsSync(path.join(bin, 'NTVDM.REG')));
    for (const name of ['EMBTEST', 'CTLPROBE', 'KERNTEST', 'PALTEST']) {
        const exe = name + '.EXE';
        const { file, trace } = await run(name, { [exe]: guest('api/' + exe) }, exe);
        const report = file(name + '.BIN');
        if (name === 'CTLPROBE') {
            const b = packet(report, 'CTL1', 9 * 38);
            const task = b.readUInt16LE(26);
            assert(task);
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
            const until = performance.now() + 10000;
            while (performance.now() < until && (!trace().match(retirement(task))))
                await delay(50);
            checkRetirement(trace, task);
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
        const exe = guest('shell/CLIPREJ-' + format + (ole ? '-ole' : '') + '.EXE');
        const { file } = await run('o' + format + +ole, { 'CLIPREJ1.EXE': exe }, 'CLIPREJ1.EXE');
        const values = words(packet(file('CLIPREJ1.BIN'), 'CRJ1', 18), 4, 7);
        assert.deepEqual(values.slice(1, 4), [ole ? 15 : 0, 1, 0]);
        assert(values.slice(4).every(Boolean));
    }
}

async function callbacks(run, bin) {
    await services(run, bin, guest);
    const shell = async (name, source = name, peers = {}) => {
        const exe = name + '.EXE';
        const { file } = await run(source.slice(-8), { [exe]: guest('shell/' + source + '.EXE'), ...peers }, exe);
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
    const file = await shell('SHLPROBE', 'SHLPROBE', { 'SHLCHILD.EXE': guest('shell/SHLCHILD.EXE') });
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

const tool = name => path.join(cache, 'fixtures-x86', name);
const cases = { messages, dde, controls, callbacks,
    documents: (_, bin, stage) => documents({stage, bin, observer, out, tool, windows: WindowsRoot}),
    idle: (run, bin) => separateIdle(run, bin, guest, tool('wow-idle-workers.exe'), out('tasks.trace'))
};
assert(Object.hasOwn(cases, Case));
const provider = path.join(cache, 'msvc-x86-release/wow32');
const nativePeers = [];
if (Case === 'controls') {
    nativePeers.push(path.join(cache, 'fixtures-x86-ole/guest-probes/shell/OLEHOST.DLL'));
}
if (Case === 'callbacks') nativePeers.push(guest('shell/CARHOST.DLL'));
await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, bin) => {
    if (Case === 'controls') assert.equal(hashFile(path.join(bin, 'WOW32.DLL')), hashFile(path.join(provider, 'wow32.dll')));
    await cases[Case](session(stage, bin), bin, stage);
}, { retireOwnedUsers: true, nativePeers });
