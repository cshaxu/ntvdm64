import { ctestPlan, publishedCTestPlan, prepareCTestDirectories, reconcileCTest, reuseSourceProof, shareSourceChecks,
    sourceProofInputs, sourceTrees } from './ctest-plan.mjs';
import { moduleBatchArgs, moduleBatchReceipts, moduleWatchdog } from './module-batch.mjs';
import { loadProof, buildProofKey, publishedProof, saveProof, invalidateProof } from '../proof.mjs';
import { includesOwner, scope, unitLayer } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { current, fixtureOptions, prepareBuildEnvironments, repo, runOwned, runnerTrace, writeJson } from '../fixture-process.mjs';
import { buildUnitTargets, unitProductRoot } from '../build-targets.mjs';
import { readCTest, verifyCTestCommand } from './ctest-registration.mjs';
import { checkedPath } from '../output-path.mjs';
import { gateSlots, runGatePlan } from '../gate-budget.mjs';
import { cmake } from '../cmake.mjs';

const architectures = ['x86', 'x64'];

function componentTimings(cases) {
    const groups = new Map();
    for (const {component, architecture, elapsedMs, passed} of cases) {
        const key = component + '/' + architecture;
        if (!groups.has(key)) groups.set(key, {component, architecture, runs: 0, passed: 0, aggregateCaseMs: 0});
        const group = groups.get(key);
        ++group.runs;
        if (passed) ++group.passed;
        group.aggregateCaseMs += elapsedMs;
    }
    return [...groups.values()];
}

function testFault(name, command) {
    const contract = name.replaceAll('_', ' ');
    const count = command.find(arg => arg.startsWith('-DFAULT_COUNT='));
    if (count) return contract + ': normal completion or injected lifetime failure (' + count.split('=')[1] + ' sites)';
    if (command.at(-2) === '-P') {
        if (/selftest|forbidden|component-dag-.*include|test-registration/.test(name))
            return contract + ': invalid fixture accepted or required rejection diagnostic lost';
        return contract + ': source membership, layout or dependency policy violation';
    }
    return contract + ': native assertion failure, timeout or abnormal exit';
}
// Both graphs are independent. Keep one Ninja job per reserved slot and
// drain both children before reporting a failure. Source sharing needs x86 first.
async function eachArchitecture(jobs, task) {
    if (jobs === 1) {
        const rows = [];
        for (const arch of architectures) rows.push(await task(arch));
        return rows;
    }
    const results = await Promise.allSettled(architectures.map(task));
    const errors = results.filter(row => row.status === 'rejected').map(row => row.reason);
    if (errors.length) throw new AggregateError(errors, 'CTest ' + task.name + ' failed');
    return results.map(row => row.value);
}
async function buildFixtures(state) {
    const {jobs, output, phases, started} = state;
    fs.mkdirSync(output, {recursive: true});
    await prepareBuildEnvironments(architectures, Math.min(architectures.length, jobs));
    state.preparationMs = Math.round(performance.now() - started);
    const buildStart = performance.now();
    const targets = [scope === 'all' ? 'unit-test-binaries' : 'unit-test-from-' + scope];
    if (includesOwner('lib-win32')) targets.push('lib-win32-matrix');
    await eachArchitecture(jobs, async function build(architecture) {
        const begin = performance.now();
        const result = await buildUnitTargets(architecture, 'ctest', targets,
            path.join(output, architecture + '-build'), false, 1);
        phases.push({architecture, phase: 'build', elapsedMs: Math.round(performance.now() - begin), ...result});
        assert.equal(result.exit, 0, 'CTest fixture build failed: ' + architecture);
    });
    state.buildMs = Math.round(performance.now() - buildStart);
}

