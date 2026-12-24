import assert from 'node:assert/strict';
import test from 'node:test';
import fs from 'node:fs';
import path from 'node:path';
import {fixturePlan} from '../../tools/audit/gate-plan.mjs';
import {fixtureReceipt, repo, verifyFixtureReceipt} from './fixture-process.mjs';

const plan = (...gates) => fixturePlan((...names) => names.some(name => gates.includes(name)), false);

test('delivery fixture graphs contain only outstanding consumers and share overlapping targets', () => {
    assert.deepEqual(plan('keyb-tsr-exit'), {x86: ['guest-video-int10'], x64: ['observation-tools', 'logon-environment']});
    assert.deepEqual(plan(), {x86: [], x64: ['observation-tools']});
    assert.deepEqual(plan('win95-midi').x64, ['observation-tools', 'audio-output-observer']);
    assert.deepEqual(plan('wow-ole-descriptors', 'guest-audio', 'win95-desktop-audio', 'ntvdmd-live'),
        {x86: ['win16-shell-probes'], x64: ['observation-tools', 'logon-environment', 'audio-output-observer']});
    assert.deepEqual(plan('wow-guest-controls', 'mixed-batch-hooks').x86, ['guest-api', 'mixed-batch-cui']);
    assert.deepEqual(fixturePlan(() => false, true).x86, ['guest-command']);
    assert.deepEqual(plan('guest-lfn').x64, ['observation-tools', 'logon-environment']);
    assert.throws(() => fixtureReceipt('x64', 'logon-environment', {exit: 1}));
    assert.equal(fixtureReceipt('x86', 'win31-profile', {exit: 0}), undefined);
});

test('a changed or missing prepared output cannot silently cause a rebuild', () => {
    const prior = {pid: 7, exit: 0, hashes: ['A', 'B']};
    assert.equal(verifyFixtureReceipt('test', prior, prior).pid, 7);
    for (const hashes of [['A'], ['A', 'C'], ['B', 'A']])
        assert.throws(() => verifyFixtureReceipt('test', prior, {hashes}), /Prepared fixture changed/);
});

for (const probe of ['dos-native-loss', 'nested-broker-lifecycle']) {
    test(probe + ' resolves the current x64 observer before staging', async t => {
        const args = process.argv, resolve = fs.realpathSync;
        const stop = new Error('observer selected');
        t.after(() => { process.argv = args; });
        const output = path.join(repo, 'build/current');
        process.argv = [...args.slice(0, 2), '--package-root', output, '--output-root', output];
        t.mock.method(fs, 'realpathSync', (file, ...options) => {
            if (!String(file).endsWith('console-startup-observer.exe')) return resolve(file, ...options);
            assert.equal(file, path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
            throw stop;
        });
        await assert.rejects(import('../integration/verify-' + probe + '.mjs'), error => error === stop);
    });
}
