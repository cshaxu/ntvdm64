import assert from 'node:assert/strict';
import test from 'node:test';
import fs from 'node:fs';
import path from 'node:path';
import {controlPlan, dispatch, fixturePlan} from '../../tools/audit/gate-plan.mjs';
import {serviceFixtureCases} from './unit/ntsrv-cases.mjs';
import {fixtureReceipt, repo, verifyFixtureReceipt} from './fixture-process.mjs';

const plan = (...gates) => fixturePlan(dispatch(new Set(gates), new Map()));

test('RPC runs each service alias once and prepares all actual peer images', () => {
    const select = (...gates) => controlPlan((...names) => names.some(name => gates.includes(name)));
    assert.deepEqual(select('dos-shell'), {controls:[], needMonitor:false});
    assert.deepEqual(select('native-monitor'), {controls:[], needMonitor:true});
    assert.deepEqual(select('dos-shell','native-worker'), {controls:['native-gui-startup-probe.exe'], needMonitor:true});
    assert.deepEqual(select('win101-ntdos'), {controls:[], needMonitor:false});
    assert.equal(serviceFixtureCases.length, 50);
    assert.equal(new Set(serviceFixtureCases).size, 50);
    for (const name of ['native-command','native-worker'])
        assert.equal(serviceFixtureCases.filter(value => value === name).length, 1);
    assert.deepEqual(select('dos-shell','native-monitor'), select('native-monitor'));
});

