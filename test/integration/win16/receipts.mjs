import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';

export const text = file => fs.readFileSync(file, 'utf8');
export const words = (b, start, length) => Array.from({ length }, (_, i) => b.readUInt16LE(start + i * 2));

export function packet(file, sig, length) {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.length, length, file);
    assert.equal(bytes.toString('ascii', 0, 4), sig, file);
    return bytes;
}

// Watch before checking. Creation can precede the write and other files
// can change in the same directory. The caller checks the actual payload.
export async function awaitReceipt(file, size, timeout, exit) {
    const {promise, resolve, reject} = Promise.withResolvers();
    function inspect() {
        try {
            if (fs.statSync(file, {throwIfNoEntry:false})?.size >= size) resolve();
        } catch (error) { reject(error); }
    }
    const watch = fs.watch(path.dirname(file), inspect).on('error', reject);
    const timer = setTimeout(() => reject(Error('Missing receipt ' + file)), timeout);
    try {
        inspect();
        await Promise.race([promise, exit.then(() => assert.fail('Guest exited before ' + file))]);
    } finally {
        clearTimeout(timer);
        watch.close();
    }
}

function retirement(task, pid) {
    const id = task.toString(16).padStart(8, '0');
    return new RegExp('^' + (pid || '\\d+') + ' TaskRetirement .*task=' + id +
        ' stage=complete status=0\\r?$', 'gim');
}

// The launcher can return before the shared WOW worker finishes a peer.
export async function awaitRetirement(trace, task) {
    const until = performance.now() + 10000;
    const complete = retirement(task);
    let records;
    while (!(records = trace()).match(complete) && performance.now() < until)
        await delay(50);
    return records;
}

export function checkRetirement(trace, task, pid) {
    const rows = trace.match(retirement(task, pid));
    assert.equal(rows?.length, 1, 'Expected one retirement for ' + task);
    return Number.parseInt(rows[0], 10);
}
