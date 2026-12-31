import {signal as notifyDeadline} from '../../../tools/audit/SuiteDeadline.mjs';
import path from 'node:path';
import { runOwned } from '../fixture-process.mjs';
import assert from 'node:assert/strict';

// Each invocation receives the original command, including argv[0]. Only
// private build outputs beside the runner may be selected as modules.
export function moduleBatchArgs(cases) {
    assert(cases.length, 'Empty module batch');
    return cases.flatMap(({module, command, name}) => {
        assert(/^ctest-[a-z0-9_-]+\.dll$/i.test(module), 'Invalid module: ' + name);
        assert(command.length > 0 && command.length <= 512, 'Invalid argument count: ' + name);
        return [module, String(command.length - 1), ...command];
    });
}

// The caller also checks the process exit. A clean, premature process exit
// cannot stand in for the final per-case receipt.
export function moduleBatchReceipts(stdout, cases, onReceipt) {
    const elapsed = [];
    let start = 0;
    for (const marker of stdout.matchAll(/^CTEST_RESULT [^\n]*(?:\n|$)/gm)) {
        const index = elapsed.length, item = cases[index];
        const match = /^CTEST_RESULT (\d+) (-?\d+) (\d+)\r?\n?$/.exec(marker[0]);
        assert(item && match && Number(match[1]) === index, 'Invalid module receipt at ' + (item?.name ?? index));
        assert.equal(Number(match[2]), 0, item.name + ' exited ' + match[2]);
        const ms = Number(match[3]);
        assert(Number.isSafeInteger(ms), 'Invalid duration: ' + item.name);
        elapsed.push(ms);
        const next = marker.index + marker[0].length;
        onReceipt?.(index, ms, start, marker.index, next);
        start = next;
    }
    assert.equal(elapsed.length, cases.length, 'Missing module receipt: ' + cases[elapsed.length]?.name);
    return elapsed;
}

function moduleOutputs(stdout, cases) {
    const rows = [];
    moduleBatchReceipts(stdout, cases, (i, elapsedMs, start, end, next) => {
        if (i === cases.length - 1) assert(next === stdout.length && stdout.endsWith('\n'));
        rows.push({stdout:stdout.slice(start, end), elapsedMs});
    });
    return rows;
}

// Only an ordered, successful unload earns the next case its own deadline.
export function moduleWatchdog(cases, timeout) {
    let completed = 0, partial = '';
    return {
        get completed() { return completed; },
        progress(chunk) {
            const lines = (partial + chunk).split(/\r?\n/);
            partial = lines.pop();
            const before = completed;
            for (const line of lines) {
                const hit = /^CTEST_RESULT (\d+) 0 \d+$/.exec(line);
                if (hit && +hit[1] === completed && completed < cases.length) ++completed;
            }
            if (completed > before && completed < cases.length) return cases[completed].timeout ?? timeout;
        }
    };
}

export async function runModuleBatch(directory, cases, options) {
    const capture = {};
    const watchdog = moduleWatchdog(cases, options.timeout);
    let exit, pid, current;
    function report() {
        if (current) notifyDeadline('exit', undefined, current);
        current = cases[watchdog.completed]?.module;
        if (current) notifyDeadline('spawn', undefined, current);
    }
    function progress(chunk) {
        const next = watchdog.progress(chunk);
        if (process.env.NTVDM_TRACE_ENTRY && cases[watchdog.completed]?.module !== current) report();
        return next;
    }
    if (process.env.NTVDM_TRACE_ENTRY) report();
    try {
        ({exit,pid} = await runOwned(path.join(directory,'ctest-batch.exe'),
            ['--streams', ...moduleBatchArgs(cases)], {...options, capture, progress}));
    } catch (error) {
        // Each module flushes stderr first, then stdout after unload. Expose
        // the unacknowledged boundary even when the outer owner kills the job.
        const {completed} = watchdog;
        const next = cases[completed];
        const pending = next ? [next.module, ...next.command.slice(1)].join(' ') : 'process exit';
        error.message += ` (${next?.timeout ?? options.timeout} ms, ${completed}/${cases.length} complete, pending ${pending})`;
        throw error;
    } finally {
        if (current) notifyDeadline('exit', undefined, current);
    }
    assert.equal(exit, 0, cases.map(c => c.name).join(' ') + '\n' + capture.stdout + capture.stderr);
    const errors = moduleOutputs(capture.stderr, cases);
    return moduleOutputs(capture.stdout, cases).map((row, i) => {
        assert.equal(errors[i].elapsedMs, row.elapsedMs, cases[i].name);
        return {...row, stderr:errors[i].stdout, pid, exit};
    });
}

// A standalone child fills the same capture as a freshly loaded module.
// The batch protocol contributes exactly one delimiter to each stream.
export async function executeUnit(image, args, options, pending, result) {
    const {capture} = pending;
    if (!result) return runOwned(image, args, {...options, capture, onSpawn:pid => { pending.pid = pid; }});
    capture.stdout = result.stdout.replace(/\r?\n$/, '');
    capture.stderr = result.stderr.replace(/\r?\n$/, '');
    return result;
}