function discover({output, phases}, architecture) {
    const begin = performance.now();
    const tree = path.join(output, architecture + '-ctest');
    const cache = path.join(repo, unitProductRoot(architecture));
    const plan = ctestPlan(readCTest(cache, tree), includesOwner);
    for (const test of plan.tests) verifyCTestCommand(test.command, cache, cmake);
    phases.push({architecture, phase: 'discover', elapsedMs: Math.round(performance.now() - begin), exit: 0});
    return {tree, cache, architecture, ...plan};
}

// Group equal launch contracts per architecture. Bound the command by the
// Windows UTF-16 length limit, reserving space for the runner and quoting.
function batches(selected, registrations) {
    const jobs = [], pending = new Map();
    for (const test of selected) {
        const {module, props, slots} = test;
        if (!module || slots !== 1 || props.RUN_SERIAL) {
            jobs.push([test]);
            continue;
        }
        // Labels identify owners, not process state. Preserve layer order,
        // per-case ownership and the environment. Each unload starts the next timeout.
        const owner = registrations.get(test.name);
        const layer = unitLayer(owner);
        const key = JSON.stringify([layer, props.ENVIRONMENT, props.COST]);
        const width = module.length + 8 + test.command.reduce((n, arg) => n + 3 + 2 * arg.length, 0);
        let batch = pending.get(key);
        if (!batch || batch.width + width > 32000) {
            batch = {width: 0, cases: []};
            jobs.push(batch.cases);
            pending.set(key, batch);
        }
        batch.width += width;
        batch.cases.push(test);
    }
    return jobs;
}

async function execute(state, {architecture, tree, tests, cache}, registrations, submit, suffix = '') {
    if (!registrations.size) return;
    const begin = performance.now();
    const {jobs, buildOnly, cases, phases, slotUsage, signal} = state;
    let serialRuns = 0, multiSlotRuns = 0, occupiedMs = 0;
    const selected = tests.filter(test => registrations.has(test.name)).map(test => {
        const props = Object.fromEntries(test.properties.map(p => [p.name, p.value]));
        const slots = props.RUN_SERIAL ? jobs : Math.min(jobs, props.PROCESSORS ?? 1);
        if (props.RUN_SERIAL) ++serialRuns;
        else if (slots > 1) ++multiSlotRuns;
        return {...test, props, slots, timeout: (props.TIMEOUT ?? 600) * 1000};
    });
    selected.sort((a, b) => (b.props.COST ?? 0) - (a.props.COST ?? 0));
    const queue = batches(selected, registrations);
    async function run(batch) {
        const {command, props, slots} = batch[0];
        for (const test of batch) {
            if (buildOnly) prepareCTestDirectories(tree, test);
            else assert(!test.props.WORKING_DIRECTORY && !test.folders.length, 'L0 CTest requested scratch: ' + test.name);
        }
        const [file, ...args] = batch.length === 1 ? command : [path.join(cache, 'ctest-batch.exe'),
            ...moduleBatchArgs(batch)];
        const cwd = props.WORKING_DIRECTORY ?? current;
        const env = {...process.env, LIB_TEST_CONFIGURED_ROOT:'', CMAKE_BUILD_PARALLEL_LEVEL:String(jobs), CMAKE_GENERATOR: 'Ninja', TEMP: cwd, TMP: cwd, TMPDIR: cwd};
        for (const entry of props.ENVIRONMENT ?? []) {
            const split = entry.indexOf('=');
            assert(split > 0, 'Invalid CTest environment: ' + entry);
            env[entry.slice(0, split)] = entry.slice(split + 1);
        }
        const capture = {};
        const start = performance.now();
        const rows = batch.map(({name}) => ({architecture, component: registrations.get(name), name, passed:false, elapsedMs:0}));
        const watchdog = batch.length > 1 ? moduleWatchdog(batch, batch[0].timeout) : null;
        let pid, index = 0, exit, failure;
        try {
            const result = await runOwned(file, args, {cwd, env, capture, signal, timeout: batch[0].timeout, progress: watchdog?.progress,
                onSpawn: id => { pid = id; }});
            exit = result.exit;
            if (batch.length > 1) {
                moduleBatchReceipts(capture.stdout, batch, (i, ms) => {
                    rows[i].elapsedMs = ms;
                    rows[i].passed = true;
                    index = i + 1;
                });
            }
            assert.equal(exit, 0, 'CTest program failed');
            if (rows.length === 1) rows[0].passed = true;
        } catch (error) {
            const row = rows[Math.min(exit === undefined && watchdog ? watchdog.completed : index, rows.length - 1)];
            failure = error.message;
            Object.assign(row, {passed:false, error:failure, pid, exit, cwd, ...capture});
            process.stderr.write([architecture, row.name, failure, exit, capture.stdout, capture.stderr].join('\n') + '\n');
        }
        const elapsedMs = Math.round(performance.now() - start);
        if (rows.length === 1) rows[0].elapsedMs = elapsedMs;
        occupiedMs += elapsedMs * slots;
        return rows;
    }
    const results = await Promise.allSettled(queue.map(batch => submit({
        slots: batch[0].slots,
        priority: unitLayer(registrations.get(batch[0].name)),
        run: () => run(batch)
    })));
    const receipts = results.filter(r => r.status === 'fulfilled').flatMap(r => r.value);
    cases.push(...receipts);
    const elapsedMs = Math.round(performance.now() - begin);
    const errors = results.filter(r => r.status === 'rejected').map(r => r.reason);
    const failed = errors.length || receipts.some(row => !row.passed);
    phases.push({architecture, phase: 'test' + suffix, elapsedMs, exit: failed ? 1 : 0});
    slotUsage.push({architecture, jobs, launches: queue.length, serialRuns, multiSlotRuns, occupiedMs, elapsedMs});
    if (errors.length) throw new AggregateError(errors, 'CTest execution failed: ' + architecture);
    reconcileCTest(receipts, architecture, registrations);
    assert(!failed, 'CTest unit cases failed: ' + architecture);
}

