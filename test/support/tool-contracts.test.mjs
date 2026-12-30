import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import { buildOwnedPath, checkedPath, current, shortScratch } from './output-path.mjs';
import { fixtureOptions, prepareBuildEnvironments, repo } from './fixture-process.mjs';
import { malformedManifests } from './manifest-vectors.mjs';
import { packageComponents, parsePackageManifest } from './package-manifest.mjs';
import { packagePlan } from '../integration/observation/stage-package.mjs';
import { prepareBuildCleanup } from '../../tools/build/Clear-BuildOutput.mjs';

test('environment preparation joins distinct failures once before starting builds', async () => {
    await prepareBuildEnvironments([]);
    await assert.rejects(prepareBuildEnvironments(['bad-a', 'bad-b', 'bad-a']), error => {
        assert(error instanceof AggregateError);
        assert.deepEqual(error.errors.map(item => item.message),
            ['Invalid MSVC architecture', 'Invalid MSVC architecture']);
        return true;
    });
});

test('output names must stay within writable non-cache scope', () => {
    for (const key of ['RunRoot', 'TempRoot'])
        assert.throws(() => fixtureOptions([key], [], ['-' + key, repo]), /outside build/);
    const root = path.join(current, 'path-check');
    for (const file of [path.parse(shortScratch).root, path.join(shortScratch,'../other'), path.join(repo, 'src/probe'),
        path.join(root, 'NUL.txt'), path.join(root, 'result:stream'), path.join(root, 'result.')])
        assert.throws(() => checkedPath(file));
    assert.throws(() => buildOwnedPath(path.join(repo, 'build/.ninja/foreign')));
    assert.throws(() => checkedPath(path.join(repo, 'build/Fixtures/foreign'), { cache: true }));
});

test('manifest parser accepts ordered subsets and rejects ambiguous rows before publication', () => {
    const rows = packageComponents.map(Name => ({
        Name, Machine: 332, RelativePath: path.join('system32', Name), Sha256: 'a'.repeat(64)
    }));
    const baseline = JSON.stringify(rows);
    for (let size = 10; size <= rows.length; ++size) {
        const subset = rows.slice(0, size);
        assert.deepEqual(parsePackageManifest(Buffer.from('\uFEFF' + JSON.stringify(subset))), subset);
    }
    for (const [name, value] of Object.entries(malformedManifests(baseline, rows)))
        assert.throws(() => parsePackageManifest(Buffer.from(value)), undefined, name);
});

test('package layout and collisions are decided before any copy', t => {
    const image = 'run16.exe';
    const root = path.join(current, 'virtual-package');
    const plan = names => packagePlan(root, {runtimeImages: [image], topLevelNames: names});
    t.mock.method(fs, 'lstatSync', file => ({
        isDirectory: () => path.basename(file) === 'system32',
        isFile: () => true, isSymbolicLink: () => path.basename(file) === 'link'
    }));
    t.mock.method(fs, 'readdirSync', () => [image]);
    t.mock.method(fs, 'readFileSync', () => Buffer.from('image'));
    assert.deepEqual(plan([image]).binaries, plan(['system32']).binaries);
    assert.throws(() => plan([image, 'system32']), /Mixed package/);
    assert.throws(() => plan([image, 'RUN16.EXE']), /collision/);
    assert.throws(() => plan(['link']), /Linked/);
    for (const name of ['..', 'nested/file', '.git', 'logs']) assert.throws(() => plan([name]));
});

test('cleanup rejects unreviewed, active, ambiguous and persistent inputs before deletion', t => {
    const target = ['current/outputs'];
    t.mock.method(fs, 'lstatSync', () => ({
        isDirectory: () => true, isSymbolicLink: () => false, isFile: () => false
    }));
    t.mock.method(fs.realpathSync, 'native', file => file);
    assert.throws(() => prepareBuildCleanup({target}), /manifest/);
    assert.throws(() => prepareBuildCleanup({target, apply:true}), /join/);
    assert.throws(() => prepareBuildCleanup({target, apply:true, inventory:true}), /Inventory/);
    for (const item of ['current/..', 'current/fixtures', 'current/locks', 'current/*'])
        assert.throws(() => prepareBuildCleanup({target:[item], inventory:true}), /Persistent|Exact/);
});
