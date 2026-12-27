import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { runOwned, writeJson } from '../../support/fixture-process.mjs';
import { runtimeWorkerPid } from '../observation/runtime-package.mjs';

export async function observeEndpoint(observer, timeout, stage, endpoint, { marker, ready, mci, evidence }, signal) {
    const deadline = Date.now() + timeout + 30000;
    while (!fs.existsSync(marker)) {
        assert(Date.now() < deadline, 'Guest MCI start marker timed out');
        await delay(50, undefined, { signal });
    }
    const start = performance.now();
    const timing = [];
    let finished = false, seen = 0;
    const controller = new AbortController();
    const pid = runtimeWorkerPid(observer, stage);
    assert(pid, 'No guest worker at MCI start');
    const audio = runOwned(endpoint, [ready, pid], {
        signal: AbortSignal.any([signal, controller.signal]), stdout: path.join(evidence, 'audio-output.txt'), stderr: path.join(evidence, 'audio-output.err'), timeout: 70000,
        onSpawn: pid => writeJson(path.join(evidence, 'audio-process.json'), { pid, path: endpoint, ready, start: new Date().toISOString() })
    }).then(result => ({ result }), error => ({ error })).finally(() => { finished = true; });
    try {
        while (!finished) {
            const records = Math.floor((fs.statSync(mci, { throwIfNoEntry: false })?.size ?? 0) / 20);
            if (records > seen) {
                timing.push({ records, hostElapsedMs: Math.round(performance.now() - start) });
                seen = records;
            }
            await delay(20, undefined, { signal });
        }
    } finally {
        controller.abort();
        await audio;
        writeJson(path.join(evidence, 'host-mci-timing.json'), timing);
    }
    const { result, error } = await audio;
    if (error) throw error;
    assert.equal(result.exit, 0, 'Expected rendered 500Hz/1000Hz sequence was not observed');
}

export function readOperations({ mci, port }) {
    const bytes = fs.readFileSync(mci);
    const phases = port >= 0 ? [1, 6, 2, 3, 4] : [1, 2, 3, 4];
    assert.equal(bytes.length, 40 * phases.length, 'Expected two complete rounds of MCI records');
    const operations = [];
    for (let index = 0; index < 2 * phases.length; index++) {
        const at = index * 20;
        const round = 1 + Math.floor(index / phases.length);
        const phase = phases[index % phases.length];
        assert(bytes.toString('ascii', at, at + 4) === 'MCI2' && bytes.readUInt16LE(at + 4) === round &&
            bytes.readUInt16LE(at + 6) === phase && bytes.readUInt32LE(at + 8) === 0,
            'MCI operation ' + index + ' failed or was out of order');
        const guestElapsedMs = (bytes.readUInt32LE(at + 16) - bytes.readUInt32LE(at + 12)) >>> 0;
        operations.push({ round, phase, guestElapsedMs });
    }
    return operations;
}