const domain = 'ctest-shared-source';

async function publish(state, submit) {
    const {plans, shared, cases} = state;
    plans.push(...architectures.map(arch => discover(state, arch)));
    shared.push(...shareSourceChecks(...plans));
    const inputs = sourceProofInputs(plans[0], shared, cmake);
    assert(!shared.length || inputs, 'Incomplete shared CTest source dependencies');
    const key = state.digest = buildProofKey(domain, {generator: 'Ninja', inputs},
        [...(inputs ? sourceTrees : []), import.meta.filename, 'test/support/unit/ctest-plan.mjs',
            'test/support/unit/ctest-registration.mjs']);
    const reused = reuseSourceProof(plans[0], shared, key, loadProof(key));
    invalidateProof(domain);
    cases.push(...reused);
    state.executionStart = performance.now();
    if (shared.length && !reused.length) {
        const selected = new Map(shared.map(name => [name, plans[0].parallel.get(name)]));
        await execute(state, plans[0], selected, submit, '-source');
    }
    // Bind the freshly discovered binary registrations even on a source-proof hit.
    saveProof(key, {scope, proofKey:key, names:shared, plans:plans.map(({architecture,cache,tree,tests}) =>
        ({architecture,cache,tree,tests}))});
}

async function runTests(state, submit) {
    const {jobs, plans, shared, cases, buildOnly} = state;
    const discoveryStart = performance.now();
    if (buildOnly) await publish(state, submit);
    else {
        const proof = publishedProof(domain);
        assert(proof.scope === 'all' || proof.scope === scope, 'Build CTest inputs for the requested scope');
        state.digest = proof.proofKey;
        for (const arch of architectures) {
            const cache = path.join(repo, unitProductRoot(arch));
            const tree = path.join(state.output, arch + '-ctest');
            const plan = publishedCTestPlan(proof, arch, cache, tree, includesOwner);
            const binaries = new Set();
            for (const test of plan.tests) {
                if (plan.shared.includes(test.name)) continue;
                verifyCTestCommand(test.command, cache, cmake);
                if (test.module) {
                    assert(/^ctest-[a-z0-9_-]+\.dll$/i.test(test.module));
                    binaries.add(path.join(cache,test.module));
                    binaries.add(path.join(cache,'ctest-batch.exe'));
                }
            }
            for (const file of binaries) assert.equal(fs.realpathSync.native(file).toLowerCase(),file.toLowerCase());
            plans.push(plan);
        }
        shared.push(...plans[0].shared);
        assert.deepEqual(plans[1].shared, shared, 'Mismatched CTest source coverage');
        for (const plan of plans) {
            const rows = reuseSourceProof(plan, shared, state.digest, {...proof,names:shared});
            assert.equal(rows.length, shared.length, 'Invalid shared CTest source proof');
            if (plan === plans[0]) cases.push(...rows);
        }
        state.executionStart = performance.now();
    }
    state.discoveryMs = Math.round(state.executionStart - discoveryStart);
    if (buildOnly) return;
    // Both registration trees are ready. RUN_SERIAL takes the full lease,
    // PROCESSORS takes its declared width. Never partition slots by bitness.
    await eachArchitecture(jobs, arch => {
        const plan = plans.find(p => p.architecture === arch);
        return execute(state, plan, plan.registrations, submit);
    });
}

