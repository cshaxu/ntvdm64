import { checkedPath, workRoot } from '../output-path.mjs';
import { runGatePlan } from '../gate-budget.mjs';
import { checkReplay } from './case-plan.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, writeJson } from '../fixture-process.mjs';
import { buildTestInputs, buildUnitGroups, layoutDomain, verifyLayouts } from './unit-targets.mjs';
import { invalidateProof } from '../proof.mjs';
import { unitCpuProfile } from '../build-targets.mjs';
import { prepareNative } from './verify-native-contracts.mjs';
import { prepareHost } from './verify-host-object-fixtures.mjs';

// Both catalogs submit their real batches directly to the checkpoint.
// The alternate CPU is a separate module environment with one leased slot.
export async function prepareNativeUnits({output, plan, include}) {
    const start = performance.now();
    const cpuProfile = unitCpuProfile();
    const cwd = buildTestInputs ? undefined : workRoot;
    if (cwd) {
        checkedPath(output, {buildOnly:true});
        assert(!fs.existsSync(output), 'Expected a fresh L0 workspace');
    } else invalidateProof(layoutDomain(cpuProfile));

    const native = prepareNative({OutputRoot: path.join(output, 'native'), plan, cwd, include});
    const host = prepareHost({plan, cwd, include});
    const combined = key => [...native.timings[key] ?? [], ...host.timings[key] ?? []];
    const selectedCases = combined('selectedCases');
    if (plan) checkReplay(plan, selectedCases);
    const builds = [];
    function failure(error) {
        if (cwd) checkedPath(output, {buildOnly:true, mkdir:true});
        writeJson(path.join(output, 'failure.json'), {native:native.timings, host:host.timings});
        throw error;
    }
    try {
        if (buildTestInputs) {
            await buildUnitGroups([...native.targets, ...host.targets], output, builds);
            await native.verifyBuild();
            host.verifyBuild();
        }
        verifyLayouts(cpuProfile, Boolean(plan), host, native);
    } catch (error) { failure(error); }
    const preparationMs = Math.round(performance.now() - start);
    async function execute(submit) {
        let count = 0, occupied = 0;
        const byCatalog = {};
        async function run(name, job) {
            const begin = performance.now();
            await job.execute(({run, ...lease}) => submit({...lease, id:'native-' + name + '-' + count++, async run() {
                const at = performance.now();
                try { return await run(); }
                finally { occupied += performance.now() - at; }
            }}));
            byCatalog[name] = Math.round(performance.now() - begin);
        }
        const results = await Promise.allSettled([run('host', host), run('contracts', native)]);
        const errors = results.filter(row => row.status === 'rejected').map(row => row.reason);
        if (errors.length) failure(errors.length === 1 ? errors[0] : new AggregateError(errors));
        return {
            cpuProfile, cpuInputs:host.timings.cpuInputs, builds, preparationMs,
            elapsedMs:Math.round(performance.now() - start), byCatalog,
            rejections:native.timings.rejections, slotUsage:[{occupiedMs:Math.round(occupied)}],
            processes:native.timings.processes + host.timings.processes,
            shared:combined('shared'), cases:combined('cases'),
            compileOnly:native.timings.compileOnly
        };
    }
    return {selectedCases, execute};
}

if (import.meta.main) {
    const {Suite, OutputRoot} = fixtureOptions(['Suite', 'OutputRoot'], []);
    assert.equal(process.env.NTVDM_UNIT_REPORT, 'stdout', 'Use the isolated L0 runner');
    assert(Suite === 'cpu-units' || buildTestInputs && Suite === 'audited-units');
    const plan = Suite === 'cpu-units' && JSON.parse(process.env.NTVDM_CPU_PLAN);
    const output = buildTestInputs ? freshEvidence('OutputRoot', ['--output-root', OutputRoot]) : OutputRoot;
    const units = await prepareNativeUnits({output, plan});
    let report;
    if (!buildTestInputs) await runGatePlan([{id:'cpu-replay', tier:'L0', group:true,
        async run(submit) { report = await units.execute(submit); }
    }], 1);
    console.log(JSON.stringify(report ?? {selectedCases:units.selectedCases}));
}
