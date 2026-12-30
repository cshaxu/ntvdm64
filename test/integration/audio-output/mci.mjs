import assert from 'node:assert/strict';
import fs from 'node:fs';
import { setTimeout as delay } from 'node:timers/promises';
import { runOwned } from '../../support/fixture-process.mjs';
import { runtimeWorkerPid } from '../observation/runtime-package.mjs';

export async function observeEndpoint(observer, timeout, stage, endpoint, { marker, ready }, signal) {
    const deadline = Date.now() + timeout + 30000;
    while (!fs.existsSync(marker)) {
        assert(Date.now() < deadline, 'Guest MCI start marker timed out');
        await delay(50, undefined, { signal });
    }
    const pid = runtimeWorkerPid(observer, stage);
    assert(pid, 'No guest worker at MCI start');
    const result = await runOwned(endpoint, [ready, pid], { signal, timeout: 70000 });
    assert.equal(result.exit, 0, 'Expected rendered 500Hz/1000Hz sequence was not observed. ' + result.stdout + result.stderr);
}

export function readOperations({ mci, port }) {
    const bytes = fs.readFileSync(mci);
    const phases = port >= 0 ? [1, 6, 2, 3, 4] : [1, 2, 3, 4];
    assert.equal(bytes.length, 40 * phases.length, 'Expected two complete rounds of MCI records');
    for (let index = 0; index < 2 * phases.length; index++) {
        const at = index * 20;
        const round = 1 + Math.floor(index / phases.length);
        const phase = phases[index % phases.length];
        assert(bytes.toString('ascii', at, at + 4) === 'MCI2' && bytes.readUInt16LE(at + 4) === round &&
            bytes.readUInt16LE(at + 6) === phase && bytes.readUInt32LE(at + 8) === 0,
            'MCI operation ' + index + ' failed or was out of order');
    }
}
