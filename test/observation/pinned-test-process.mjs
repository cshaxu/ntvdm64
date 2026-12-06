import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { runOwned } from './fixture-process.mjs';

export async function pinTestProcess(observer, pid, image, log) {
    assert(/^[1-9]\d*$/.test(String(pid)), 'Invalid test process PID');
    const control = new AbortController();
    let ended = false;
    const pending = runOwned(observer, ['--wait-exact-process-exit', String(pid), image], {
        signal: control.signal, timeout: 32000, stdout: log, stderr: log + '.err'
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { ended = true; });
    const report = () => fs.existsSync(log) ? fs.readFileSync(log, 'utf8') : '';
    async function close() {
        if (!ended) control.abort();
        await pending;
    }
    try {
        const deadline = Date.now() + 5000;
        let row;
        do {
            row = /^pinned pid=(\d+) created=([0-9a-f]{16})\r?$/im.exec(report());
            if (row || ended) break;
            await delay(25);
        } while (Date.now() < deadline);
        assert(row && Number(row[1]) === Number(pid) && !ended, 'Failed to pin exact test process: ' + image);
        return {
            pid: Number(pid), image, created: row[2],
            alive: () => !ended && !/^exit=/m.test(report()),
            async exit() {
                const result = await pending;
                if (result.error) throw result.error;
                assert.equal(result.receipt.exit, 0, 'Pinned process did not produce an exit receipt: ' + image);
                const value = /^exit=(\d+)\r?$/m.exec(report())?.[1];
                assert(value !== undefined, 'Missing pinned process exit code');
                return Number(value);
            },
            close
        };
    } catch (error) {
        await close();
        throw error;
    }
}

export function stopTestPackageProcess(observer, root, role, pinned, log) {
    return runOwned(observer, ['--stop-exact-package-process', root, role, String(pinned.pid), pinned.created], {
        cwd: root, stdout: log, stderr: log + '.err', timeout: 10000
    });
}

export function findPackageProcess(rows, binary, name) {
    const image = path.join(binary, name).toLowerCase();
    const matches = rows.filter(row => row.image.toLowerCase() === image);
    assert.equal(matches.length, 1, 'Expected one staged ' + name);
    return matches[0];
}
