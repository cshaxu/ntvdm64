import assert from 'node:assert/strict';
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
assert.equal(proof('', [first, second]).length, 2);
assert.equal(proof('', [first, first, second]).length, 2);
for (const [before, snapshots, expected] of [
    [first.text, [first, second], /Stale/],
    ['', [first], /Missing complete/],
    ['', [second, first], /reordered/],
    ['', [{ ...first, text: first.text + first.text }, second], /Duplicate/],
    ['', [{ ...first, line: 1 }, second], /premature/],
    ['', [first, { ...second, text: second.text.replace('bytes available XMS memory', 'missing') }], /actual MEM output/],
    ['', [first, second, { line: 6, text: page('mem', 43) }], /Extra/],
    ['', [{ ...first, line: 5 }, second], /Ambiguous/]
]) assert.throws(() => proof(before, snapshots), expected);
console.log('PASS typeahead repeated pages and eight negative controls');
