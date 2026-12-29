import { ctestPlan, prepareCTestDirectories, reconcileCTest, reuseSourceProof, shareSourceChecks,
    sourceProofInputs, sourceTrees, stageCTest } from './ctest-plan.mjs';
import { loadProof, proofKey, saveProof } from './proof.mjs';
import { includesOwner, scope } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, prepareBuildEnvironments, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { buildUnitTargets, unitProductRoot } from '../build-targets.mjs';
import { cmake, ctest } from '../cmake.mjs';

const started = performance.now();
const { OutputRoot, Jobs = '1' } = fixtureOptions(['OutputRoot'], ['Jobs']);
assert(/^[1-4]$/.test(Jobs), 'Expected 1–4 parallel unit tests');
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const architectures = ['x86', 'x64'];
const phases = [];
const cases = [];
const slotUsage = [];
let shared = [];
let discoveryMs = 0, executionStart;
await prepareBuildEnvironments(architectures, Math.min(architectures.length, Number(Jobs)));
const preparationMs = Math.round(performance.now() - started);
let buildMs = 0;

function componentTimings() {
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

const record = () => writeJson(path.join(output, 'result.json'), {
    preparationMs,
    buildMs,
    discoveryMs,
    executionMs: executionStart === undefined ? 0 : Math.round(performance.now() - executionStart),
    elapsedMs: Math.round(performance.now() - started),
    shared, jobs: Number(Jobs), components: componentTimings(), slotUsage, cases, phases
});

async function run(architecture, phase, execute) {
    const prefix = path.join(output, architecture + '-' + phase);
    const begin = performance.now();
    try {
        const result = await execute(prefix);
        phases.push({architecture, phase, elapsedMs: Math.round(performance.now() - begin), ...result});
        if (result.exit !== 0) record();
        return result.exit;
    } catch (error) {
        phases.push({architecture, phase, elapsedMs: Math.round(performance.now() - begin), error: error.message});
        record();
        throw error;
    }
}

async function invoke(architecture, phase, args, temp, capture = {}) {
    return run(architecture, phase, async prefix => {
        const result = await runOwned(ctest, args, {
            // Nested registration probes use a real Ninja graph.
            env: {...process.env, CMAKE_GENERATOR: 'Ninja', TEMP: temp, TMP: temp, TMPDIR: temp},
            capture, timeout: 600000,
            onSpawn: pid => writeJson(prefix + '.owner.json', {pid, executable: ctest, args, cwd: repo})
        });
        if (result.exit) process.stderr.write(capture.stdout + capture.stderr);
        return result;
    });
}

const targets = [scope === 'all' ? 'unit-test-binaries' : 'unit-test-from-' + scope];
if (includesOwner('lib-win32')) targets.push('lib-win32-matrix');
const plans = [];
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
async function eachArchitecture(task) {
    if (Number(Jobs) === 1) {
        const rows = [];
        for (const arch of architectures) rows.push(await task(arch));
        return rows;
    }
    const results = await Promise.allSettled(architectures.map(task));
    const errors = results.filter(row => row.status === 'rejected').map(row => row.reason);
    if (errors.length) throw new AggregateError(errors, 'CTest ' + task.name + ' failed');
    return results.map(row => row.value);
}
const buildStart = performance.now();
await eachArchitecture(async function build(architecture) {
    const built = await run(architecture, 'build', prefix =>
        buildUnitTargets(architecture, 'ctest', targets, prefix, false, 1));
    assert.equal(built, 0, 'CTest fixture build failed: ' + architecture);
});
buildMs = Math.round(performance.now() - buildStart);
process.send?.('built');
async function discover(architecture) {
    const temp = path.join(output, architecture + '-tmp');
    fs.mkdirSync(temp);
    const tree = path.join(output, architecture + '-ctest');
    const cache = path.join(repo, unitProductRoot(architecture));
    stageCTest(cache, tree);
    const selection = [
        '--test-dir', tree,
        '-LE', 'integration'
    ];
    const capture = {};
    assert.equal(await invoke(architecture, 'discover', [...selection, '--show-only=json-v1'], temp, capture), 0, 'CTest discovery failed');
    const listing = JSON.parse(capture.stdout);
    const { tests, registrations, parallel, serial } = ctestPlan(listing, includesOwner);
    return {tree, cache, tests, architecture, temp, selection, registrations, parallel, serial,
        discovered: listing.tests.length};
}
const discoveryStart = performance.now();
plans.push(...await eachArchitecture(discover));
shared = shareSourceChecks(...plans);
const inputs = sourceProofInputs(plans[0], shared, cmake);
const digest = inputs && proofKey('ctest-shared-source', {generator: 'Ninja', inputs},
    [...sourceTrees, import.meta.filename, 'test/support/unit/ctest-plan.mjs']);
const reused = reuseSourceProof(plans[0], shared, digest, loadProof(digest));
cases.push(...reused);
for (const plan of plans) prepareCTestDirectories(plan);
discoveryMs = Math.round(performance.now() - discoveryStart);

async function execute({architecture, temp, selection, tests, discovered}, registrations, jobs, suffix = '') {
    if (!registrations.size) return;
    const prefix = path.join(output, architecture + suffix);
    const list = prefix + '-selected.txt', receipt = prefix + '.xml';
    // Both passes use the same immutable staged registration tree and label filter.
    const filter = [];
    if (registrations.size !== discovered) {
        fs.writeFileSync(list, [...registrations.keys()].join('\n') + '\n');
        filter.push('--tests-from-file', list);
    }
    const result = await invoke(architecture, 'test' + suffix, [...selection, ...filter,
        '--output-on-failure', '--no-tests=error', '--parallel', String(jobs), '--output-junit', receipt], temp);
    const receipts = reconcileCTest(fs.readFileSync(receipt, 'utf8'), architecture, registrations);
    cases.push(...receipts);
    // Count reserved slot time, including the idle peer during RUN_SERIAL.
    const durations = new Map(receipts.map(row => [row.name, row.elapsedMs]));
    let serialRuns = 0, multiSlotRuns = 0, occupiedMs = 0;
    for (const {name, properties} of tests) {
        if (!durations.has(name)) continue;
        const serial = properties.some(p => p.name === 'RUN_SERIAL' && p.value);
        const processors = properties.find(p => p.name === 'PROCESSORS')?.value ?? 1;
        if (serial) ++serialRuns;
        else if (processors > 1) ++multiSlotRuns;
        occupiedMs += durations.get(name) * (serial ? jobs : Math.min(jobs, processors));
    }
    const {elapsedMs} = phases.find(row => row.architecture === architecture && row.phase === 'test' + suffix);
    slotUsage.push({architecture, jobs: Number(jobs), serialRuns, multiSlotRuns, occupiedMs, elapsedMs});
    assert.equal(result, 0, 'CTest unit cases failed: ' + architecture);
    assert(receipts.every(row => row.passed), 'CTest contains a skipped or failed unit case');
}

executionStart = performance.now();
try {
    // Reserve two slots per architecture for the upstream PROCESSORS=2 case.
    if (Number(Jobs) < 4) {
        for (const plan of plans) await execute(plan, plan.registrations, Jobs);
    } else {
        const results = await Promise.allSettled(plans.map((plan, index) =>
            execute(plan, plan.parallel, Math.floor((Number(Jobs) + index) / 2))));
        const failures = results.filter(result => result.status === 'rejected');
        if (failures.length) throw new AggregateError(failures.map(result => result.reason), 'CTest unit cases failed');
        for (const plan of plans) await execute(plan, plan.serial, Jobs, '-serial');
    }
    if (digest && !reused.length && shared.every(name =>
        cases.some(row => row.architecture === 'x86' && row.name === name && row.passed))) {
        saveProof(digest, {proofKey: digest, names: shared});
    }
} finally {
    for (const row of cases) {
        const plan = plans.find(p => p.architecture === row.architecture);
        const {command} = plan.tests.find(t => t.name === row.name);
        row.input = command;
        row.fault = testFault(row.name, command);
        if (digest && shared.includes(row.name)) row.proofKey = digest;
    }
    cases.sort((a, b) => architectures.indexOf(a.architecture) - architectures.indexOf(b.architecture));
    record();
}
console.log('PASS CTest unit registrations: ' + cases.length + ' architecture-specific results');
