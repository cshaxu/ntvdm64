import { ctestPlan, reconcileCTest } from './ctest-plan.mjs';
import { includesOwner, scope } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, prepareBuildEnvironments, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { buildUnitTargets, unitProductRoot } from './unit-targets.mjs';
import { ctest } from '../cmake.mjs';

const started = performance.now();
const { OutputRoot, Jobs = '4' } = fixtureOptions(['OutputRoot'], ['Jobs']);
assert(/^[1-8]$/.test(Jobs), 'Expected 1–8 parallel unit tests');
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const architectures = ['x86', 'x64'];
const phases = [];
const cases = [];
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
    discoveryMs: phaseMs('discover'),
    executionMs: phaseMs('test'),
    elapsedMs: Math.round(performance.now() - started),
    jobs: Number(Jobs), components: componentTimings(), cases, phases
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

async function invoke(architecture, phase, args) {
    return run(architecture, phase, prefix => runOwned(ctest, args, {
        stdout: prefix + '.stdout', stderr: prefix + '.stderr', timeout: 600000,
        onSpawn: pid => writeJson(prefix + '.owner.json', {pid, executable: ctest, args, cwd: repo})
    }));
}

const targets = [scope === 'all' ? 'unit-test-binaries' : 'unit-test-from-' + scope];
for (const architecture of architectures) {
    const built = await run(architecture, 'build', prefix =>
        buildUnitTargets(architecture, 'ctest', targets, prefix));
    assert.equal(built, 0, 'CTest fixture build failed: ' + architecture);
    const selection = [
        '--test-dir', path.join(repo, unitProductRoot(architecture)),
        '-LE', 'integration'
    ];
    assert.equal(await invoke(architecture, 'discover', [...selection, '--show-only=json-v1']), 0, 'CTest discovery failed');
    const listing = JSON.parse(fs.readFileSync(path.join(output, architecture + '-discover.stdout'), 'utf8'));
    const { tests, registrations } = ctestPlan(listing, includesOwner);
    const list = path.join(output, architecture + '-selected.txt');
    fs.writeFileSync(list, [...registrations.keys()].join('\n') + '\n');
    selection.push('--tests-from-file', list);
    writeJson(path.join(output, architecture + '-plan.json'), tests.map(({ name, command }) =>
        ({ name, component: registrations.get(name), command })));
    const receipt = path.join(output, architecture + '.xml');
    const result = await invoke(architecture, 'test', [...selection,
        '--output-on-failure', '--no-tests=error', '--parallel', Jobs, '--output-junit', receipt]);
    cases.push(...reconcileCTest(fs.readFileSync(receipt, 'utf8'), architecture, registrations));
    record();
    assert.equal(result, 0, 'CTest unit cases failed: ' + architecture);
    assert(cases.every(row => row.passed), 'CTest contains a skipped or failed unit case');
}
console.log('PASS CTest unit registrations: ' + cases.length + ' architecture-specific results');
