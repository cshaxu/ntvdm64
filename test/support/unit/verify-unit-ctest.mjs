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
        return result.exit;
    } catch (error) {
        phases.push({architecture, phase, elapsedMs: Math.round(performance.now() - begin), error: error.message});
        throw error;
    } finally {
        record();
    }
}

// Read CTest's own JUnit receipt, preserving the separate raw report.
function readCases(file, architecture, registrations) {
    const xml = fs.readFileSync(file, 'utf8');
    const rows = [...xml.matchAll(/<testcase name="([^"]+)"[^>]* time="([0-9.]+)" status="([^"]+)">([\s\S]*?)<\/testcase>/g)];
    const declared = /<testsuite\s[^>]*\btests="(\d+)"/.exec(xml);
    assert(declared && Number(declared[1]) === rows.length && rows.length === registrations.size,
        'Incomplete CTest timing receipt');
    assert.equal(new Set(rows.map(row => row[1])).size, rows.length, 'Duplicate CTest case name');
    return rows.map(([, name, seconds, status, body]) => {
        const component = registrations.get(name);
        assert(component, 'Unexpected CTest case: ' + name);
        return {architecture, component, name, elapsedMs: Math.round(Number(seconds) * 1000),
            passed: status === 'run' && !/^\s*<(?:failure|error|skipped)\b/m.test(body)};
    });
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
    const {files, nodes} = listing.backtraceGraph;
    const registrations = new Map(listing.tests.map(({name, backtrace}) => {
        const source = files[nodes[backtrace].file];
        const [root, component] = path.relative(repo, source).split(path.sep);
        assert(root === 'test' && component && fs.existsSync(path.join(repo, 'src', component)),
            'CTest case without a production component: ' + name);
        return [name, component];
    }));
    assert(registrations.size && registrations.size === listing.tests.length, 'Missing or duplicate CTest registrations');

    if (scope !== 'all') {
        for (const [name, component] of registrations) {
            if (!includesOwner(component)) registrations.delete(name);
        }
        const list = path.join(output, architecture + '-selected.txt');
        fs.writeFileSync(list, [...registrations.keys()].join('\n') + '\n');
        selection.push('--tests-from-file', list);
    }
    const receipt = path.join(output, architecture + '.xml');
    const result = await invoke(architecture, 'test', [...selection,
        '--output-on-failure', '--no-tests=error', '--parallel', Jobs, '--output-junit', receipt]);
    cases.push(...readCases(receipt, architecture, registrations));
    record();
    assert.equal(result, 0, 'CTest unit cases failed: ' + architecture);
    assert(cases.every(row => row.passed), 'CTest contains a skipped or failed unit case');
}
console.log('PASS CTest unit registrations: ' + cases.length + ' architecture-specific results');
