import assert from 'node:assert/strict';
import test from 'node:test';
import { assertTypeaheadWitness } from './typeahead-witness.mjs';

function page(command, size) {
    return ['Z:\\>' + command, '655360 bytes total conventional memory', '655360 bytes available to MS-DOS',
        size + ' largest executable program size', '24117248 bytes total contiguous extended memory',
        '0 bytes available contiguous extended memory', '15434752 bytes available XMS memory',
        'MS-DOS resident in High Memory Area', ''].join('\n');
}
const first = { line: 3, text: page('run16 mem', 42) };
const second = { line: 5, text: page('mem', 42) };
const proof = (before, snapshots) => assertTypeaheadWitness(before, snapshots, ['run16 mem', 'mem'], [2, 4]);
const expectedWitnesses = [
    { Command: 'run16 mem', Size: '42', FirstSnapshot: 3 },
    { Command: 'mem', Size: '42', FirstSnapshot: 5 }
];

test('typeahead identifies two MEM reports in command order', () => {
    assert.deepEqual(proof('', [first, second]), expectedWitnesses);
});
test('typeahead treats a repeated snapshot as the same execution', () => {
    assert.deepEqual(proof('', [first, first, second]), expectedWitnesses);
});
for (const [description, before, snapshots, expected] of [
    ['stale output', first.text, [first, second], /Stale/],
    ['missing output', '', [first], /Missing complete/],
    ['reordered pages', '', [second, first], /reordered/],
    ['duplicate output in one page', '', [{ ...first, text: first.text + first.text }, second], /Duplicate/],
    ['premature output', '', [{ ...first, line: 1 }, second], /premature/],
    ['incomplete MEM report', '', [first, { ...second, text: second.text.replace('bytes available XMS memory', 'missing') }], /actual MEM output/],
    ['unexpected third execution', '', [first, second, { line: 6, text: page('mem', 43) }], /Extra/],
    ['ambiguous attribution', '', [{ ...first, line: 5 }, second], /Ambiguous/]
]) {
    test('typeahead rejects ' + description, () => assert.throws(() => proof(before, snapshots), expected));
}
