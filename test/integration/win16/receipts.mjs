import assert from 'node:assert/strict';
import fs from 'node:fs';
import { setTimeout as delay } from 'node:timers/promises';

export const text = file => fs.readFileSync(file, 'utf8');
export const words = (b, start, length) => Array.from({ length }, (_, i) => b.readUInt16LE(start + i * 2));

export function packet(file, sig, length) {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.length, length, file);
    assert.equal(bytes.toString('ascii', 0, 4), sig, file);
    return bytes;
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
