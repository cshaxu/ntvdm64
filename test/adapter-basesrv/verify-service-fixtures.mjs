import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../observation/fixture-process.mjs';

const { Observer, Fixture, LogRoot, Concurrency = '4', FailureProbe = '0' } =
    fixtureOptions(['Observer', 'Fixture', 'LogRoot'], ['Concurrency', 'FailureProbe']);
assert.match(Concurrency, /^[1-4]$/, 'Concurrency must be 1-4');
assert.match(FailureProbe, /^[01]$/, 'FailureProbe must be 0 or 1');
const observer = fs.realpathSync(Observer);
const fixture = fs.realpathSync(Fixture);
const log = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const cases = FailureProbe === '1' ? ['runner-failure'] : [
    'frontend-chains','frontend-instances','parent-resume-origin','io-authority','route-cancellation','prepared-native-root-loss','frontend-unclaimed-stop','frontend-unclaimed-reconnect','frontend-delegated','frontend-wait','frontend-wait-root-loss',
        'frontend-wait-request-loss','frontend-wait-worker-loss','frontend-rundown',
        'reenter-before-return','reenter-after-return','reenter-nested-return',
        'reenter-pending-command','reenter-before-increment','launcher-completed-rundown',
        'completed-worker-loss','wow-start-late-query','default','frontend-authority','shared-worker-residency',
        'native-command','native-worker','management-gui','management-frontend-close',
        'frontend-completion-barrier','management-frontend-close-order',
        'management-frontend-close-root-loss','management-frontend-prepare-pending',
        'management-worker-then-console','management-console-then-worker','management-late-worker-close',
        'worker-exit-then-console','console-then-worker-exit','worker-console-exit','preparing-worker-exit',
        'management-terminate','unfinished-worker-exit'
];
const env = { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' };
const started = performance.now();
const rows = new Array(cases.length);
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
            failure ??= error;
        }
    }
}
await Promise.all(Array.from({ length: Math.min(Number(Concurrency), cases.length) }, runCases));
writeJson(path.join(log, 'timings.json'), {
    Concurrency: Number(Concurrency), ElapsedMs: Math.round(performance.now() - started), ObserverHash: hashFile(observer),
    FixtureHash: hashFile(fixture), Cases: rows.filter(Boolean)
});
if (failure) throw failure;
console.log('PASS ' + cases.length + ' service fixture assertions');
