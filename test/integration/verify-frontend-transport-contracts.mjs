import { observerJob, privateDesktop, hiddenStartup } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { buildUnitGroups } from '../support/unit/unit-targets.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';
import { transportCases, transportInputs, transportTargets } from './frontend-transport-cases.mjs';

const { Observer, LogRoot, LogPrefix, BuildRoot, PreparedInputs } =
    fixtureOptions(['Observer', 'LogRoot', 'LogPrefix'], ['BuildRoot', 'PreparedInputs']);
const observer = fs.realpathSync(Observer);
const logs = buildOwnedPath(LogRoot);
assert.match(LogPrefix, /^[a-z0-9-]+$/i, 'Invalid log prefix');
const builds = fs.realpathSync(BuildRoot ?? path.join(repo, 'build/.ninja'));
const buildRelative = path.relative(fs.realpathSync(path.join(repo, 'build')), builds);
assert(buildRelative && !path.isAbsolute(buildRelative) && buildRelative.split(path.sep)[0] !== '..', 'Use a repository build cache');

const selected = transportCases.map(test => ({
    ...test, image: path.join(builds, test.family, test.name + '.exe')
}));
fs.mkdirSync(logs);
requirePrivateDesktop(observer, path.join(logs, 'environment.txt'));
// Standalone callers build the same targets as the shared preparation pass.
// Alternate trees are caller-supplied frozen inputs.
if (!PreparedInputs && builds === fs.realpathSync(path.join(repo, 'build/.ninja'))) {
    const targets = Object.entries(transportTargets).flatMap(([graph, names]) =>
        names.map(target => ({ architecture: graph === 'worker' ? 'x86' : 'x64', graph, target })));
    await buildUnitGroups(targets, logs, []);
}
const inputs = transportInputs(builds);
if (PreparedInputs) assert.deepEqual(inputs, JSON.parse(fs.readFileSync(buildOwnedPath(PreparedInputs), 'utf8')),
    'Prepared transport inputs changed');
inputs.unshift({ path: observer, sha256: hashFile(observer) });
writeJson(path.join(logs, 'inputs.json'), inputs);

const outcomes = [];
const env = { ...process.env, ...observerJob };
delete env.MVDM_OBSERVER_PRIVATE_DESKTOP;
for (const test of selected) {
    const name = test.name + (test.suffix ? '-' + test.suffix : '');
    const report = path.join(logs, LogPrefix + '-' + name + '.txt');
    const output = report + '.checks.txt';
    const timeout = test.timeout ?? 30000;
    const expected = test.exit ?? '00000000';
    const started = performance.now();
    try {
        const result = await runOwned(observer, [
            test.image, path.dirname(test.image), report, '--observation-timeout-ms', String(timeout),
            ...(test.dedicated ? ['--dedicated-console'] : []),
            ...(test.arg ? [test.arg] : []), ...(test.pattern ? [output] : []),
        ], {
            timeout: Math.max(60000, timeout + 20000), stdout: report + '.observer.txt',
            env: { ...env, ...(test.privateDesktop && privateDesktop),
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
        outcomes.push({ name, expected, observerExit: result.exit, result: 'pass', elapsedMs: Math.round(performance.now() - started) });
        console.log('PASS ' + name + ' expected exit ' + expected);
    } catch (error) {
        outcomes.push({ name, expected, result: 'fail', error: error.message, elapsedMs: Math.round(performance.now() - started) });
        const facts = [];
        for (const file of [report, test.pattern ? output : report + '.console.txt']) {
            if (!fs.existsSync(file)) continue;
            const lines = fs.readFileSync(file, 'utf8').split(/\r?\n/);
            facts.push(...lines.filter(line => /^(result|exit)=|FAIL|handles|round=/.test(line)).slice(-6));
        }
        console.error('FAIL ' + name + ' ' + error.message + ' ' + facts.join(' '));
    }
}
for (const input of inputs) assert.equal(hashFile(input.path), input.sha256, 'Input drift: ' + input.path);
writeJson(path.join(logs, 'results.json'), outcomes);
if (outcomes.some(test => test.result === 'fail')) process.exitCode = 1;
