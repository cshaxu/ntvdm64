import assert from 'node:assert/strict';
import fs from 'node:fs';

export function verifyModeswGuards() {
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
    return {
        'modesw-guard-1-negative': /modesw-guard-1\.c\(110\): fatal error C1189: #error:  DIVERGENCE MVDM-HOST-DIV-619/,
        'modesw-guard-2-negative': /modesw-guard-2\.c\(174\): fatal error C1189: #error:  DIVERGENCE MVDM-HOST-DIV-619/
    };
}
