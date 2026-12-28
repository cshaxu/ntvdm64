import { ownedDesktop, hiddenStartup } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { buildUnitGroups, unitProductRoot } from '../support/unit/unit-targets.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';

const frontend = 'msvc-x64-release/frontend';
const worker = path.basename(unitProductRoot('x86')) + '/worker';
// Native component contracts. Nonzero expected exits identify close branches.
const cases = [
    { name: 'console-frontend-test', family: frontend, witness: 'snapshot geometry' },
    { name: 'console-frontend-test', family: worker, suffix: 'x86', witness: 'snapshot geometry' },
    { name: 'native-console-capture-test', family: worker, witness: 'native Console presentation' },
    { name: 'console-channel-lifetime-test', family: frontend, arg: '--private-desktop-full',
        pattern: /^PASS 14 source handoffs\r?$[\s\S]*^channel handles before=(\d+) after=\1\r?$[\s\S]*^PASS private Console handoff fixture\r?$/m, timeout: 120000 },
    { name: 'console-client-test', family: worker, suffix: 'variable', arg: '--variable-video',
        witness: 'PASS variable records' },
    { name: 'console-client-test', family: worker, suffix: 'normal', exit: '00000049', witness: 'original-shape close callback' },
    { name: 'console-client-test', family: worker, suffix: 'broken', arg: '--broken-pipe',
        witness: 'native error and idle frontend loss' },
    { name: 'console-client-test', family: worker, suffix: 'broken-video', arg: '--broken-video',
        witness: 'asynchronous video failure reports to service without local worker exit' },
    { name: 'console-client-test', family: worker, suffix: 'close-hang', arg: '--close-hang',
        exit: 'c000013a', witness: 'original-shape close callback' },
    { name: 'frontend-text-handoff-test', family: frontend, pattern: /^FRONTEND-TEXT-HANDOFF checks=[1-9]\d* failures=0\b/m },
    { name: 'frontend-window-keyboard-test', family: frontend, arg: '--cooked' },
    { name: 'frontend-window-controller-test', family: frontend },
    { name: 'console-input-contract', family: worker, timeout: 15000, allocatesConsole: true },
    ...[worker, frontend].map(family => ({
        name: 'frontend-frame-codepage-test', family, suffix: family === worker ? 'x86' : 'x64', allocatesConsole: true,
        pattern: /^FRAME-CODEPAGE checks=[1-9]\d* failures=0 production-import=yes repeated-frame=yes$/m
    })),
    { name: 'console-frame-failure-test', family: frontend, suffix: 'restore', arg: '--restore-failures',
        consolePattern: /PASS restoration API faults/ },
    { name: 'console-frame-failure-test', family: frontend, suffix: 'cancel', arg: '--present-cancellation',
        witness: 'presentation barrier stops' },
    { name: 'console-channel-lifetime-test', family: frontend, suffix: 'stop', arg: '--stop-join',
        witness: 'stopped channel retains borrowed storage' },
    // GenerateConsoleCtrlEvent targets all Console members, including an attached observer.
    { name: 'console-channel-lifetime-test', family: frontend, suffix: 'input-output', arg: '--input-output',
        dedicated: true, pattern: /^PASS real Console Ctrl\+C\/Break reaches the active copied input queue as complete key gestures\r?$/m },
    { name: 'console-channel-lifetime-test', family: frontend, suffix: 'management', arg: '--management-return', allocatesConsole: true,
        pattern: /^PASS management return restores mode, closes CAI, rejects late owner\/video and permits terminal disposal\r?$/m },
    { name: 'monitor-layout-test', family: 'msvc-x64-release/monitor', witness: 'monitor input-mode restoration cases=6' }
];

const { Observer, LogRoot, LogPrefix, BuildRoot } =
    fixtureOptions(['Observer', 'LogRoot', 'LogPrefix'], ['BuildRoot']);
const observer = fs.realpathSync(Observer);
const logs = buildOwnedPath(LogRoot);
assert.match(LogPrefix, /^[a-z0-9-]+$/i, 'Invalid log prefix');
const builds = fs.realpathSync(BuildRoot ?? path.join(repo, 'build/.ninja'));
const buildRelative = path.relative(fs.realpathSync(path.join(repo, 'build')), builds);
assert(buildRelative && !path.isAbsolute(buildRelative) && buildRelative.split(path.sep)[0] !== '..', 'Use a repository build cache');

const selected = cases.map(test => ({
    ...test, image: path.join(builds, test.family, test.name + '.exe')
}));
fs.mkdirSync(logs);
requirePrivateDesktop(observer, path.join(logs, 'environment.txt'));
// Explicit alternate trees are caller-supplied frozen inputs. For the
// working cache request only selected targets, including private test objects.
if (builds === fs.realpathSync(path.join(repo, 'build/.ninja'))) {
    const targets = selected.map(({family, name}) => ({
        architecture: family === worker ? 'x86' : 'x64',
        graph: path.basename(family),
        target: name + '.exe'
    }));
    await buildUnitGroups(targets, logs, []);
}
const inputs = [...new Set([observer, ...selected.map(test => test.image)])]
    .map(file => ({ path: file, sha256: hashFile(file) }));
writeJson(path.join(logs, 'inputs.json'), inputs);

const outcomes = [];
for (const test of selected) {
    const name = test.name + (test.suffix ? '-' + test.suffix : '');
    const report = path.join(logs, LogPrefix + '-' + name + '.txt');
    const output = report + '.checks.txt';
    const timeout = test.timeout ?? 30000;
    const expected = test.exit ?? '00000000';
    try {
        const result = await runOwned(observer, [
            test.image, path.dirname(test.image), report, '--observation-timeout-ms', String(timeout),
            ...(test.dedicated ? ['--dedicated-console'] : []),
            ...(test.arg ? [test.arg] : []), ...(test.pattern ? [output] : []),
        ], {
            timeout: Math.max(60000, timeout + 20000), stdout: report + '.observer.txt',
            env: { ...process.env, ...ownedDesktop,
                ...(test.allocatesConsole && hiddenStartup) }
        });
        assert.equal(result.exit, 0, 'Observer failed; see ' + report);
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(lines.includes('result=exited') && lines.includes('exit=0x' + expected), 'Unexpected fixture result');
        if (test.pattern) {
            assert.match(fs.readFileSync(output, 'utf8'), test.pattern, 'Missing file witness');
        } else if (test.consolePattern) {
            assert.match(fs.readFileSync(report + '.console.txt', 'utf8'), test.consolePattern);
        } else if (test.witness) {
            const screen = fs.readFileSync(report + '.console.txt', 'utf8');
            const cells = screen.replace(/^\[\d+\] /gm, '').replace(/\s/g, '');
            assert(/PASS/i.test(screen) && cells.includes(test.witness.replace(/\s/g, '')), 'Missing console witness');
        }
        outcomes.push({ name, expected, observerExit: result.exit, result: 'pass' });
        console.log('PASS ' + name + ' expected exit ' + expected);
    } catch (error) {
        outcomes.push({ name, expected, result: 'fail', error: error.message });
        console.error('FAIL ' + name + ' ' + error.message);
    }
}
for (const input of inputs) assert.equal(hashFile(input.path), input.sha256, 'Input drift: ' + input.path);
writeJson(path.join(logs, 'results.json'), outcomes);
if (outcomes.some(test => test.result === 'fail')) process.exitCode = 1;
