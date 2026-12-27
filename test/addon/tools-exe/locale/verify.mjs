import assert from 'node:assert/strict';
import path from 'node:path';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../../../support/fixture-process.mjs';

export async function locale(argv, remaining) {
    const { Tool, Output } = fixtureOptions(['Tool', 'Output'], [], argv);
    const output = freshEvidence('Output', ['--output', Output]);
    const rows = [];
    for (const [locale, expected] of [['00000804','86'],['00000409','1'],['00000411','81'],['00000404','886'],['00000407','49'],
        ['00000400',null],['00000800',null],['00000000',null],['00000004',null],['FFFFFFFF',null],['804',null],['0000080G',null],['-1',null]]) {
        const capture = {};
        const result = await runOwned(Tool, [locale], { capture, timeout: remaining(10000) });
        const text = (capture.stdout + capture.stderr).trim();
        if (expected) { assert.equal(result.exit, 0); assert.equal(text, expected); }
        else { assert.notEqual(result.exit, 0); assert.equal(text, ''); }
        rows.push({ locale, exit: result.exit, country: text });
    }
    writeJson(path.join(output, 'result.json'), { passed:true, rows });
    console.log('PASS explicit locales and rejected default/neutral/malformed identifiers');
}
