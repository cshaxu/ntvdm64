import { bindFields } from '../../tools/build/stage-dos.mjs';
import assert from 'node:assert/strict';
import test from 'node:test';
import fs from 'node:fs';
import path from 'node:path';
import {dispatch, fixturePlan as selectFixtures} from '../../tools/audit/gate-plan.mjs';
import {serviceFixtureCases} from './unit/ntsrv-cases.mjs';
import {fixtureReceipt, repo, verifyFixtureReceipt} from './fixture-process.mjs';

const registry = JSON.parse(fs.readFileSync(new URL('../environment-requirements.json', import.meta.url)));
const fixturePlan = selection => selectFixtures(selection, registry);
const plan = (...gates) => fixturePlan(dispatch(new Set(gates), new Map()));

test('RPC runs each service alias once', () => {
    assert.equal(serviceFixtureCases.length, 50);
    assert.equal(new Set(serviceFixtureCases).size, 50);
    for (const name of ['native-command','native-worker'])
        assert.equal(serviceFixtureCases.filter(value => value === name).length, 1);
});

test('delivery fixture graphs contain only outstanding consumers and share overlapping targets', () => {
    assert.deepEqual(plan('dos-shell'), {x86: [], x64: ['console-startup-observer']});
    for (const gates of [['dos-shell'], ['dos-shell', 'win101-ntdos'], ['dos-vdmboot'], ['win16-desktop']]) {
        const selected = dispatch(new Set(['unit-tests', ...gates]), new Map());
        assert.deepEqual(fixturePlan(selected), plan(...gates));
        assert.equal(selected.integrationOnly('dos-shell', 'win101-ntdos'), gates.includes('dos-shell'));
        assert(!selected.only(...gates));
    }
    assert.deepEqual(plan(), {x86: [], x64: ['observation-tools']});
    for (const v of ['30', '32'])
        assert.deepEqual(plan('win' + v + '-vdmboot-windowed-editors').x64,
            ['console-startup-observer', 'private-mouse-tools']);
    assert.deepEqual(plan('win31-vdmboot-windowed-editors').x64,
        ['console-startup-observer', 'win31-probe-paths', 'private-mouse-tools']);
    for (const v of ['95', '98', 'me'])
        assert.deepEqual(plan('win' + v + '-vdmboot-windowed-editors').x64,
            ['observation-tools', 'private-mouse-tools']);
    assert.deepEqual(plan('patch-relocation').x64, ['console-startup-observer', 'private-mouse-tools']);
    assert.deepEqual(plan('win3-vdmboot-modes'),
        {x86: [], x64: ['console-startup-observer', 'private-mouse-tools']});
    assert.deepEqual(plan('win31-vdmboot-windowed-editors').x86, []);
    assert.deepEqual(plan('win30-vdmboot-windowed-editors', 'win32-vdmboot-windowed-editors').x86, []);
    assert.deepEqual(plan('win3-vdmboot-modes', 'win31-vdmboot-windowed-editors', 'dos-vdmboot'), {
        x86: [],
        x64: ['console-startup-observer', 'win31-probe-paths',
            'private-mouse-tools']
    });
    const early = ['win101-ntdos', 'win203-ntdos'];
    for (const gates of [[early[0]], [early[1]], early])
        assert.deepEqual(plan(...gates), {x86: [],
            x64: ['console-startup-observer', 'private-mouse-tools']});
    assert.deepEqual(plan(...early, 'dos-shell'), {x86: [],
        x64: ['console-startup-observer', 'private-mouse-tools']});
    assert.deepEqual(plan(...early, 'win3-vdmboot-modes').x64,
        ['console-startup-observer', 'private-mouse-tools']);
    const desktop = {x86: ['wow-desktop'], x64: ['observation-tools']};
    assert.deepEqual(plan('win16-desktop'), desktop);
    assert.deepEqual(plan('dos-shell', 'win16-desktop'), {x86: desktop.x86,
        x64: ['observation-tools']});
    assert.deepEqual(plan('dos-vdmboot'), {x86: [],
        x64: ['console-startup-observer']});
    assert.deepEqual(plan('dos-vdmboot', 'win16-desktop', 'dos-shell'), {
        x86: desktop.x86,
        x64: ['observation-tools']});
    assert.deepEqual(fixturePlan(dispatch(new Set(['dos-shell']), new Map([['dos-shell', true]]))), plan());
    assert.throws(() => fixtureReceipt('x64', 'logon-environment', {exit: 1}));
    assert.equal(fixtureReceipt('x86', 'win31-profile', {exit: 0}), undefined);
});

