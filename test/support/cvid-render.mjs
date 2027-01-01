import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { cmake } from './cmake.mjs';

const root = fileURLToPath(new URL('../../', import.meta.url));

export function renderCvid(variant, out) {
    const result = spawnSync(cmake, ['-DINPUT=src/mvdm-templates/' + variant + '/cvidc',
        '-DOUTPUT=' + out, '-P', 'tools/mvdm-templates/render.cmake'],
        {cwd: root, windowsHide: true, maxBuffer: 32 * 1024 * 1024, encoding: 'utf8'});
    if (result.error) throw result.error;
    if (result.status !== 0) throw Error(result.stderr);
    return result.stderr;
}

// Both readers inspect the same rendered bytes. No output tree in L0.
let current;
export function renderedCvid(variant) {
    if (variant === 'new' && current) return current;
    const snapshot = new Map();
    const bytes = Buffer.from(renderCvid(variant, '-').replaceAll('\r\n', '\n'));
    for (let start = 0; start < bytes.length;) {
        const end = bytes.indexOf(10, start);
        const record = /^(\w+\.c) (\d+)$/.exec(bytes.toString('ascii', start, end));
        assert(record && !snapshot.has(record[1]), 'Invalid C-VID record');
        start = end + 1 + Number(record[2]);
        assert.equal(bytes[start], 10);
        snapshot.set(record[1], bytes.subarray(end + 1, start++));
    }
    if (variant === 'new') current = snapshot;
    return snapshot;
}
