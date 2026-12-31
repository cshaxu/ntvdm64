// @tool-integration isolated: changes process.env
import assert from 'node:assert/strict';
import path from 'node:path';
import { test } from 'node:test';
import { fileURLToPath } from 'node:url';
import { buildRunnerOptions, repo, runOwned, shortRoot, withScratchDirectory } from './fixture-process.mjs';

test('owned children retain local temporary paths and replace foreign ones', async () => {
    await withScratchDirectory('temp-env', async dir => {
        for (const candidate of [repo, dir, shortRoot()]) {
            const capture = {};
            const env = { ...process.env, TEMP: candidate, TMP: candidate, TMPDIR: repo };
            const child = await runOwned(process.env.ComSpec, ['/d', '/v:off', '/c', 'set TMP&set TEMP'],
                { capture, env });
            assert.equal(child.exit, 0);
            const expected = candidate === repo ? path.join(process.env.NTVDM_TEMP, 'current') : candidate;
            const values = Object.fromEntries(capture.stdout.trim().split(/\r?\n/).map(line => {
                const at = line.indexOf('=');
                return [line.slice(0, at).toUpperCase(), line.slice(at + 1)];
            }));
            for (const key of ['TMP','TEMP','TMPDIR']) assert.equal(values[key], expected);
        }
    });
});

test('compiler changes stay private and a changed base invalidates both targets', async t => {
    const saved = { ...process.env };
    t.after(() => {
        for (const key of ['NTVDM_VSDEVCMD', 'NTVDM_UNIT_CPU_PROFILE', 'NTVDM_TEST_TOOLCHAINS', 'NTVDM_TEST_SETUP_TAG', 'LIB']) {
            if (saved[key] === undefined) delete process.env[key];
            else process.env[key] = saved[key];
        }
    });
    process.env.NTVDM_VSDEVCMD = fileURLToPath(new URL('build-environment-fixture.cmd', import.meta.url));
    process.env.NTVDM_TEST_SETUP_TAG = 'parent';
    const runner = await buildRunnerOptions(1);
    assert.equal(process.env.NTVDM_TEST_COMPILER, undefined);
    assert(!JSON.stringify(runner.args).includes(runner.env.NTVDM_TEST_TOOLCHAINS));

    // Reinitializing either architecture in the child would now fail.
    Object.assign(process.env, runner.env, { NTVDM_TEST_SETUP_TAG: 'fail', NTVDM_UNIT_CPU_PROFILE: 'spc386' });
    const child = await import('./fixture-process.mjs?unit-child');
    assert.equal(process.env.NTVDM_TEST_TOOLCHAINS, undefined);
    assert.equal(process.env.NTVDM_TEST_COMPILER, undefined);
    for (const arch of ['x86', 'x64']) {
        const env = await child.buildEnvironment(arch);
        for (const name of ['TMP', 'TEMP', 'TMPDIR']) assert.equal(env[name], path.join(process.env.NTVDM_TEMP, 'current'));
        assert.equal(env.NTVDM_TEST_COMPILER, 'parent-' + arch);
        assert.equal(env.NTVDM_UNIT_CPU_PROFILE, 'spc386');
        assert.equal(env.NTVDM_TEST_TOOLCHAINS, undefined);
    }
    process.env.LIB = 'changed-library-selection';
    Object.assign(process.env, runner.env);
    const changed = await import('./fixture-process.mjs?unit-changed');
    await assert.rejects(changed.buildRunnerOptions(1), e => e instanceof AggregateError && e.errors.length === 2);
    process.env.NTVDM_TEST_SETUP_TAG = 'retry';
    const retry = await import('./fixture-process.mjs?unit-retry');
    assert.equal((await retry.buildEnvironment('x86')).NTVDM_TEST_COMPILER, 'retry-x86');
});
