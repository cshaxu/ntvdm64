import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, freshEvidence, writeJson } from '../../observation/fixture-process.mjs';

const root = freshEvidence('OutputRoot');
const results = [];
for (const [index, originalLine] of [[1, 110], [2, 172]]) {
    for (const expectedRejection of [false, true]) {
        const target = 'modesw-guard-' + index + (expectedRejection ? '-negative' : '');
        const stdout = path.join(root, target + '.log');
        const built = await buildFixture(['x86', target], { stdout });
        assert.equal(built.exit !== 0, expectedRejection, target + ' unexpected exit');
        if (expectedRejection) {
            const diagnostic = '(' + originalLine + '): fatal error C1189: #error:  DIVERGENCE MVDM-HOST-DIV-619';
            assert(fs.readFileSync(stdout, 'utf8').includes(diagnostic), 'Missing original-line rejection: ' + target);
        }
        results.push({ target, exit: built.exit, expectedRejection, originalLine });
    }
}
writeJson(path.join(root, 'results.json'), results);
console.log('PASS modesw: two selected branches and two original-line i386 rejections');
