import assert from 'node:assert/strict';
import test from 'node:test';
import { correlateWowCallbacks } from './wow-callback-correlation.mjs';

const base = 9007199254741000n;
const window = '00123456';
const thread = 123;
const frequency = 10000000n;
const latency = Array.from({ length: 15 }, (_, index) => ({
    operation: BigInt(index), start: base + BigInt(index * 100), stop: base + BigInt(index * 100 + 50), frequency
}));
const callbacks = latency.flatMap(({ start }, index) => [0, 1].map(up => {
    const entered = start + BigInt(10 + 10 * up);
    const returned = start + BigInt(60 - 20 * up);
    return { slot: 2 * index + up, window, thread, frequency, message: (index < 12 ? 516 : 513) + up, entered, returned,
        normal: 1, accepted: 1, phase_count: 1, phase_entered: entered + 2n, phase_returned: returned - 2n };
}));
test('WOW callback correlation preserves nested intervals and negative observation lag', () => {
    const pairs = correlateWowCallbacks(latency, callbacks, window, thread);
    assert.equal(pairs.length, 15);
    assert.equal(pairs[0].nested, true);
    assert.equal(pairs[0].observationAfterReturnUs, -1);
});
const negatives = {
    thread: rows => { rows[0].thread = 124; },
    window: rows => { rows[0].window = '00123457'; },
    message: rows => { rows[0].message = 517; },
    clock: rows => { rows[0].frequency = 1n; },
    ordering: rows => { rows[0].entered = 1n; },
    missing: rows => { rows.pop(); },
    duplicate: rows => { rows[1].slot = 0; },
    'phase-order': rows => { rows[0].phase_returned = rows[0].phase_entered - 1n; },
    'phase-count': rows => { rows[0].phase_count = 2; },
    'phase-outside': rows => { rows[0].phase_entered = rows[0].entered - 1n; }
};
for (const [name, mutate] of Object.entries(negatives)) {
    const rows = callbacks.map(item => ({ ...item }));
    mutate(rows);
    test('WOW callback correlation rejects ' + name, () => {
        assert.throws(() => correlateWowCallbacks(latency, rows, window, thread), { name: 'AssertionError' });
    });
}
