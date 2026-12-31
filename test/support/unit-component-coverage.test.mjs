import assert from 'node:assert/strict';
import { test } from 'node:test';
import { productionPaths, unitComponentCoverage } from './unit/unit-component-coverage.mjs';

test('a production owner without staged files still requires a unit witness', async () => {
    const paths = await productionPaths('checkout', async (command, args, options) => {
        assert.equal(command, 'git');
        assert.deepEqual(args, ['ls-files', '-z', '--cached', '--others', '--exclude-standard', '--', 'src/']);
        assert.deepEqual(options, {cwd:'checkout', encoding:'utf8'});
        return {stdout:'src/common/untracked.c\0src/new owner/new file.c\0'};
    });
    assert.deepEqual(unitComponentCoverage(paths, []).uncovered, ['common', 'new owner']);
});

test('component coverage discovers tracked production owners and requires a passing native unit', () => {
    const tracked = ['src/new-component/target.cmake', 'src/common/unit.c',
        'src/common/deeper/source.c', 'src/root.txt', 'test/test-support/unit.test.mjs'];
    const cases = [
        {component: 'common', architecture: 'x64', passed: true},
        {component: 'new-component', architecture: 'x86', passed: false},
        {component: 'new-component', architecture: 'host', passed: true},
        {component: 'test-support', architecture: 'host', lane: 'test-support', passed: true},
        {component: 'test-support', architecture: 'x86', lane: 'native-contracts', passed: true},
        {component: 'tools', architecture: 'host', lane: 'test-tools', passed: true},
        {component: 'new-componet', architecture: 'x86', passed: true}
    ];
    assert.deepEqual(unitComponentCoverage(tracked, cases), {
        coverage: [{name: 'common', kind: 'direct', runs: 1},
            {name: 'new-component', kind: 'direct', runs: 0}],
        uncovered: ['new-component'], unknown: ['new-componet']
    });
    assert.deepEqual(unitComponentCoverage(tracked, [
        {component: 'tools', architecture: 'host', lane: 'test-support', passed: true}
    ]).unknown, ['tools']);
    assert.deepEqual(unitComponentCoverage(tracked, [
        {component: 'test-support', architecture: 'x64', lane: 'test-support', passed: true}
    ]).unknown, ['test-support']);
});

test('package coverage requires its exact provider witness and keeps original guest external', () => {
    const tracked = ['ntvdmd-dll', 'vjoy-dll', 'mvdm-host', 'mvdm-guest']
        .map(name => `src/${name}/source`);
    const providerCase = {lane: 'native-contracts', component: 'mvdm-host', architecture: 'x86',
        profile: 'vjoy-gameport', case: 'vjoy-gameport-test', passed: true};
    const wrongCase = {...providerCase, lane: 'host-objects', suite: 'debugger-segment-notice',
        case: 'debugger-segment-notice-test', architecture: 'x64'};
    const otherOwner = {...wrongCase, component: 'ntvdmd-dll', architecture: 'x86'};
    const cases = [providerCase, wrongCase, otherOwner];
    const result = unitComponentCoverage(tracked, cases);
    assert.deepEqual(result.uncovered, ['ntvdmd-dll']);
    assert.deepEqual(result.unknown, []);
    assert.deepEqual(result.coverage.find(row => row.name === 'mvdm-guest'),
        {name: 'mvdm-guest', kind: 'external-guest', runs: 0});
    cases.push({...wrongCase, architecture: 'x86'});
    assert.deepEqual(unitComponentCoverage(tracked, cases).uncovered, []);
});

test('C-VID templates require the generated worker device fixture', () => {
    const tracked = ['src/mvdm-templates/new/cvidc/frame.tpl', 'src/mvdm-host/softpc.new/base/cvidc/ev_glue.c'];
    const device = {lane: 'native-contracts', component: 'mvdm-host', architecture: 'x86',
        profile: 'ccpu-shared-xp-video', case: 'cvidc-vector-binding-fixture', passed: true};
    const cases = [{...device, case: 'other'}, {...device, passed: false}];
    assert.deepEqual(unitComponentCoverage(tracked, cases).uncovered, ['mvdm-templates']);
    cases.push(device);
    assert.deepEqual(unitComponentCoverage(tracked, cases).uncovered, []);
});
