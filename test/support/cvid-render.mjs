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
    for (const line of renderCvid(variant, '-').trimEnd().split(/\r?\n/)) {
        const record = /^(\w+\.c) ([0-9a-f]+)$/.exec(line);
        assert(record && !(record[2].length % 2) && !snapshot.has(record[1]), 'Invalid C-VID record');
        snapshot.set(record[1], Buffer.from(record[2], 'hex'));
    }
    if (variant === 'new') current = snapshot;
    return snapshot;
}
