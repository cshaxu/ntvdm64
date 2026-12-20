import assert from 'node:assert/strict';

// Keep the original suite traversal, including gates never reached last time.
export function passedGates(previous, contract, attempt) {
    for (const [field, expected] of Object.entries(contract))
        assert.deepEqual(previous[field], expected, 'Retry changed ' + field);
    assert(previous.Gates.some(row => !row.Passed), 'No failed gate to retry');
    const passed = new Map(), seen = new Set();
    for (const row of previous.Gates) {
        assert(!seen.has(row.Gate), 'Duplicate gate receipt');
        seen.add(row.Gate);
        if (row.Passed === true && row.Status === 'passed') {
            passed.set(row.Gate, { ...row, PassedIn: row.PassedIn ?? attempt });
        }
    }
    return passed;
}
