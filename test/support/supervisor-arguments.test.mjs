import assert from 'node:assert/strict';
import { test } from 'node:test';
import { supervisorArguments } from '../../tools/build/headless-run.mjs';

test('project launcher preserves the timeout, argument boundary and empty argument', () => {
    const file = 'application under test.exe';
    const argv = ['--timeout', 'a b', ''];
    assert.deepEqual(supervisorArguments(file, argv, 750),
        ['--tray=false', '--timeout', '750ms', '--', file, '--timeout', 'a b', '']);
});
