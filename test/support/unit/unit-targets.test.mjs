import assert from 'node:assert/strict';
import test from 'node:test';
import { comparableWorker, graphSession, layoutChecks, workerCpuPlan, verifyCpuCompileProfile } from './unit-targets.mjs';
import { currentUnitGraph, unitCpuProfile, unitProductRoot } from '../build-targets.mjs';

test('link ownership and graph flags belong to exact build inputs and selected rules', () => {
    let reads = 0;
    const input = digest => () => { ++reads; return {digest, source:'flags'}; };
    const proof = {};
    const build = layoutChecks(true, proof, input('v1'));
    build('pic', ['graph'], text => assert.equal(text, 'flags'));
    build('host', ['graph'], text => text);
    assert.equal(reads, 1);
    const run = layoutChecks(false, JSON.parse(JSON.stringify(proof)), assert.fail);
    assert.equal(run('host', ['graph']).result, 'flags');
    run('pic', ['graph'], assert.fail);
    assert.equal(reads, 1);
    assert.throws(() => run('other', ['graph']), /Missing build layout/);
    assert.throws(() => run('host', ['different']), /Missing build layout/);
    const rebuild = layoutChecks(true, proof, input('v2'));
    assert.deepEqual(rebuild('pic', ['graph'], () => {}).digests, ['v2']);
});

test('CPU default is SPC486; explicit SPC386 keeps a separate worker tree', () => {
    const previous = process.env.NTVDM_UNIT_CPU_PROFILE;
    try {
        delete process.env.NTVDM_UNIT_CPU_PROFILE;
        assert.equal(unitCpuProfile(), 'spc486');
        const standard = unitProductRoot('x86');
        process.env.NTVDM_UNIT_CPU_PROFILE = 'spc386';
        assert.notEqual(unitProductRoot('x86'), standard);
        assert.equal(unitProductRoot('x64'), 'build/.ninja/msvc-x64-release');
        process.env.NTVDM_UNIT_CPU_PROFILE = 'invalid';
        assert.throws(() => unitCpuProfile(), /Expected unit CPU profile/);
    } finally {
        if (previous === undefined) delete process.env.NTVDM_UNIT_CPU_PROFILE;
        else process.env.NTVDM_UNIT_CPU_PROFILE = previous;
    }
});

test('Graph readers share one sample and check changed and unchanged identities at release', () => {
    let stamp = 1, value = 'ab', reads = 0;
    const graphs = graphSession(() => [stamp], () => { ++reads; return Buffer.from(value); });
    const file = 'build.ninja';
    const first = graphs.view(file);
    assert.equal(first.source, value);
    assert.equal(graphs.view(file), first);
    assert.equal(reads, 1);
    ++stamp;
    value = 'ba';
    assert.throws(() => graphs.view(file), /Changed build graph/);
    value = 'ab';
    assert.equal(graphs.view(file).digest, first.digest);
    value = 'ba';
    assert.throws(() => graphs.finish(), /Changed build graph/);
});

test('CPU receipts reject stale opposite-profile objects and missing original CPU rules', () => {
    const rule = flags => 'build path/c_main.c.obj: C_COMPILER original/c_main.c\n  FLAGS = ' + flags + '\n';
    const base = '/O2 /DSPC386';
    assert.equal(verifyCpuCompileProfile(rule(base), 'spc386'), base);
    assert.equal(verifyCpuCompileProfile(rule(base + ' /DSPC486'), 'spc486'), base + ' /DSPC486');
    assert.throws(() => verifyCpuCompileProfile(rule(base), 'spc486'), /Wrong actual/);
    assert.throws(() => verifyCpuCompileProfile(rule(base + ' /DSPC486'), 'spc386'), /Wrong actual/);
    assert.throws(() => verifyCpuCompileProfile(rule('/DSPC486'), 'spc486'), /Missing base/);
    assert.throws(() => verifyCpuCompileProfile('', 'spc486'), /Missing original/);
});

test('CPU replay follows x86 worker input changes and preserves fixed NPX variants once', () => {
    // Link and debug timestamps may vary. A changed input byte or a
    // distinct debug timestamp must keep the second execution.
    const image = time => {
        const bytes = Buffer.alloc(512);
        bytes.writeUInt16LE(0x5a4d);
        bytes.writeUInt32LE(64, 60);
        bytes.writeUInt32LE(0x4550, 64);
        bytes.writeUInt16LE(0x14c, 68);
        bytes.writeUInt16LE(1, 70);
        bytes.writeUInt32LE(time, 72);
        bytes.writeUInt16LE(224, 84);
        bytes.writeUInt16LE(0x10b, 88);
        bytes.writeUInt32LE(16, 180);
        bytes.writeUInt32LE(4096, 232);
        bytes.writeUInt32LE(28, 236);
        bytes.writeUInt32LE(4096, 324);
        bytes.writeUInt32LE(128, 328);
        bytes.writeUInt32LE(384, 332);
        bytes.writeUInt32LE(time, 388);
        return bytes;
    };
    assert.deepEqual(comparableWorker(image(1)), comparableWorker(image(2)));
    for (const offset of [388, 511]) {
        const other = image(2);
        other[offset]++;
        assert(!comparableWorker(image(1)).equals(comparableWorker(other)));
    }
    const manifest = 'fixed.exe=0\nchanged.exe=1\nccpu-spc486.exe=1\n';
    const row = (workerImage, label, architecture = 'x86') =>
        ({profile: 'mixed', workerImage, case: label, architecture});
    const selected = [row('fixed', 'first'), row('changed', 'second'), row('changed', 'third'),
        row('changed', 'fourth', 'x64'), row(undefined, 'fixture'), row('ccpu-spc486', 'cpu')];
    const plan = {mixed: ['second', 'third']};
    assert.deepEqual(workerCpuPlan(selected, manifest, 'spc486', true), {
        plan, profiles: ['shared', 'spc486', 'spc486', 'shared', 'shared', 'spc486']
    });
    assert.deepEqual(workerCpuPlan(selected.slice(0, -1), manifest, 'spc386', true), {
        plan: {...plan, 'ccpu-spc486': ['ccpu-spc486']},
        profiles: ['shared', 'spc386', 'spc386', 'shared', 'shared']
    });
    assert.deepEqual(workerCpuPlan([], manifest, 'spc386', false), {plan: {}, profiles: []});
    assert.throws(() => workerCpuPlan(selected, '', 'spc486', true), /Unclassified/);
});

test('warm unit graphs require the pinned CMake, ccache and matching parent CPU', () => {
    const cache = ['CMAKE_CACHE_MAJOR_VERSION:INTERNAL=4', 'CMAKE_CACHE_MINOR_VERSION:INTERNAL=4',
        'CMAKE_CACHE_PATCH_VERSION:INTERNAL=1', 'NTVDM_USE_CCACHE:UNINITIALIZED=ON'].join('\r\n');
    const parent = 'SPC486:BOOL=ON\r\n';
    assert(currentUnitGraph(cache, parent, 'spc486'));
    assert(currentUnitGraph(cache, 'SPC486:BOOL=OFF', 'spc386'));
    assert(currentUnitGraph(cache));
    assert(!currentUnitGraph(cache, parent, 'spc386'));
    assert(!currentUnitGraph(cache, '', 'spc486'));
    for (const stale of ['', cache.replace('=1', '=10'), cache.replace('=ON', '=OFF'),
        cache.replace('MINOR', 'OTHER')]) assert(!currentUnitGraph(stale));
});
