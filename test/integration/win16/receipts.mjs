import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

export const text = file => fs.readFileSync(file, 'utf8');
export const words = (b, start, length) => Array.from({ length }, (_, i) => b.readUInt16LE(start + i * 2));

// Snapshot only this task's append-only trace range. Latin-1 keeps offsets in bytes.
export function traceSince(file, start, encoding = 'utf8') {
    if (!start) return fs.readFileSync(file, encoding);
    const fd = fs.openSync(file, 'r');
    try {
        const bytes = Buffer.allocUnsafe(fs.fstatSync(fd).size - start);
        for (let at = 0; at < bytes.length;) {
            const n = fs.readSync(fd, bytes, at, bytes.length - at, start + at);
            assert(n, 'Trace truncated during read: ' + file);
            at += n;
        }
        return bytes.toString(encoding);
    } finally { fs.closeSync(fd); }
}

export function packet(file, sig, stride, count = 1) {
    const bytes = fs.readFileSync(file);
    assert.equal(bytes.length, stride * count, file);
    for (let pos = 0; pos < bytes.length; pos += stride)
        assert.equal(bytes.toString('ascii', pos, pos + 4), sig, file);
    return bytes;
}

// Watch before checking. Creation can precede the write and other files
// can change in the same directory. The caller checks the actual payload.
async function changed(file, read, timeout, exit) {
    const {promise, resolve, reject} = Promise.withResolvers();
    function inspect() {
        try {
            const value = read();
            if (value) resolve(value);
        } catch (error) { reject(error); }
    }
    const watch = fs.watch(path.dirname(file), inspect).on('error', reject);
    const timer = setTimeout(() => reject(Error('Missing receipt ' + file)), timeout);
    try {
        inspect();
        return await (exit ? Promise.race([promise, exit.then(() => assert.fail('Guest exited before ' + file))]) : promise);
    } finally {
        clearTimeout(timer);
        watch.close();
    }
}

export function awaitReceipt(file, size, timeout, exit) {
    return changed(file, () => fs.statSync(file, {throwIfNoEntry:false})?.size >= size, timeout, exit);
}

function retirement(task, pid) {
    const id = task.toString(16).padStart(8, '0');
    return new RegExp('^' + (pid || '\\d+') + ' TaskRetirement .*task=' + id +
        ' stage=complete status=0\\r?$', 'gim');
}

// The launcher can return before the shared WOW worker finishes a peer.
export function awaitRetirement(trace, ...tasks) {
    const complete = tasks.map(task => retirement(task));
    const read = () => {
        const records = trace.read();
        return complete.every(pattern => records.match(pattern)) && records;
    };
    return read() || changed(trace.file, read, 10000);
}

export function checkRetirement(trace, task, pid) {
    const rows = trace.match(retirement(task, pid));
    assert.equal(rows?.length, 1, 'Expected one retirement for ' + task);
    return Number.parseInt(rows[0], 10);
}
