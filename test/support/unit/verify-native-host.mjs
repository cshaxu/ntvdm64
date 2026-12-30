import { checkedPath } from '../output-path.mjs';
import { runGatePlan } from '../gate-budget.mjs';
import { checkReplay } from './case-plan.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, ownedTimes, writeJson } from '../fixture-process.mjs';
import { buildTestInputs, buildUnitGroups, shareCpuUnits } from './unit-targets.mjs';
import { unitCpuProfile } from '../build-targets.mjs';
import { prepareNative } from './verify-native-contracts.mjs';
import { prepareHost } from './verify-host-object-fixtures.mjs';

const start = performance.now();
const { Suite, OutputRoot, CpuPlan } = fixtureOptions(['Suite', 'OutputRoot'], ['CpuPlan']);
assert(['audited-units', 'cpu-units', 'L1', 'L2'].includes(Suite));
const unit = ['audited-units', 'cpu-units'].includes(Suite);
const memory = process.env.NTVDM_UNIT_REPORT === 'stdout' && unit;
const plan = CpuPlan ? JSON.parse(fs.readFileSync(CpuPlan, 'utf8'))
    : Suite === 'cpu-units' && JSON.parse(process.env.NTVDM_CPU_PLAN);
const output = memory && !buildTestInputs ? checkedPath(OutputRoot, {buildOnly:true})
    : freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const cwd = memory && !buildTestInputs ? path.dirname(path.dirname(output)) : undefined;
if (cwd) assert(!fs.existsSync(output), 'Expected a fresh L0 workspace');
const native = prepareNative({Suite, OutputRoot: path.join(output, 'native'), plan, memory, cwd});
const host = prepareHost({Suite, OutputRoot: path.join(output, 'host'), plan, memory, cwd});
if (plan) checkReplay(plan, [...native.timings.selectedCases, ...host.timings.selectedCases]);
const builds = [];
const executionMs = {};
let busy = 0;
function account(job, phase) {
    if (job.priority === -1 || phase === 'ready') return;
    busy += (phase === 'start' ? -1 : 1) * (performance.now() - start);
}
const preparationMs = Math.round(performance.now() - start);
const scheduled = Suite === 'audited-units' && process.send;
const grants = new Map();
async function build() {
    function workerReady() {
        for (const name of ['host', 'independent', 'replay']) grants.set(name, Promise.withResolvers());
        process.on('message', name => {
            grants.get(name).resolve();
            grants.delete(name);
        });
        process.send([...native.timings.selectedCases, ...host.timings.selectedCases]);
        return () => 4 - grants.size;
    }
    if (unit && !buildTestInputs) {
        if (scheduled) workerReady();
        return;
    }
    await buildUnitGroups([...native.targets, ...host.targets], output, builds, scheduled ? workerReady : undefined);
}

async function execute() {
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
    if (unit) {
        await runGatePlan([{id: 'native-host', tier: 'L0', group: true, run: runCatalogs}], scheduled ? 4 : 1, account);
    } else {
        await run('native', native);
        await run('host', host);
    }
}

let passed = false;
try {
    await build();
    if (unit && buildTestInputs) await native.verifyBuild();
    else await execute();
    passed = true;
} finally {
    if (Suite === 'audited-units' && process.connected) process.disconnect();
    const combined = key => [...native.timings[key] ?? [], ...host.timings[key] ?? []];
    const report = {
        cpuProfile: unitCpuProfile(), cpuInputs: host.timings.cpuInputs,
        builds, preparationMs, elapsedMs: Math.round(performance.now() - start),
        byCatalog: executionMs, rejections: native.timings.rejections,
        slotUsage: busy ? [{occupiedMs: Math.round(busy),
            ...Object.fromEntries(Object.entries(ownedTimes).map(([k,v]) => [k, Math.round(v)]))}] : undefined,
        processes: native.timings.processes + host.timings.processes,
        shared: combined('shared'), cases: combined('cases'), selectedCases: combined('selectedCases'),
        outsideSelection: combined('outsideSelection'), compileOnly: native.timings.compileOnly
    };
    if (passed && memory) process.stdout.write(JSON.stringify(report) + '\n');
    else {
        if (cwd) checkedPath(output, {buildOnly:true, mkdir:true});
        writeJson(path.join(output, 'timings.json'), report);
        if (memory) writeJson(path.join(output, 'failure.json'), {native: native.timings, host: host.timings});
    }
}
