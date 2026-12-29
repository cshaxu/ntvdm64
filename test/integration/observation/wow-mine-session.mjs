import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { runOwned } from '../../support/fixture-process.mjs';

export async function withMineObserver(observer, stage, binary, report, options, run) {
    const { env, target, startupOnly, inheritedDesktop, timeout, ownedJob, onSpawn, instance } = options;
    const controller = new AbortController();
    const args = [path.join(binary, 'run16.exe'), stage, report, ...(startupOnly ? [] : ['--wait']),
        target, '--observation-timeout-ms', String(timeout), ...(instance ? ['--observe-run16-id', String(instance)] : []), ...(ownedJob ? ['--observer-own-job'] : [])];
    let pid;
    let finished = false;
    const completion = runOwned(observer, args, {
        cwd: stage, env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: timeout + 10000,
        signal: controller.signal, onSpawn: child => { pid = child; onSpawn?.(pid, args); }
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { finished = true; });
    async function launcherExited() {
        const { receipt, error } = await completion;
        if (error) throw error;
        assert.equal(receipt.exit, 0, 'Game launcher observer failed');
        const record = fs.readFileSync(report, 'utf8');
        assert.match(record, /^result=exited\r?$/m, 'Game actions did not lead to a real launcher exit');
        assert.match(record, /^exit=0x00000000\r?$/mi, 'Game launcher returned a failure');
    }
    try {
        const image = path.join(binary, 'ntvdm.exe').toLowerCase();
        const deadline = Date.now() + 12000;
        let worker;
        do {
            const capture = {};
            const query = await runOwned(observer, ['--package-users', stage], {capture, timeout: 10000});
            assert.equal(query.exit, 0, 'Package user observation failed');
            const rows = capture.stdout.split(/\r?\n/).map(line => line.split('\t'))
                .filter(([, current]) => current?.toLowerCase() === image);
            assert(rows.length <= 1, 'Expected one staged WinMine worker');
            if (pid && rows.length) {
                worker = Number(rows[0][0]);
                break;
            }
            if (finished && !startupOnly) break;
            await delay(50);
        } while (Date.now() < deadline);
        if (!worker && finished) await launcherExited();
        assert(worker, 'No exact-package WinMine worker');
        if (startupOnly) await launcherExited();
        const desktop = inheritedDesktop ? '-' : 'NTVDMConsoleTest-' + pid;
        await run({ worker, pid, desktop, launcherExited });
        await launcherExited();
    } finally {
        if (!finished) controller.abort();
        await completion;
    }
}
