import { ownedDesktop } from '../../support/integration-process.mjs';
import { serviceFixtureCases } from './service-fixture-cases.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { Observer, Fixture, LogRoot, Concurrency = '4', FailureProbe = '0' } =
    fixtureOptions(['Observer', 'Fixture', 'LogRoot'], ['Concurrency', 'FailureProbe']);
assert.match(Concurrency, /^[1-4]$/, 'Concurrency must be 1-4');
assert.match(FailureProbe, /^[01]$/, 'FailureProbe must be 0 or 1');
const observer = fs.realpathSync(Observer);
const fixture = fs.realpathSync(Fixture);
const log = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const cases = FailureProbe === '1' ? ['runner-failure'] : serviceFixtureCases;
const env = { ...process.env, ...ownedDesktop };
const started = performance.now();
const rows = cases.map(Case => ({ Case, Result: 'NOT_RUN' }));
let next = 0;
let failure;

async function runCases() {
    while (!failure && next < cases.length) {
        const index = next++;
        const name = cases[index];
        const report = path.join(log, name + '.txt');
        const mode = name === 'default' ? [] : ['--' + name];
        const launched = performance.now();
        try {
            const result = await runOwned(observer,
                [fixture, path.dirname(fixture), report, ...mode, '--observation-timeout-ms', '45000'],
                { timeout: 55000, env, stdout: report + '.stdout.txt', stderr: report + '.stderr.txt' });
            const receipt = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            const screen = fs.readFileSync(report + '.console.txt', 'utf8');
            rows[index] = { Case: name, ElapsedMs: Math.round(performance.now() - launched), Result: 'FAIL',
                ObserverExit: result.exit, Receipt: receipt.find(line => line.startsWith('exit=')) };
            assert(result.exit === 0 && receipt.includes('result=exited') && receipt.includes('exit=0x00000000') &&
                screen.includes('PASS'), 'Fixture assertion/actual exit failed: ' + name);
            rows[index].Result = 'PASS';
        } catch (error) {
            rows[index] = { ...rows[index], Result: 'FAIL',
                ElapsedMs: Math.round(performance.now() - launched), Error: error.message };
            failure ??= error;
        }
    }
}
await Promise.all(Array.from({ length: Math.min(Number(Concurrency), cases.length) }, runCases));
writeJson(path.join(log, 'timings.json'), {
    Concurrency: Number(Concurrency), ElapsedMs: Math.round(performance.now() - started), ObserverHash: hashFile(observer),
    FixtureHash: hashFile(fixture), Cases: rows
});
if (failure) throw failure;
console.log('PASS ' + cases.length + ' service fixture assertions');
