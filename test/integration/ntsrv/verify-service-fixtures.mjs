import { serviceFixtureCases } from './service-fixture-cases.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { Fixture, LogRoot, FailureProbe = '0' } = fixtureOptions(['Fixture', 'LogRoot'], ['FailureProbe']);
assert.match(FailureProbe, /^[01]$/, 'FailureProbe must be 0 or 1');
const fixture = fs.realpathSync(Fixture);
const log = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const cases = FailureProbe === '1' ? ['runner-failure'] : serviceFixtureCases;
const started = performance.now();
const rows = cases.map(Case => ({ Case, Result: 'NOT_RUN' }));

// One scheduler slot. Each scenario gets a fresh process on the verified
// suite desktop. The fixture reports its assertions directly through stdout.
try {
    for (const row of rows) {
        const name = row.Case;
        const stdout = path.join(log, name + '.stdout.txt');
        const launched = performance.now();
        row.Result = 'FAIL';
        try {
            row.Process = await runOwned(fixture, name === 'default' ? [] : ['--' + name], {
                cwd: path.dirname(fixture), timeout: 45000, stdout, stderr: path.join(log, name + '.stderr.txt')
            });
            assert.equal(row.Process.exit, 0, 'Fixture failed: ' + name);
            assert.match(fs.readFileSync(stdout, 'utf8'), /\bPASS\b/, 'Missing assertion output: ' + name);
            row.Result = 'PASS';
        } catch (error) {
            row.Error = error.message;
            throw error;
        } finally {
            row.ElapsedMs = Math.round(performance.now() - launched);
        }
    }
} finally {
    writeJson(path.join(log, 'timings.json'), {
        Concurrency: 1, ElapsedMs: Math.round(performance.now() - started),
        FixtureHash: hashFile(fixture), Cases: rows
    });
}
console.log('PASS ' + cases.length + ' service fixture assertions');
