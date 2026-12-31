import { checkedPath, current } from '../output-path.mjs';
import { runGatePlan } from '../gate-budget.mjs';
import { nativeGrants, checkReplay } from './case-plan.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, ownedTimes, runnerTrace, writeJson } from '../fixture-process.mjs';
import { buildTestInputs, buildUnitGroups, graphs, verifyLayouts, shareCpuUnits } from './unit-targets.mjs';
import { unitCpuProfile } from '../build-targets.mjs';
import { prepareNative } from './verify-native-contracts.mjs';
import { prepareHost } from './verify-host-object-fixtures.mjs';

const start = performance.now();
const { Suite, OutputRoot } = fixtureOptions(['Suite', 'OutputRoot'], []);
assert(['audited-units', 'cpu-units'].includes(Suite));
assert.equal(process.env.NTVDM_UNIT_REPORT, 'stdout', 'Use the isolated L0 runner');
const plan = Suite === 'cpu-units' && JSON.parse(process.env.NTVDM_CPU_PLAN);
const output = !buildTestInputs ? checkedPath(OutputRoot, {buildOnly:true})
    : freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const cwd = !buildTestInputs ? current : undefined;
if (cwd) assert(!fs.existsSync(output), 'Expected a fresh L0 workspace');
const native = prepareNative({OutputRoot: path.join(output, 'native'), plan, cwd});
const host = prepareHost({plan, cwd});
const selectedCases = [...native.timings.selectedCases, ...host.timings.selectedCases];
if (plan) checkReplay(plan, selectedCases);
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
        for (const name of nativeGrants) grants.set(name, Promise.withResolvers());
        process.on('message', name => {
            grants.get(name).resolve();
            grants.delete(name);
        });
        process.send(selectedCases);
        return () => 1 + nativeGrants.length - grants.size;
    }
    if (!buildTestInputs) {
        if (scheduled) workerReady();
        return;
    }
    await buildUnitGroups([...native.targets, ...host.targets], output, builds, scheduled ? workerReady : undefined);
}

async function execute() {
    if (Suite === 'cpu-units') shareCpuUnits([native, host]);
    async function run(name, job, schedule) {
        const begin = performance.now();
        await job.execute(schedule);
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
    await runGatePlan([{id: 'native-host', tier: 'L0', group: true, run: runCatalogs}], scheduled ? 1 + nativeGrants.length : 1, account);
}

let passed = false;
try {
    await build();
    if (buildTestInputs) {
        await native.verifyBuild();
        host.verifyBuild();
    }
    verifyLayouts(unitCpuProfile(), host, native);
    if (!buildTestInputs) {
        await execute();
        graphs.finish();
    }
    passed = true;
} finally {
    if (Suite === 'audited-units' && process.connected) process.disconnect();
    const combined = key => [...native.timings[key] ?? [], ...host.timings[key] ?? []];
    const report = {
        trace: runnerTrace(), cpuProfile: unitCpuProfile(), cpuInputs: host.timings.cpuInputs,
        builds, preparationMs, elapsedMs: Math.round(performance.now() - start),
        byCatalog: executionMs, rejections: native.timings.rejections,
        slotUsage: busy ? [{occupiedMs: Math.round(busy),
            ...ownedTimes}] : undefined,
        processes: native.timings.processes + host.timings.processes,
        shared: combined('shared'), cases: combined('cases'), selectedCases,
        compileOnly: native.timings.compileOnly
    };
    if (passed) process.stdout.write(JSON.stringify(report) + '\n');
    else {
        if (cwd) checkedPath(output, {buildOnly:true, mkdir:true});
        writeJson(path.join(output, 'timings.json'), report);
        writeJson(path.join(output, 'failure.json'), {native: native.timings, host: host.timings});
    }
}
