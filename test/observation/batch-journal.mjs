import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

export function assertBatchJournal(actual, expected) {
    assert(Array.isArray(expected) && expected.length > 0 && expected.every(line => typeof line === 'string'),
        'Expected a nonempty journal case');
    assert.deepEqual(actual, expected, 'Missing, duplicate, stale, wrong-width or reordered batch execution journal');
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const [actualPath, expectedPath, ...extra] = process.argv.slice(2);
    assert(actualPath && expectedPath && !extra.length, 'Expected ACTUAL.txt EXPECTED.json');
    const lines = fs.readFileSync(actualPath, 'utf8').replace(/^\uFEFF/, '').split(/\r\n|\n|\r/);
    if (lines.at(-1) === '') lines.pop();
    const expected = JSON.parse(fs.readFileSync(expectedPath, 'utf8').replace(/^\uFEFF/, ''));
    assertBatchJournal(lines, expected);
}
