import { checkReplay } from './case-plan.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, writeJson } from '../fixture-process.mjs';
import { buildUnitGroups, unitCpuProfile } from './unit-targets.mjs';
import { prepareNative } from './verify-native-contracts.mjs';
import { prepareHost } from './verify-host-object-fixtures.mjs';

const start = performance.now();
const { Suite, OutputRoot, CpuPlan } = fixtureOptions(['Suite', 'OutputRoot'], ['CpuPlan']);
assert(['audited-units', 'cpu-units'].includes(Suite));
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const plan = CpuPlan && JSON.parse(fs.readFileSync(CpuPlan, 'utf8'));
const native = prepareNative({Suite, OutputRoot: path.join(output, 'native'), plan});
const host = prepareHost({Suite, OutputRoot: path.join(output, 'host'), plan});
if (plan) checkReplay(plan, [...native.timings.selectedCases, ...host.timings.selectedCases]);
const builds = [];
const preparationMs = Math.round(performance.now() - start);
try {
    await buildUnitGroups([...native.targets, ...host.targets], output, builds);
    // The build is complete. Each runner owns a separate output directory.
    const results = await Promise.allSettled([native.execute(), host.execute()]);
    const failures = results.filter(r => r.status === 'rejected').map(r => r.reason);
    if (failures.length) throw new AggregateError(failures, 'Native or host unit failure');
} finally {
    const combined = key => [...native.timings[key] ?? [], ...host.timings[key] ?? []];
    writeJson(path.join(output, 'timings.json'), {
        cpuProfile: unitCpuProfile(), cpuInputs: host.timings.cpuInputs,
        builds, preparationMs, elapsedMs: Math.round(performance.now() - start),
        cases: combined('cases'), selectedCases: combined('selectedCases'),
        outsideSelection: combined('outsideSelection'), compileOnly: native.timings.compileOnly
    });
}
