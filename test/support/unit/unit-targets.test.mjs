import assert from 'node:assert/strict';
import test from 'node:test';
import {unitCpuProfile, unitProductRoot, verifyCpuCompileProfile} from './unit-targets.mjs';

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