test('delivery fixture graphs contain only outstanding consumers and share overlapping targets', () => {
    assert.deepEqual(plan('dos-shell'), {x86: [], x64: ['console-startup-observer', 'audio-output-observer']});
    for (const gates of [['dos-shell'], ['dos-shell', 'win101-ntdos'], ['dos-vdmboot'], ['wow-messages']]) {
        const selected = dispatch(new Set(['unit-tests', ...gates]), new Map());
        assert.deepEqual(fixturePlan(selected), plan(...gates));
        assert.equal(selected.integrationOnly('dos-shell', 'win101-ntdos'), gates.includes('dos-shell'));
        assert(!selected.only(...gates));
    }
    assert.deepEqual(plan(), {x86: [], x64: ['observation-tools']});
    for (const v of ['30', '32'])
        assert.deepEqual(plan('win' + v + '-vdmboot-windowed-editors').x64,
            ['console-startup-observer', 'win31-probe-paths', 'private-mouse-tools']);
    assert.deepEqual(plan('win31-vdmboot-windowed-editors').x64,
        ['console-startup-observer', 'win31-probe-paths', 'audio-output-observer', 'private-mouse-tools']);
    for (const v of ['95', '98', 'me'])
        assert.deepEqual(plan('win' + v + '-vdmboot-windowed-editors').x64,
            ['observation-tools', 'win31-probe-paths', 'audio-output-observer', 'private-mouse-tools']);
    for (const gate of ['wow-forcedos', 'nested-recovery']) {
        const alone = plan(gate);
        assert.deepEqual(plan('dos-shell', gate), {...alone, x64: [...alone.x64, 'audio-output-observer']});
    }
    assert.deepEqual(plan('patch-relocation').x64, ['console-startup-observer', 'private-mouse-tools']);
    assert.deepEqual(plan('win3-vdmboot-modes'),
        {x86: ['win3-modes'], x64: ['console-startup-observer', 'private-mouse-tools']});
    assert.deepEqual(plan('win31-vdmboot-windowed-editors').x86,
        ['win3-pixel', 'drive-ordered-command']);
    assert.deepEqual(plan('win30-vdmboot-windowed-editors', 'win32-vdmboot-windowed-editors').x86, []);
    assert.deepEqual(plan('win3-vdmboot-modes', 'win31-vdmboot-windowed-editors', 'dos-vdmboot'), {
        x86: ['win3-modes', 'drive-ordered-command', 'mixed-batch-cui'],
        x64: ['console-startup-observer', 'worker-window-snapshot', 'win31-probe-paths', 'audio-output-observer',
            'mixed-batch-cui', 'private-mouse-tools']
    });
    assert.deepEqual(plan('wow-ole-descriptors', 'guest-audio', 'dos-shell'),
        {x86: ['win16-shell-probes', 'win16-probes'], x64: ['observation-tools', 'logon-environment', 'audio-output-observer']});
    const early = ['win101-ntdos', 'win203-ntdos'];
    for (const gates of [[early[0]], [early[1]], early])
        assert.deepEqual(plan(...gates), {x86: ['guest-early', 'drive-pe-return'],
            x64: ['console-startup-observer', 'drive-pe-return', 'private-mouse-tools']});
    assert.deepEqual(plan(...early, 'dos-shell'), {x86: plan(...early).x86,
        x64: ['console-startup-observer', 'drive-pe-return', 'audio-output-observer', 'private-mouse-tools']});
    assert.deepEqual(plan(...early, 'win3-vdmboot-modes').x64,
        ['console-startup-observer', 'drive-pe-return', 'private-mouse-tools']);
    assert.deepEqual(plan('dos-shell', 'mixed-batch-hooks'), {x86: [], x64: ['observation-tools', 'audio-output-observer', 'mixed-batch-cui']});
    assert.deepEqual(plan('native-worker'), {x86: ['native-vt-producer', 'native-host-root-probe'],
        x64: ['observation-tools', 'native-vt-producer']});
    assert.deepEqual(plan('dos-vdmboot'), {x86: ['mixed-batch-cui'],
        x64: ['console-startup-observer', 'worker-window-snapshot', 'mixed-batch-cui', 'console-live-snapshot']});
    assert.deepEqual(plan('dos-vdmboot', 'native-worker', 'dos-shell'), {
        x86: ['native-vt-producer', 'native-host-root-probe', 'mixed-batch-cui'],
        x64: ['observation-tools', 'native-vt-producer', 'audio-output-observer', 'mixed-batch-cui', 'console-live-snapshot']});
    assert.deepEqual(plan('wow-frontiers', 'nested-recovery').x86, ['wow-mine-probes', 'wow-multi-dialog']);
    assert.deepEqual(plan('nested-recovery').x86, ['wow-mine-host']);
    assert(!plan('nested-recovery', 'wow-guest-controls').x86.includes('wow-mine-host'));
    assert.deepEqual(plan('wow-guest-controls', 'wow-ole-descriptors', 'mixed-batch-hooks'), {
        x86: ['win16-shell-probes', 'win16-probes', 'guest-api', 'win16-controls', 'win16-discovery', 'wow-generic-normal',
            'wow-generic-mismatch', 'wow-idle-probes', 'wow-mine-probes', 'wow-multi-dialog',
            'wow-sol-gameplay', 'wow-write-lifecycle'],
        x64: ['observation-tools', 'tabstop-reader', 'logon-environment', 'mixed-batch-cui']
    });
    assert.deepEqual(plan('wow-messages', 'wow-dde'), {
        x86: ['win16-message-guest-6', 'win16-message-guest-70', 'win16-message-guest-134',
            'win16-message-31', 'win16-message-38', 'win16-message-262', 'wow-reply-payload',
            'win16-message-518', 'win16-message-1542', 'win16-probes'],
        x64: ['observation-tools', 'logon-environment']
    });
    assert.deepEqual(plan('wow-sol-options').x86, ['wow-sol-options']);
    assert.deepEqual(fixturePlan(dispatch(new Set(['dos-shell']), new Map([['dos-shell', true]]))), plan());
    assert.deepEqual(plan('guest-lfn'), {x86: ['guest-lfn'], x64: ['observation-tools', 'logon-environment']});
    assert.deepEqual(plan('wow-forcedos').x86, ['guest-forcedos']);
    assert.deepEqual(plan('dos-shell', 'guest-audio').x86, ['win16-shell-probes', 'win16-probes']);
    assert.throws(() => fixtureReceipt('x64', 'logon-environment', {exit: 1}));
    assert.equal(fixtureReceipt('x86', 'win31-profile', {exit: 0}), undefined);
});

test('a changed or missing prepared output cannot silently cause a rebuild', () => {
    const prior = {pid: 7, exit: 0, hashes: ['A', 'B']};
    assert.equal(verifyFixtureReceipt('test', prior, prior).pid, 7);
    for (const hashes of [['A'], ['A', 'C'], ['B', 'A']])
        assert.throws(() => verifyFixtureReceipt('test', prior, {hashes}), /Prepared fixture changed/);
});

for (const probe of ['nested-broker-lifecycle']) {
    test(probe + ' resolves the current x64 observer before staging', async t => {
        const args = process.argv, resolve = fs.realpathSync;
        const stop = new Error('observer selected');
        t.after(() => { process.argv = args; });
        const output = path.join(process.env.NTVDM_TEMP, 'current');
        process.argv = [...args.slice(0, 2), '--package-root', output, '--output-root', output];
        t.mock.method(fs, 'realpathSync', (file, ...options) => {
            if (!String(file).endsWith('console-startup-observer.exe')) return resolve(file, ...options);
            assert.equal(file, path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
            throw stop;
        });
        await assert.rejects(import('../integration/verify-' + probe + '.mjs'), error => error === stop);
    });
}
