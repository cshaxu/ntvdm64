import assert from 'node:assert/strict';
import test from 'node:test';
import {currentUnitGraph, otherCpuCases, unitCpuProfile, unitProductRoot, verifyCpuCompileProfile} from './unit-targets.mjs';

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
    const manifest = 'fixed.exe=0\nchanged.exe=1\nccpu-spc486.exe=1\n';
    const row = (workerImage, label, architecture = 'x86') =>
        ({profile: 'mixed', workerImage, case: label, architecture});
    const selected = [row('fixed', 'first'), row('changed', 'second'), row('changed', 'third'),
        row('changed', 'fourth', 'x64'), row(undefined, 'fixture'), row('ccpu-spc486', 'cpu')];
    const plan = {mixed: ['second', 'third']};
    assert.deepEqual(otherCpuCases(selected, manifest, 'spc386', true), plan);
    assert.deepEqual(otherCpuCases(selected, manifest, 'spc486', true),
        {...plan, 'ccpu-spc486': ['ccpu-spc486']});
    assert.deepEqual(otherCpuCases([], manifest, 'spc486', false), {});
    assert.throws(() => otherCpuCases(selected, '', 'spc386', true), /Unclassified/);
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
