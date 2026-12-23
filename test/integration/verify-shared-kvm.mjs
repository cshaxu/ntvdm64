import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { ctest } from '../support/cmake.mjs';
import { fixtureOptions, freshEvidence, prepareBuildEnvironments, repo, runOwned } from '../support/fixture-process.mjs';
import { buildUnitTargets, unitProductRoot } from '../support/unit/unit-targets.mjs';
import { reconcileCTest } from '../support/unit/ctest-plan.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';

const { Observer, OutputRoot } = fixtureOptions(['Observer', 'OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
requirePrivateDesktop(Observer, path.join(out, 'environment.txt'));
const targets = ['shared-lib-tests', 'shared-kvm-tests', 'shared-frontend-check'];
const registrations = new Map([
    ['lib.integration/native_midi_output', 'lib'],
    ...['console_broker_display', 'kvm_window_modal', 'kvm_window_retirement', 'kvm_frontend']
        .map(name => ['kvm.integration/' + name, 'kvm'])
]);
const architectures = ['x86', 'x64'];
await prepareBuildEnvironments(architectures);
for (const arch of architectures) {
    const prefix = path.join(out, arch);
    const build = await buildUnitTargets(arch, 'ctest', targets, prefix + '-build');
    assert.equal(build.exit, 0, 'Shared integration build failed: ' + arch);
    const report = prefix + '.observer';
    const receipt = prefix + '.xml';
    const result = await runOwned(Observer, [ctest, path.join(repo, unitProductRoot(arch)), report,
        '-L', '^integration$', '--no-tests=error', '--output-on-failure', '--output-junit', receipt,
        '--observation-timeout-ms', '300000'], {
        env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' },
        stdout: prefix + '.stdout', stderr: prefix + '.stderr', timeout: 320000
    });
    assert.equal(result.exit, 0, 'Isolated CTest failed: ' + arch);
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(lines.includes('result=exited') && lines.includes('exit=0x00000000'), report);
    const cases = reconcileCTest(fs.readFileSync(receipt, 'utf8'), arch, registrations);
    assert(cases.every(row => row.passed), 'Shared integration skipped or failed: ' + arch);
    console.log('PASS shared integration', arch, cases.length);
}
