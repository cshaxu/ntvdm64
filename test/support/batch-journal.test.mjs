import assert from 'node:assert/strict';
import test from 'node:test';
import { assertBatchJournal } from './batch-journal.mjs';

const expected = ['BEGIN:current', 'N32:current|bits=32|hook=1', 'N64:current|bits=64|hook=1', 'DONE:current'];
const [start, native32, native64, end] = expected;
test('exact batch journal', () => assertBatchJournal([...expected], expected));
test('reject invalid expected journal definitions', () => {
    for (const definition of [null, [], [start, 32]]) {
        assert.throws(() => assertBatchJournal([...expected], definition), /Expected a nonempty journal case/);
    }
});
for (const [reason, lines] of Object.entries({
    missing: [start, native32, end],
    duplicate: [start, native32, native32, native64, end],
    order: [start, native64, native32, end],
    stale: expected.map(line => line.replace('current', 'old')),
    width: [start, native32.replace('bits=32', 'bits=64'), native64, end],
    hook: [start, native32.replace('hook=1', 'hook=0'), native64, end],
    extra: [...expected, end]
})) {
    test('reject journal with ' + reason, () => {
        assert.throws(() => assertBatchJournal(lines, expected), /Missing, duplicate/);
    });
}
