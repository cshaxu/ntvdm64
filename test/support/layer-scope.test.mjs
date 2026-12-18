import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { test } from 'node:test';
import { fileURLToPath } from 'node:url';
import { cmake } from './cmake.mjs';

const fixture = fileURLToPath(new URL('../tools/build/layer-scope.cmake', import.meta.url));
test('delivery uses the innermost changed owner and rejects narrower requests', () => {
    const run = flag => spawnSync(cmake, ['-DNEGATIVE=' + flag, '-P', fixture], {encoding: 'utf8'});
    const positive = run('OFF');
    assert.equal(positive.status, 0, positive.stderr);
    const negative = run('ON');
    assert.notEqual(negative.status, 0);
    assert.match(negative.stderr, /omitted changed input: from-F, detected B/);
    const gate = run('gate');
    assert.notEqual(gate.status, 0);
    assert.match(gate.stderr, /library-boundary requires A or B/);
});
