import assert from 'node:assert/strict';
import { fixtureOptions } from '../../../support/fixture-process.mjs';
import { cliCases } from '../cli.mjs';

export async function locale(argv, remaining, files) {
    const { Tool } = fixtureOptions(['Tool'], [], argv);
    const rows = [];
    const vectors = [['00000804','86'],['00000409','1'],['00000411','81'],['00000404','886'],['00000407','49'],
        ['00000400',null],['00000800',null],['00000000',null],['00000004',null],['FFFFFFFF',null],['804',null],['0000080G',null],['-1',null]]
        .map(([locale, expected]) => ({ args: [locale], expected, direct: locale === '00000804' || locale === '-1' }));
    // Keep two real CLI probes. All other locales share the memory driver.
    const driverSha256 = await cliCases(Tool, vectors, remaining, 10000, files && {batch:files.batch});
    for (const { args: [locale], expected, direct, result } of vectors) {
        const { exit, stdout, stderr, elapsedMs } = result;
        const text = (stdout + stderr).trim();
        if (expected) { assert.equal(exit, 0); assert.equal(text, expected); }
        else { assert.notEqual(exit, 0); assert.equal(text, ''); }
        rows.push({ locale, exit, country: text, direct, elapsedMs });
    }
    console.log('PASS explicit locales and rejected default/neutral/malformed identifiers');
    return { rows, driverSha256 };
}
