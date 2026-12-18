import assert from 'node:assert/strict';
import { test } from 'node:test';
import { passedGates } from '../../tools/audit/retry-gates.mjs';

const contract = { PackageSha256: 'candidate', RequestedGates: [], FromLayer: 'B', UnitsOmitted: false };
const previous = { ...contract, Gates: [
    { Gate: 'unit-tests', Passed: true, Status: 'passed' },
    { Gate: 'w9xfat', Passed: false, Status: 'failed' }
] };

test('delivery retry carries only proven passes and preserves their original source', () => {
    const ok = passedGates(previous, contract, 'attempt-1');
    assert.deepEqual(['unit-tests', 'w9xfat', 'guest-lfn'].filter(name => !ok.has(name)), ['w9xfat', 'guest-lfn']);
    const again = { ...contract, Gates: [...ok.values(), previous.Gates[1]] };
    assert.equal(passedGates(again, contract, 'attempt-2').get('unit-tests').PassedIn, 'attempt-1');
});

test('delivery retry refuses changed package, layer, unit or integration selection', () => {
    for (const change of [{ PackageSha256: 'other' }, { FromLayer: 'F' }, { UnitsOmitted: true },
        { RequestedGates: ['w9xfat'] }])
        assert.throws(() => passedGates(previous, { ...contract, ...change }, 'attempt-1'), /Retry changed/);
    assert.throws(() => passedGates({ ...contract, Gates: [] }, contract, 'attempt-1'), /No failed gate/);
});
