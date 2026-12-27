import { limitGates } from '../gate-budget.mjs';
import { checkReplay } from './case-plan.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, writeJson } from '../fixture-process.mjs';
import { buildUnitGroups, shareCpuUnits, unitCpuProfile } from './unit-targets.mjs';
import { prepareNative } from './verify-native-contracts.mjs';
import { prepareHost } from './verify-host-object-fixtures.mjs';

const start = performance.now();
const { Suite, OutputRoot, CpuPlan } = fixtureOptions(['Suite', 'OutputRoot'], ['CpuPlan']);
assert(['audited-units', 'cpu-units', 'host-integration'].includes(Suite));
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const plan = CpuPlan && JSON.parse(fs.readFileSync(CpuPlan, 'utf8'));
const native = prepareNative({Suite, OutputRoot: path.join(output, 'native'), plan});
const host = prepareHost({Suite, OutputRoot: path.join(output, 'host'), plan});
if (plan) checkReplay(plan, [...native.timings.selectedCases, ...host.timings.selectedCases]);
const builds = [];
const executionMs = {};
const preparationMs = Math.round(performance.now() - start);
try {
    await buildUnitGroups([...native.targets, ...host.targets], output, builds);
    if (Suite === 'cpu-units') shareCpuUnits([native, host]);
    const scheduled = Suite === 'audited-units' && process.send;
    const schedule = scheduled ? limitGates(task => task(), 4) : undefined;
    if (scheduled) {
        const grants = new Map();
        // Hold the three additional slots until the parent has retired
        // the previous user, including the alternate CPU's entire build.
        for (const name of ['host', 'independent', 'replay']) {
            const grant = Promise.withResolvers();
            grants.set(name, grant);
            schedule(() => grant.promise);
        }
        process.on('message', name => grants.get(name).resolve());
        process.send([...native.timings.selectedCases, ...host.timings.selectedCases]);
    }
    async function run(name, job) {
        const begin = performance.now();
        await job.execute(undefined, schedule);
        executionMs[name] = Math.round(performance.now() - begin);
    }
    if (Suite === 'audited-units') {
        const results = await Promise.allSettled([
            run('host', host), run('native', native)
        ]);
        const errors = results.filter(row => row.status === 'rejected').map(row => row.reason);
        if (errors.length) throw new AggregateError(errors, 'Native or host fixture failure');
    } else {
        await run('native', native);
        await run('host', host);
    }
} finally {
    if (Suite === 'audited-units' && process.connected) process.disconnect();
    const combined = key => [...native.timings[key] ?? [], ...host.timings[key] ?? []];
    writeJson(path.join(output, 'timings.json'), {
        cpuProfile: unitCpuProfile(), cpuInputs: host.timings.cpuInputs,
        builds, preparationMs, elapsedMs: Math.round(performance.now() - start),
        byCatalog: executionMs, rejections: native.timings.rejections,
        processes: native.timings.processes + host.timings.processes,
        shared: combined('shared'), cases: combined('cases'), selectedCases: combined('selectedCases'),
        outsideSelection: combined('outsideSelection'), compileOnly: native.timings.compileOnly
    });
}
