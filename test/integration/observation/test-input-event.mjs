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
    return withTestEvents(observer, suffixes, ({ name }) => run(name));
}

async function withTestEvents(observer, suffixes, run) {
    const name = 'Local\\NtvTestInput-' + randomUUID().replaceAll('-', '');
    const args = suffixes.length ? ['--hold-test-event-group', name, ...suffixes] : ['--control-test-input-event', name];
    const child = spawn(observer, args, {
        stdio: ['pipe', 'pipe', 'ignore']
    });
    const output = createInterface({ input: child.stdout });
    const completion = once(child, 'close').then(([exit]) => ({ exit }), error => ({ error }));
    let released = false;
    child.stdin.on('error', () => {
        // An early controller exit is reported through the line or completion check.
    });
    const waitLine = async expected => {
        const result = await Promise.race([
            once(output, 'line', { signal: AbortSignal.timeout(5000) }).then(([line]) => ({ line })),
            completion
        ]);
        if (result.error) throw result.error;
        assert.equal(result.line, expected, 'Input event controller did not confirm ' + expected);
    };
    try {
        await waitLine('ready');
        return await run({
            name,
            async release() {
                if (released) return;
                const result = waitLine('released');
                child.stdin.write('1');
                await result;
                released = true;
            }
        });
    } finally {
        child.stdin.end();
        output.close();
        // EOF ends the controller even when the test aborts before release.
        const timer = new AbortController();
        const done = await Promise.race([completion, delay(5000, null, { signal: timer.signal })]);
        timer.abort();
        if (!done) {
            child.kill();
            await completion;
            throw new Error('Input event controller did not retire');
        }
        if (done.error) throw done.error;
        if (released || suffixes.length) assert.equal(done.exit, 0, 'Input event controller failed after release');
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
