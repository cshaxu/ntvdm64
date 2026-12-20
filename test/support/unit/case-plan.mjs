import assert from 'node:assert/strict';

const identity = row => JSON.stringify([row.profile ?? row.suite, row.case, row.architecture, row.component]);

// Native contracts and host objects run in registration order, including replay.
export function planCases(cases) {
    const expected = cases.map(identity);
    assert.equal(new Set(expected).size, expected.length, 'Duplicate unit registration');
    return actual => {
        assert(actual.every(row => row.passed), 'Failed unit receipt');
        assert.deepEqual(actual.map(identity), expected, 'Unit receipts differ from selection');
    };
}

export function checkReplay(plan, selected) {
    assert.deepEqual(selected.map(row => [row.suite ?? row.profile, row.case, row.architecture]),
        Object.entries(plan).flatMap(([name, labels]) => labels.map(label => [name, label, 'x86'])),
        'CPU replay differs from the primary selection');
}
