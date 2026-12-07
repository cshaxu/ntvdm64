import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';

const started = performance.now();
const { OutputRoot, Jobs = '4' } = fixtureOptions(['OutputRoot'], ['Jobs']);
assert(/^[1-8]$/.test(Jobs), 'Expected 1–8 parallel unit tests');
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const architectures = ['x86', 'x64'];
const ctest = 'ctest.exe';
const builder = path.join(repo, 'tools/test/build-unit-ctest.cmd');
const phases = [];
const cases = [];
const preparationMs = Math.round(performance.now() - started);
const record = () => writeJson(path.join(output, 'result.json'), {
    preparationMs,
    buildMs: phases.filter(row => row.phase === 'build').reduce((sum, row) => sum + row.elapsedMs, 0),
    executionMs: phases.filter(row => row.phase === 'test').reduce((sum, row) => sum + row.elapsedMs, 0),
    elapsedMs: Math.round(performance.now() - started),
    jobs: Number(Jobs), cases, phases
});

async function run(architecture, phase, executable, args, options = {}) {
    const prefix = path.join(output, architecture + '-' + phase);
    const begin = performance.now();
    try {
        const result = await runOwned(executable, args, {
            stdout: prefix + '.stdout', stderr: prefix + '.stderr', timeout: 600000,
            onSpawn: pid => writeJson(prefix + '.owner.json', {pid, executable, args, cwd: repo}),
            ...options
        });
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
function readCases(file, architecture) {
    const xml = fs.readFileSync(file, 'utf8');
    const rows = [...xml.matchAll(/<testcase name="([^"]+)"[^>]* time="([0-9.]+)" status="([^"]+)">([\s\S]*?)<\/testcase>/g)];
    const declared = /<testsuite\s[^>]*\btests="(\d+)"/.exec(xml);
    assert(declared && Number(declared[1]) === rows.length && rows.length, 'Incomplete CTest timing receipt');
    assert.equal(new Set(rows.map(row => row[1])).size, rows.length, 'Duplicate CTest case name');
    return rows.map(([, name, seconds, status, body]) => ({
        architecture, name, elapsedMs: Math.round(Number(seconds) * 1000),
        passed: status === 'run' && !/^\s*<(?:failure|error|skipped)\b/m.test(body)
    }));
}

for (const architecture of architectures) {
    const built = await run(architecture, 'build', process.env.ComSpec ?? 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(builder, [architecture])], {windowsVerbatimArguments: true});
    assert.equal(built, 0, 'CTest fixture build failed: ' + architecture);
    const receipt = path.join(output, architecture + '.xml');
    const result = await run(architecture, 'test', ctest, [
        '--test-dir', path.join(repo, 'build/.ninja/msvc-' + architecture + '-release'),
        '--output-on-failure', '--no-tests=error', '--parallel', Jobs, '-LE', 'integration', '--output-junit', receipt
    ]);
    cases.push(...readCases(receipt, architecture));
    record();
    assert.equal(result, 0, 'CTest unit cases failed: ' + architecture);
    assert(cases.every(row => row.passed), 'CTest contains a skipped or failed unit case');
}
console.log('PASS CTest unit registrations: ' + cases.length + ' architecture-specific results');