function report({cases, plans, shared, digest, started, preparationMs, buildMs, discoveryMs, executionStart, jobs, phases, slotUsage}) {
    for (const row of cases) {
        const plan = plans.find(p => p.architecture === row.architecture);
        const {command} = plan.tests.find(t => t.name === row.name);
        row.input = command;
        row.fault = testFault(row.name, command);
        if (digest && shared.includes(row.name)) row.proofKey = digest;
    }
    cases.sort((a, b) => architectures.indexOf(a.architecture) - architectures.indexOf(b.architecture));
    return {
        preparationMs, buildMs, discoveryMs,
        executionMs: executionStart === undefined ? 0 : Math.round(performance.now() - executionStart),
        elapsedMs: Math.round(performance.now() - started),
        trace: import.meta.main ? runnerTrace() : undefined, shared, jobs, components: componentTimings(cases), slotUsage, cases, phases
    };
}

export async function verifyCTest(root, slots, buildOnly = false, submit) {
    const output = checkedPath(root, {buildOnly:true});
    assert(!fs.existsSync(output), 'Expected a fresh CTest output root: ' + output);
    const state = {
        started: performance.now(), jobs: gateSlots(slots), output, buildOnly, signal: AbortSignal.timeout(600000),
        phases: [], plans: [], cases: [], slotUsage: [], shared: [], preparationMs: 0, buildMs: 0, discoveryMs: 0
    };
    try {
        if (buildOnly) await buildFixtures(state);
        if (submit) await runTests(state, submit);
        else await runGatePlan([{id:'ctest', tier:'L0', group:true, run: submit => runTests(state, submit)}], state.jobs);
        state.signal.throwIfAborted();
        return report(state);
    } catch (error) {
        state.phases.push({phase:'failure', error:error.stack});
        fs.mkdirSync(output, {recursive:true});
        writeJson(path.join(output, 'result.json'), report(state));
        throw error;
    }
}

if (import.meta.main) {
    const { OutputRoot, Jobs = '1' } = fixtureOptions(['OutputRoot'], ['Jobs']);
    const buildOnly = process.env.NTVDM_BUILD_TEST_INPUTS === '1';
    const result = await verifyCTest(OutputRoot, Jobs, buildOnly);
    if (process.env.NTVDM_UNIT_REPORT === 'stdout') console.log(JSON.stringify(result));
    else if (!buildOnly) {
        fs.mkdirSync(OutputRoot, {recursive:true});
        writeJson(path.join(OutputRoot, 'result.json'), result);
    }
}
