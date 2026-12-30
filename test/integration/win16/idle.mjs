import { win16Image } from './images.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { runOwned } from '../../support/fixture-process.mjs';

const names = ['IDLPROBE', 'IDLPEER'];

function checkpoint(file, ticks, size, peer = false) {
    const bytes = fs.readFileSync(file);
    assert(bytes.length >= 3 * size && bytes.length % size === 0);
    if (size === 16) assert.equal(bytes.length, 48);
    const crossed = new Set();
    for (let at = 0; at < bytes.length; at += size) {
        assert.equal(bytes.toString('ascii', at, at + 4), 'IDL1');
        assert.equal(bytes.readUInt16LE(at + 4), at === 0 ? 0 : at + size === bytes.length ? 2 : 1);
        assert.equal(bytes.readUInt16LE(at + 6), 0);
        if (size === 22 && bytes.readUInt16LE(at + 16)) crossed.add(bytes.readUInt16LE(at + 18));
    }
    const row = bytes.subarray(-size);
    const task = row.readUInt16LE(14);
    assert(task && (peer ? row.readUInt16LE(8) === 0 : row.readUInt16LE(8) > 0));
    assert.equal(row.readUInt16LE(10), ticks);
    assert.equal(row.readUInt16LE(12), peer ? 2 : 1);
    return { task, crossed };
}

function events(file, start = 0) {
    const text = fs.readFileSync(file, 'latin1').slice(start);
    return [...text.matchAll(/^(\d+) TaskRetirement tid=\d+ task=([0-9a-f]{8}) stage=(idle-dispatch|complete) status=0\r?$/gim)]
        .map(m => ({ pid: +m[1], task: parseInt(m[2], 16), idle: m[3] === 'idle-dispatch', at: m.index }));
}

// Use the existing RUN16 ID and prove that the original Calculator worker
// delivered A's vector on B's task, then delivered it on A after B left.
export async function sharedIdle({cwd, bin, env, session}, foreground) {
    const start = performance.now();
    const dir = path.join(cwd, 'tests', 'shared');
    fs.mkdirSync(dir, {recursive: true});
    const file = name => path.join(dir, name);
    const trace = env.MVDM_WOW_WINDOW_TRACE_PATH;
    const offset = fs.statSync(trace, {throwIfNoEntry:false})?.size ?? 0;
    const abort = new AbortController();
    let peerRows, retired;
    const clients = [];
    function launch(name) {
        const client = { done: false };
        const exe = guestPayload(dir, win16Image(name + '-SHARED.EXE'), name + '.EXE');
        client.end = runOwned(path.join(bin, 'run16.exe'), ['--wait', exe], {
            cwd: dir, env, timeout: 30000, signal: abort.signal
        }).then(r => r.exit, e => e).finally(() => { client.done = true; });
        clients.push(client);
        return client;
    }
    try {
        const a = launch(names[0]);
        const deadline = performance.now() + 10000;
        while (!(fs.statSync(file('IDLPROBE.BIN'), {throwIfNoEntry:false})?.size >= 22)) {
            assert(!a.done && performance.now() < deadline, 'Missing live idle registrar');
            await delay(10);
        }
        assert.equal(await launch(names[1]).end, 0);
        assert(!a.done, 'Registrar exited before its peer');
        // Snapshot the retired peer before its 16-bit handle can be reused.
        peerRows = events(trace, offset).filter(r => r.pid === session.worker);
        // The next print task may reuse a handle after the registrar exits.
        await Promise.all([foreground(), a.end.then(code => {
            assert.equal(code, 0);
            retired = events(trace, offset);
        })]);
    } finally {
        abort.abort();
        await Promise.all(clients.map(c => c.end));
    }
    const a = checkpoint(file('IDLPROBE.BIN'), 16, 22);
    const b = checkpoint(file('IDLPEER.BIN'), 4, 22, true);
    assert(a.task !== b.task && a.crossed.has(b.task));
    const rows = retired.filter(r => r.pid === session.worker);
    for (const {task} of [a, b]) {
        const own = (task === b.task ? peerRows : rows).filter(r => r.task === task);
        assert(own.some(r => r.idle) && !own.at(-1).idle);
        assert.equal(own.filter(r => !r.idle).length, 1);
    }
    const gone = peerRows.find(r => r.task === b.task && !r.idle);
    assert(rows.some(r => r.task === a.task && r.idle && r.at > gone.at));
    console.log('shared idle worker', session.worker, 'ms', Math.round(performance.now() - start));
}

// A startup receipt is not worker exit. The native witness holds both
// process handles, checks each image and samples the trace at first exit.
export async function separateIdle(run, bin, host, trace) {
    const {file, log} = await run('separate', {}, host,
        [...names.map(name => win16Image(name + '.EXE')), trace, path.join(bin, 'ntvdm.exe')]);
    const tasks = names.map((name, i) => checkpoint(file(name + '.BIN'), i ? 12 : 2, 16).task);
    assert.match(log, /^PASS both startup-only launchers returned with workers alive\r?$/m);
    assert.match(log, /^first-exited peer-still-running\r?$/m);
    assert.match(log, /^result=0 exit0=0 exit1=0\r?$/m);
    const first = log.match(/^worker-exited pid=(\d+) exit=0 peer=(\d+) trace_bytes=(\d+)\r?$/m);
    assert(first && first[1] !== first[2]);
    const [exited, survivor, offset] = first.slice(1).map(Number);
    assert.equal(+log.match(/^worker-exited pid=(\d+) exit=0 final=1\r?$/m)?.[1], survivor);
    const rows = events(trace).filter(r => r.idle);
    const ids = [exited, survivor];
    assert.deepEqual(new Set(rows.map(r => r.pid)), new Set(ids));
    const observed = ids.map(pid => {
        assert.equal(log.match(new RegExp('^worker-observed pid=' + pid + ' created=', 'gm'))?.length, 1);
        const own = new Set(rows.filter(r => r.pid === pid).map(r => r.task));
        assert.equal(own.size, 1);
        return [...own][0];
    });
    // Different VMs may legally recycle the same 16-bit task handle.
    assert.deepEqual(observed.sort(), tasks.sort());
    assert(rows.some(r => r.pid === survivor && r.at >= offset));
    assert(!rows.some(r => r.pid === exited && r.at >= offset));
}
