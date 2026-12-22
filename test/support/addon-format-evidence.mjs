import { checkedPath } from './output-path.mjs';
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

export function shellLinkPrefix(bytes) {
    const flags = bytes.readUInt32LE(20);
    let offset = 76;
    if (flags & 1) offset += 2 + bytes.readUInt16LE(offset);
    if (flags & 2) offset += bytes.readUInt32LE(offset);
    return bytes.subarray(76, offset);
}

export function withSparseExtension(file, prefix, test, { tail, disposable = false } = {}) {
    checkedPath(file);
    const size = 2 ** 32 + prefix.length;
    function check() {
        assert.equal(fs.statSync(file).size, size);
        const handle = fs.openSync(file, 'r');
        try {
            const actual = Buffer.alloc(prefix.length);
            assert.equal(fs.readSync(handle, actual, 0, actual.length, 0), actual.length);
            assert.deepEqual(actual, prefix);
            if (tail !== undefined) {
                const last = Buffer.alloc(1);
                assert.equal(fs.readSync(handle, last, 0, 1, size - 1), 1);
                assert.equal(last[0], tail);
            }
        } finally { fs.closeSync(handle); }
    }
    try {
        execFileSync(path.join(process.env.SystemRoot, 'System32/fsutil.exe'), ['sparse', 'setflag', file],
            { windowsHide: true, timeout: 15000 });
        fs.truncateSync(file, size);
        if (tail !== undefined) {
            const handle = fs.openSync(file, 'r+');
            try { assert.equal(fs.writeSync(handle, Buffer.from([tail]), 0, 1, size - 1), 1); }
            finally { fs.closeSync(handle); }
        }
        check();
        test(check);
        check();
    } finally { if (!disposable) fs.writeFileSync(file, prefix); }
}
