import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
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
        windowsHide: true, stdio: ['pipe', 'pipe', 'ignore']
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
