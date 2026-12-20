import assert from 'node:assert/strict';
import { test } from 'node:test';
import { fileURLToPath } from 'node:url';
import { buildRunnerOptions, prepareBuildEnvironments } from './fixture-process.mjs';

test('environment preparation joins distinct failures once before starting builds', async () => {
    await prepareBuildEnvironments([]);
    await assert.rejects(prepareBuildEnvironments(['bad-a', 'bad-b', 'bad-a']), error => {
        assert(error instanceof AggregateError);
        assert.deepEqual(error.errors.map(item => item.message),
            ['Invalid MSVC architecture', 'Invalid MSVC architecture']);
        return true;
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
    const runner = await buildRunnerOptions();
    assert.equal(process.env.NTVDM_TEST_COMPILER, undefined);
    assert(!JSON.stringify(runner.args).includes(runner.env.NTVDM_TEST_TOOLCHAINS));

    // Reinitializing either architecture in the child would now fail.
    Object.assign(process.env, runner.env, { NTVDM_TEST_SETUP_TAG: 'fail', NTVDM_UNIT_CPU_PROFILE: 'spc386' });
    const child = await import('./fixture-process.mjs?unit-child');
    assert.equal(process.env.NTVDM_TEST_TOOLCHAINS, undefined);
    assert.equal(process.env.NTVDM_TEST_COMPILER, undefined);
    for (const arch of ['x86', 'x64']) {
        const env = await child.buildEnvironment(arch);
        assert.equal(env.NTVDM_TEST_COMPILER, 'parent-' + arch);
        assert.equal(env.NTVDM_UNIT_CPU_PROFILE, 'spc386');
        assert.equal(env.NTVDM_TEST_TOOLCHAINS, undefined);
    }
    process.env.LIB = 'changed-library-selection';
    Object.assign(process.env, runner.env);
    const changed = await import('./fixture-process.mjs?unit-changed');
    await assert.rejects(changed.buildRunnerOptions(), e => e instanceof AggregateError && e.errors.length === 2);
    process.env.NTVDM_TEST_SETUP_TAG = 'retry';
    const retry = await import('./fixture-process.mjs?unit-retry');
    assert.equal((await retry.buildEnvironment('x86')).NTVDM_TEST_COMPILER, 'retry-x86');
});
