import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, freshEvidence, writeJson } from '../../support/fixture-process.mjs';

const root = freshEvidence('OutputRoot');
const results = [];
// The source map includes every #line. MSVC preprocessing the rejected
// arm ignores #line 166 inside the skipped CCPU arm of the second guard.
const source = new URL('../../../src/mvdm-host/dpmi32/modesw.c', import.meta.url);
const mapped = [];
let line = 1;
for (const text of fs.readFileSync(source, 'utf8').split(/\r?\n/)) {
    const anchor = /^#line (\d+)/.exec(text);
    if (text.startsWith('#error DIVERGENCE MVDM-HOST-DIV-619:')) mapped.push(line);
    line = anchor ? Number(anchor[1]) : line + 1;
}
assert.deepEqual(mapped, [110, 172]);
for (const [index, diagnosticLine] of [[1, 110], [2, 174]]) {
    const originalLine = mapped[index - 1];
    for (const expectedRejection of [false, true]) {
        const target = 'modesw-guard-' + index + (expectedRejection ? '-negative' : '');
        const stdout = path.join(root, target + '.log');
        const built = await buildFixture(['x86', target], { stdout });
        assert.equal(built.exit !== 0, expectedRejection, target + ' unexpected exit');
        if (expectedRejection) {
            const diagnostic = 'modesw-guard-' + index + '.c(' + diagnosticLine + '): fatal error C1189: #error:  DIVERGENCE MVDM-HOST-DIV-619';
            assert(fs.readFileSync(stdout, 'utf8').includes(diagnostic), 'Missing compiler rejection: ' + target);
        }
        results.push({ target, exit: built.exit, expectedRejection, originalLine, diagnosticLine });
    }
}
writeJson(path.join(root, 'results.json'), results);
console.log('PASS modesw: two selected branches and two mapped i386 rejections');
