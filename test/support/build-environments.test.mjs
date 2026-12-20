import assert from 'node:assert/strict';
import { test } from 'node:test';
import { prepareBuildEnvironments } from './fixture-process.mjs';

test('environment preparation joins distinct failures once before starting builds', async () => {
    await prepareBuildEnvironments([]);
    await assert.rejects(prepareBuildEnvironments(['bad-a', 'bad-b', 'bad-a']), error => {
        assert(error instanceof AggregateError);
        assert.deepEqual(error.errors.map(item => item.message),
            ['Invalid MSVC architecture', 'Invalid MSVC architecture']);
        return true;
    });
});
