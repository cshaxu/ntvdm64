import assert from 'node:assert/strict';
import { fixtureOptions } from '../../../support/fixture-process.mjs';
import { cli } from '../cli.mjs';

export async function locale(argv, remaining) {
    const invoke = cli(remaining, 10000);
    const { Tool } = fixtureOptions(['Tool'], [], argv);
    const rows = [];
    for (const [locale, expected] of [['00000804','86'],['00000409','1'],['00000411','81'],['00000404','886'],['00000407','49'],
        ['00000400',null],['00000800',null],['00000000',null],['00000004',null],['FFFFFFFF',null],['804',null],['0000080G',null],['-1',null]]) {
        const { exit, stdout, stderr } = await invoke(Tool, [locale]);
        const text = (stdout + stderr).trim();
        if (expected) { assert.equal(exit, 0); assert.equal(text, expected); }
        else { assert.notEqual(exit, 0); assert.equal(text, ''); }
        rows.push({ locale, exit, country: text });
    }
    console.log('PASS explicit locales and rejected default/neutral/malformed identifiers');
    return { rows };
}