test('a changed or missing prepared output cannot silently cause a rebuild', () => {
    const prior = {pid: 7, exit: 0, hashes: ['A', 'B']};
    assert.equal(verifyFixtureReceipt('test', prior, prior).pid, 7);
    for (const hashes of [['A'], ['A', 'C'], ['B', 'A']])
        assert.throws(() => verifyFixtureReceipt('test', prior, {hashes}), /Prepared fixture changed/);
});

test('nested-broker-lifecycle resolves the current x64 observer before staging', async t => {
    const args = process.argv, resolve = fs.realpathSync;
    const stop = new Error('observer selected');
    t.after(() => { process.argv = args; });
    const output = path.join(process.env.NTVDM_TEMP, 'observer-output');
    process.argv = [...args.slice(0, 2), '--package-root', output, '--output-root', output];
    t.mock.method(fs, 'realpathSync', (file, ...options) => {
        if (!String(file).endsWith('console-startup-observer.exe')) return resolve(file, ...options);
        assert.equal(file, path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
        throw stop;
    });
    await assert.rejects(import('../integration/verify-nested-broker-lifecycle.mjs'), error => error === stop);
});

test('fixed payload inventory is complete and absent from the fixture build graph', async () => {
    const { inputs, imagePath } = await import('../../src/addon/test/catalog.mjs');
    const images = path.join(repo, 'assets/test');
    const files = fs.readdirSync(images, { recursive: true, withFileTypes: true })
        .filter(entry => entry.isFile()).map(entry => path.relative(images,
            path.join(entry.parentPath, entry.name)).split(path.sep).join('/'));
    assert.deepEqual(files.sort(), Object.keys(inputs).map(imagePath).sort());
    for (const [key, [source]] of Object.entries(inputs)) {
        const origin = path.join(repo, 'src/addon/test', key.startsWith('host/') ? 'host' : '', source);
        assert(fs.statSync(origin).isFile(), origin);
    }
    const editor = fs.readFileSync(path.join(repo, 'test/integration/ntvdm64-386/windowed-editors.mjs'), 'utf8');
    assert.doesNotMatch(editor, /build-win(?:31|95)-editor|buildController|buildFixture/);
    for (const v of ['30','31','32','95','98','ME']) assert(Object.hasOwn(inputs, 'VM' + v + '.EXE'));
    const dir = path.join(repo, 'tools/build/fixtures');
    for (const file of fs.readdirSync(dir, {recursive:true}).filter(f => /(?:CMakeLists\.txt|\.cmake)$/.test(f))) {
        const graph = fs.readFileSync(path.join(dir, file), 'utf8').replaceAll('\\','/');
        assert.doesNotMatch(graph, /src\/addon\/test\/|refresh\.mjs/i, file);
    }
});

test('normal fixture consumers reject missing inputs without invoking a build entry', async () => {
    const previous = process.env.NTVDM_TEST_FIXTURES;
    let runner;
    try {
        process.env.NTVDM_TEST_FIXTURES = JSON.stringify({readOnly:true});
        runner = await import('./fixture-process.mjs?absent-input');
    } finally {
        if (previous === undefined) delete process.env.NTVDM_TEST_FIXTURES;
        else process.env.NTVDM_TEST_FIXTURES = previous;
    }
    await assert.rejects(runner.buildFixture(['x86','wow-desktop'], {}), /Missing prepared fixture x86\/wow-desktop/);
    assert.doesNotMatch(runner.prepareSuiteDesktop.toString(), /prepareNativeTools|buildRunnerOptions|buildEnvironment|prepareBuildEnvironments/);
    for (const file of ['tools/audit/Invoke-ProductVerification.mjs', 'test/support/integration-desktop.mjs',
        'test/integration/win16/register.mjs']) {
        const source = fs.readFileSync(path.join(repo, file), 'utf8');
        assert.doesNotMatch(source, /buildRunnerOptions\(|buildEnvironment\(|buildUnitTargets\(|buildFixture\(|build-fixtures\.cmd|BuildFixtureGraph\.cmake/, file);
    }
});

test('Win16 paths fit one unambiguous fixed field', () => {
    const slot = Buffer.alloc(128);
    slot.write('@W31_READY_PATH@');
    const bind = (image, value) => bindFields(image, {W31_READY_PATH: value});
    for (const image of [Buffer.alloc(128), slot.subarray(0,127), Buffer.concat([slot,slot])])
        assert.throws(() => bind(image, 'A'));
    for (const value of ['A'.repeat(128), 'A\0B', '文件']) assert.throws(() => bind(slot, value));
    const next = Buffer.alloc(128, 42);
    next.write('@W31_NEXT@');
    assert.deepEqual(bindFields(next, {W31_NEXT:''}), Buffer.alloc(128));
    assert.deepEqual(bind(slot, 'A'), Buffer.concat([Buffer.from('A'), Buffer.alloc(127)]));
});
