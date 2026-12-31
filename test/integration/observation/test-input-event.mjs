import assert from 'node:assert/strict';
import { capturedTool, spawn, spawnSync } from '../../support/integration-process.mjs';
import { randomUUID } from 'node:crypto';
import { once } from 'node:events';
import { createInterface } from 'node:readline';
import { setTimeout as delay } from 'node:timers/promises';

export function withTestInputEvent(observer, run) {
    return withTestEvents(observer, [], run);
}

export function withTestEventGroup(observer, suffixes, run) {
    assert(suffixes.length, 'Expected named test event suffixes');
    return withTestEvents(observer, suffixes, ({ name, signal }) => run(name, signal));
}

async function withTestEvents(observer, suffixes, run) {
    const name = 'Local\\NtvTestInput-' + randomUUID().replaceAll('-', '');
    const args = suffixes.length ? ['--hold-test-event-group', name, ...suffixes] : ['--control-test-input-event', name];
    let released = false;
    return withObserverController(observer, args, send => run({
        name,
        signal(suffix) {
            const index = suffixes.indexOf(suffix);
            assert(index >= 0);
            return send(String(index), 'released');
        },
        async release() {
            if (released) return;
            await send('1', 'released');
            released = true;
        }
    }), () => released || suffixes.length);
}

export async function withObserverController(observer, args, run, requireSuccess = () => true, readyTimeout = 5000, ready = 'ready') {
    return withObserverProcess(observer, args, async (child, completion) => {
        const output = createInterface({ input: child.stdout });
        const waitLine = async (expected, timeout) => {
            const result = await Promise.race([
                once(output, 'line', { signal: AbortSignal.timeout(timeout) }).then(([line]) => ({ line })),
                completion
            ]);
            if (result.error) throw result.error;
            if ('exit' in result) throw Error(observer + ' exited ' + result.exit + ' before ' + expected);
            if (expected instanceof RegExp) {
                assert.match(result.line, expected);
                return result.line;
            }
            assert.equal(result.line, expected, args[0] + ' did not confirm ' + expected);
        };
        try {
            const receipt = await waitLine(ready, readyTimeout);
            return await run((command, expected, timeout = 5000) => {
                const result = waitLine(expected, timeout);
                child.stdin.write(command);
                return result;
            }, receipt);
        } finally { output.close(); }
    }, requireSuccess);
}

export async function withObserverProcess(observer, args, run, requireSuccess = () => true) {
    const child = spawn(observer, args, {
        // Inherit the suite's diagnostic stream instead of allocating
        // another hidden Console for a controller with three private handles.
        stdio: ['pipe', 'pipe', 2]
    });
    const completion = once(child, 'close').then(([exit]) => ({ exit }), error => ({ error }));
    child.stdin.on('error', () => {
        // An early controller exit is reported through the line or completion check.
    });
    let failed = false;
    try {
        return await run(child, completion);
    } catch (error) {
        failed = true;
        throw error;
    } finally {
        child.stdin.end();
        // EOF ends the controller even when the test aborts before release.
        const timer = new AbortController();
        const done = await Promise.race([completion, delay(5000, null, { signal: timer.signal })]);
        timer.abort();
        if (!done) {
            child.kill();
            await completion;
            throw new Error(args[0] + ' did not retire');
        }
        if (done.error) throw done.error;
        if (!failed && requireSuccess()) assert.equal(done.exit, 0, args[0] + ' failed');
    }
}

function eventOperation(observer, name, suffix, action, timeout) {
    const result = spawnSync(observer, ['--test-event-operation', name, suffix, action], { ...capturedTool, timeout });
    if (result.error) throw result.error;
    assert(result.status === 0 || result.status === 1, 'Named test event operation failed: ' + suffix);
    return result.status === 0;
}

export function waitTestEvent(observer, name, suffix, milliseconds) {
    assert(Number.isInteger(milliseconds) && milliseconds >= 0 && milliseconds <= 30000);
    return eventOperation(observer, name, suffix, String(milliseconds), milliseconds + 5000);
}

export function signalTestEvent(observer, name, suffix) {
    assert(eventOperation(observer, name, suffix, 'set', 5000), 'Named test event could not be signaled: ' + suffix);
}
