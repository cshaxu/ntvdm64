import assert from 'node:assert/strict';

export function assertBatchJournal(actual, expected) {
    assert(Array.isArray(expected) && expected.length > 0 && expected.every(line => typeof line === 'string'),
        'Expected a nonempty journal case');
    assert.deepEqual(actual, expected, 'Missing, duplicate, stale, wrong-width or reordered batch execution journal');
}
