import assert from 'node:assert/strict';
import { test } from 'node:test';
import path from 'node:path';
import { headlessRun } from '../../tools/build/headless-run.mjs';

test('project launcher preserves the timeout, argument boundary and empty argument', () => {
    const file = 'application under test.exe';
    const argv = ['--timeout', 'a b', ''];
    const command = headlessRun(file, argv, 750);
    assert.equal(command.executable, path.resolve(process.env.NTVDM_HEADLESS_RUN || 'assets/toolchains/headless-run/v2.0.0/headless-run.exe'));
    assert.deepEqual(command.args,
        ['--tray=false', '--timeout', '750ms', '--', file, '--timeout', 'a b', '']);
});
