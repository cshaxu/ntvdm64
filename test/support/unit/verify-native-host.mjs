import { runGatePlan } from '../gate-budget.mjs';
import { checkReplay } from './case-plan.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, ownedTimes, writeJson } from '../fixture-process.mjs';
import { buildUnitGroups, shareCpuUnits } from './unit-targets.mjs';
import { unitCpuProfile } from '../build-targets.mjs';
import { prepareNative } from './verify-native-contracts.mjs';
import { prepareHost } from './verify-host-object-fixtures.mjs';

const start = performance.now();
const { Suite, OutputRoot, CpuPlan } = fixtureOptions(['Suite', 'OutputRoot'], ['CpuPlan']);
assert(['audited-units', 'cpu-units', 'L1', 'L2'].includes(Suite));
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const plan = CpuPlan && JSON.parse(fs.readFileSync(CpuPlan, 'utf8'));
const native = prepareNative({Suite, OutputRoot: path.join(output, 'native'), plan});
const host = prepareHost({Suite, OutputRoot: path.join(output, 'host'), plan});
if (plan) checkReplay(plan, [...native.timings.selectedCases, ...host.timings.selectedCases]);
const builds = [];
const executionMs = {};
let busy = 0;
function account(job, phase) {
    if (job.priority === -1 || phase === 'ready') return;
    busy += (phase === 'start' ? -1 : 1) * (performance.now() - start);
}
const preparationMs = Math.round(performance.now() - start);
try {
    const scheduled = Suite === 'audited-units' && process.send;
    const grants = new Map();
    function workerReady() {
        for (const name of ['host', 'independent', 'replay']) grants.set(name, Promise.withResolvers());
        process.on('message', name => {
            grants.get(name).resolve();
            grants.delete(name);
        });
        process.send([...native.timings.selectedCases, ...host.timings.selectedCases]);
        return () => 4 - grants.size;
    }
    await buildUnitGroups([...native.targets, ...host.targets], output, builds, scheduled ? workerReady : undefined);
    if (Suite === 'cpu-units') shareCpuUnits([native, host]);
    async function run(name, job, schedule) {
        const begin = performance.now();
        await job.execute(undefined, schedule);
        executionMs[name] = Math.round(performance.now() - begin);
    }
    async function runCatalogs(submit) {
        try {
            // Grants can arrive during preparation. Never borrow a slot before its grant.
            for (const grant of grants.values()) submit({priority: -1, run: () => grant.promise});
            const results = await Promise.allSettled([
                run('host', host, submit), run('native', native, submit)
            ]);
            const errors = results.filter(row => row.status === 'rejected').map(row => row.reason);
            if (errors.length) throw new AggregateError(errors, 'Native or host fixture failure');
        } finally {
            // Scoped runs can finish before the outer queue lends any slots.
            for (const grant of grants.values()) grant.resolve();
        }
    }
    if (Suite === 'audited-units' || Suite === 'cpu-units') {
        await runGatePlan([{id: 'native-host', tier: 'L0', group: true, run: runCatalogs}], scheduled ? 4 : 1, account);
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
        slotUsage: busy ? [{occupiedMs: Math.round(busy),
            ...Object.fromEntries(Object.entries(ownedTimes).map(([k,v]) => [k, Math.round(v)]))}] : undefined,
        processes: native.timings.processes + host.timings.processes,
        shared: combined('shared'), cases: combined('cases'), selectedCases: combined('selectedCases'),
        outsideSelection: combined('outsideSelection'), compileOnly: native.timings.compileOnly
    });
}
