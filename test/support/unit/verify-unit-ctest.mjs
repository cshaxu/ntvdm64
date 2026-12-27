import { ctestPlan, reconcileCTest, shareSourceChecks, stageCTest } from './ctest-plan.mjs';
import { includesOwner, scope } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, prepareBuildEnvironments, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { buildUnitTargets, unitProductRoot } from './unit-targets.mjs';
import { ctest } from '../cmake.mjs';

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
await prepareBuildEnvironments(architectures);
const preparationMs = Math.round(performance.now() - started);
const phaseMs = phase => phases.filter(row => row.phase === phase).reduce((sum, row) => sum + row.elapsedMs, 0);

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
    buildMs: phaseMs('build'),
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

async function invoke(architecture, phase, args, temp) {
    return run(architecture, phase, prefix => runOwned(ctest, args, {
        // Nested registration probes need a real graph, not a second VS solution.
        env: {...process.env, CMAKE_GENERATOR: 'Ninja', TEMP: temp, TMP: temp, TMPDIR: temp},
        stdout: prefix + '.stdout', stderr: prefix + '.stderr', timeout: 600000,
        onSpawn: pid => writeJson(prefix + '.owner.json', {pid, executable: ctest, args, cwd: repo})
    }));
}

const targets = [scope === 'all' ? 'unit-test-binaries' : 'unit-test-from-' + scope];
const plans = [];
for (const architecture of architectures) {
    const built = await run(architecture, 'build', prefix =>
        buildUnitTargets(architecture, 'ctest', targets, prefix));
    assert.equal(built, 0, 'CTest fixture build failed: ' + architecture);
}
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
    assert.equal(await invoke(architecture, 'discover', [...selection, '--show-only=json-v1'], temp), 0, 'CTest discovery failed');
    const listing = JSON.parse(fs.readFileSync(path.join(output, architecture + '-discover.stdout'), 'utf8'));
    const { tests, registrations, parallel, serial } = ctestPlan(listing, includesOwner);
    writeJson(path.join(output, architecture + '-plan.json'), tests.map(({ name, command }) =>
        ({ name, component: registrations.get(name), command })));
    return {tree, cache, tests, architecture, temp, selection, registrations, parallel, serial};
}
// Independent trees use only the two slots already reserved by the parent.
// Join both children even on failure. Source sharing requires x86 first.
const discoveryStart = performance.now();
if (Number(Jobs) === 1) {
    for (const arch of architectures) plans.push(await discover(arch));
} else {
    const results = await Promise.allSettled(architectures.map(discover));
    const errors = results.filter(row => row.status === 'rejected').map(row => row.reason);
    if (errors.length) throw new AggregateError(errors, 'CTest discovery failed');
    plans.push(...results.map(row => row.value));
}
discoveryMs = Math.round(performance.now() - discoveryStart);
shared = shareSourceChecks(...plans);

async function execute({architecture, temp, selection, tests}, registrations, jobs, suffix = '') {
    if (!registrations.size) return;
    const prefix = path.join(output, architecture + suffix);
    const list = prefix + '-selected.txt', receipt = prefix + '.xml';
    fs.writeFileSync(list, [...registrations.keys()].join('\n') + '\n');
    const result = await invoke(architecture, 'test' + suffix, [...selection, '--tests-from-file', list,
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
} finally {
    cases.sort((a, b) => architectures.indexOf(a.architecture) - architectures.indexOf(b.architecture));
    record();
}
console.log('PASS CTest unit registrations: ' + cases.length + ' architecture-specific results');
