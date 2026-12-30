import assert from 'node:assert/strict';
import path from 'node:path';
import { repo, runOwned } from '../../support/fixture-process.mjs';
import { withObserverController } from './test-input-event.mjs';

const observer = path.join(repo, 'assets/test/host/console-live-snapshot.exe');

export function withConsole(run) {
    return withObserverController(observer, ['--batch'], request => run({
        async screen(pid, {viewport = false, optional = false} = {}) {
            const reply = await request(pid + (viewport ? ' viewport\n' : ' screen\n'), /^(?:screen\t|unavailable$)/);
            if (optional && reply === 'unavailable') return '';
            assert.notEqual(reply, 'unavailable', 'Console not available for ' + pid);
            return reply.slice(7).replaceAll('\t', '\n').trim();
        },
        send(pid, text) {
            assert(text.length && !/[\n\0]/.test(text));
            return request(pid + ' keys ' + text + '\n', 'sent');
        }
    }));
}

export async function setupDialog(pid, steps, onSpawn) {
    const capture = {};
    const result = await runOwned(observer, [pid, 'setup-dialog', ...steps.flat()],
        {capture, timeout: 90000, onSpawn});
    assert.equal(result.exit, 0, capture.stdout + capture.stderr);
    return capture.stdout;
}
