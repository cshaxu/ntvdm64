import assert from 'node:assert/strict';
import { capturedTool, spawnSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath } from '../../support/output-path.mjs';
import { repo, runOwned } from '../../support/fixture-process.mjs';

export async function pinTestProcess(observer, pid, image, log, { watchMs } = {}) {
    assert(/^[1-9]\d*$/.test(String(pid)), 'Invalid test process PID');
    assert(watchMs === undefined || (Number.isInteger(watchMs) && watchMs > 0 && watchMs <= 1230000),
        'Invalid test process watch deadline');
    const control = new AbortController();
    let ended = false;
    const args = watchMs === undefined ? ['--wait-exact-process-exit', String(pid), image] :
        ['--watch-exact-process', String(pid), image, String(watchMs)];
    const capture = {};
    const ready = Promise.withResolvers();
    const pending = runOwned(observer, args, {
        signal: control.signal, leafProcess: true, timeout: (watchMs ?? 30000) + 2000, capture,
        onOutput() {
            // The exact-process observer flushes one complete line after it
            // owns the handle. A pipe chunk can end inside the creation time.
            const row = /^pinned pid=(\d+) created=([0-9a-f]{16})\r?\n/im.exec(capture.stdout);
            if (row) ready.resolve(row);
        }
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { ended = true; });
    const report = () => capture.stdout ?? '';
    async function close() {
        if (!ended) control.abort();
        await pending;
        if (log) {
            fs.writeFileSync(checkedPath(log), report(), {flag:'wx'});
            fs.writeFileSync(checkedPath(log + '.err'), capture.stderr ?? '', {flag:'wx'});
            log = undefined;
        }
    }
    const timer = setTimeout(() => ready.resolve(null), 5000);
    try {
        const row = await Promise.race([ready.promise, pending.then(() => null)]);
        assert(row && Number(row[1]) === Number(pid) && !ended && !/^exit=/m.test(report()),
            'Failed to pin exact test process: ' + image);
        return {
            pid: Number(pid), image, created: row[2],
            alive: () => !ended && !/^exit=/m.test(report()),
            diagnostics() {
                const output = report();
                const module = /^module base=(0x[0-9a-f]+) size=(0x[0-9a-f]+)\r?$/im.exec(output);
                const samples = [...output.matchAll(/^cpu-100ns=(\d+)\r?$/gm)];
                const exit = /^exit=(\d+)\r?$/m.exec(output);
                return { base: module?.[1], size: module?.[2], cpuSeconds: samples.length ?
                    Number(samples.at(-1)[1]) / 10000000 : undefined, exit: exit ? Number(exit[1]) : undefined };
            },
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
    } finally { clearTimeout(timer); }
}

export function stopTestPackageProcess(observer, root, role, pinned, log, ownerPid) {
    const args = ['--stop-exact-package-process', root, role, String(pinned.pid), pinned.created];
    if (ownerPid !== undefined) args.push(String(ownerPid));
    return runOwned(observer, args, {
        cwd: root, timeout: 10000, ...(log && { stdout: log, stderr: log + '.err' })
    });
}

export function findPackageProcess(rows, binary, name) {
    const image = path.join(binary, name).toLowerCase();
    const matches = rows.filter(row => row.image.toLowerCase() === image);
    assert.equal(matches.length, 1, 'Expected one staged ' + name);
    return matches[0];
}

export function stageProcessRows(root, observerPid = 0) {
    return processRows([root, String(process.pid), String(observerPid)]);
}

export function testProcessDescendants(pid, commandImage) {
    assert(Number.isInteger(pid) && pid > 0, 'Invalid observer PID');
    const args = [String(pid), '--descendants'];
    if (commandImage) args.push(commandImage);
    return processRows(args, Boolean(commandImage));
}

export function processRowsForImage(image, commandFragment = '') {
    return processRows([image, commandFragment]);
}

export function processRowsForCommand(fragment) {
    assert(fragment, 'Expected a command marker');
    return processRows(['--command-contains'], true, { ...process.env, NTVDM_TEST_COMMAND_MARKER: fragment });
}

export function processCommandRowsForImage(image) {
    return processRows([image, "", "--command-line"], true);
}

function processRows(args, includeCommand = false, env = process.env) {
    const result = spawnSync('cscript.exe', ['//nologo', path.join(repo, 'test/integration/observation/find-guest-copy-users.js'), ...args],
        { ...capturedTool, env, encoding: 'utf8', timeout: 10000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'Test process query failed');
    return result.stdout.trim().split(/\r?\n/).filter(Boolean).map(line => {
        const row = /^PID=(\d+) parent=(\d+) image=([^\t]*)(?:\t(.*))?$/.exec(line);
        assert(row, 'Malformed test process row');
        const identity = { pid: Number(row[1]), parent: Number(row[2]), image: row[3] };
        if (includeCommand) identity.commandLine = decodeURIComponent(row[4] ?? '');
        return identity;
    });
}
