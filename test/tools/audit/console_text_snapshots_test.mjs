import { test } from 'node:test';
import assert from 'node:assert/strict';
import { mergeConsoleTextSnapshots } from '../../../tools/audit/Merge-ConsoleTextSnapshots.mjs';

test('console snapshots preserve scrolling, repeated output and growing prompts', () => {
    const first = '# viewport\r\n[0] prompt\r\n[2] MEM result\r\n[3] depth one\r\n[5] exit';
    const second = '[0] MEM result\r\n[1] depth one\r\n[3] exit\r\n[5] MEM result\r\n[6] depth two';
    const third = '[0] exit\r\n[2] MEM result\r\n[3] depth two\r\n[5] Bad command or filename';
    const merged = mergeConsoleTextSnapshots([first, first, second, second, third]);
    assert.equal([...merged.matchAll(/MEM result/g)].length, 2);
    assert.match(merged, /Bad command or filename/);
    assert.throws(() => mergeConsoleTextSnapshots([first, '[0] unrelated repaint']), /no contiguous text overlap/);
    assert.throws(() => mergeConsoleTextSnapshots([first, '# capture-error=1237', first]), /capture failed/);

    const grown = mergeConsoleTextSnapshots(['[0] banner\n[1] R:\\>', '[0] banner\n[1] R:\\>mem\n[2] result']);
    assert.equal([...grown.matchAll(/R:\\>/g)].length, 1);
    assert.match(grown, /R:\\>mem/);
    const transcript = mergeConsoleTextSnapshots([
        '[0] DOS prompt\n[1] Microsoft Windows [Version 10]\n[2] native command',
        '[0] Microsoft Windows [Version 10]\n[1] native command\n[2] DOS result',
        '[0] native command\n[1] DOS result\n[2] exit'
    ]);
    assert.equal([...transcript.matchAll(/Microsoft Windows \[Version/g)].length, 1);
    assert.equal([...transcript.matchAll(/DOS result/g)].length, 1);
    assert.match(transcript, /exit/);
});
