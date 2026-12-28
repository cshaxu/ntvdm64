import '../integration-desktop.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildRunnerOptions, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { workerCpuPlan, unitCpuProfile, unitProductRoot } from './unit-targets.mjs';

const { Tier, OutputRoot } = fixtureOptions(['Tier', 'OutputRoot']);
assert(['L1', 'L2'].includes(Tier));
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const runner = await buildRunnerOptions(1);
const primary = unitCpuProfile();
const secondary = primary === 'spc486' ? 'spc386' : 'spc486';
async function run(cpu, plan) {
    const output = path.join(root, cpu);
    const args = ['test/support/unit/verify-native-host.mjs', '--suite', Tier, '--output-root', output];
    if (plan) {
        const file = path.join(root, 'cpu-plan.json');
        writeJson(file, plan);
        args.push('--cpu-plan', file);
    }
    const result = await runOwned(process.execPath, [...runner.args, ...args], {
        env: {...process.env, ...runner.env, NTVDM_UNIT_CPU_PROFILE: cpu},
        stdout: output + '.stdout', stderr: output + '.stderr', timeout: 600000 });
    if (result.exit !== 0) {
        const error = fs.readFileSync(output + '.stderr', 'utf8').match(/^(?:\w*Error\b|FAIL\b)[^\r\n]*/m);
        assert.fail('Host integration failed ' + cpu + ' exit=' + result.exit + ' ' +
            (error?.[0].slice(0, 360) ?? output + '.stderr'));
    }
    const report = JSON.parse(fs.readFileSync(path.join(output, 'timings.json'), 'utf8'));
    assert(report.cases.length, 'Empty host integration selection');
    console.log('PASS host integration ' + cpu + ' runs=' + report.cases.length);
    return report.selectedCases;
}

const cases = await run(primary);
if (cases.some(item => item.workerImage)) {
    const manifest = fs.readFileSync(path.join(repo, unitProductRoot('x86'), 'worker/unit-cpu-images.txt'), 'utf8');
    const {plan} = workerCpuPlan(cases, manifest, primary, false);
    if (Object.keys(plan).length) await run(secondary, plan);
}
