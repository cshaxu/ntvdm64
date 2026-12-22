import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { buildUnitGroups, unitProductRoot } from '../support/unit/unit-targets.mjs';
import { requirePrivateDesktop } from './observation/runtime-package.mjs';

const frontend = 'msvc-x64-release/frontend';
const native = 'msvc-x64-release/worker';
const worker = path.basename(unitProductRoot('x86')) + '/worker';
const presentation = { name: 'ntvwm-presentation-test', family: native,
    pattern: /^NTVWM-PRESENTATION checks=[1-9]\d* failures=0\b/m };

// Native component contracts. Nonzero expected exits identify close branches.
const cases = [
    { name: 'console-frontend-test', family: frontend, witness: 'real Console stream' },
    { name: 'frontend-request-client-test', family: worker,
        witness: 'PASS client-only RPC submission, authority stripping, real exit 37, I/O barrier and errors; no parent-resume entry' },
    { name: 'native-console-capture-test', family: worker, witness: 'native Console presentation' },
    { name: 'console-channel-lifetime-test', family: frontend, arg: '--private-desktop-full',
        pattern: /^channel handles before=(\d+) after=\1\r?$[\s\S]*^PASS private Console handoff fixture\r?$/m, timeout: 120000 },
    { name: 'console-client-test', family: worker, suffix: 'variable', arg: '--variable-video',
        witness: 'PASS variable records' },
    { name: 'console-client-test', family: worker, suffix: 'normal', exit: '00000049', witness: 'original-shape close callback' },
    { name: 'console-client-test', family: worker, suffix: 'broken', arg: '--broken-pipe',
        witness: 'native error and idle frontend loss' },
    { name: 'console-client-test', family: worker, suffix: 'close-hang', arg: '--close-hang',
        exit: 'c000013a', witness: 'original-shape close callback' }
];
const expanded = [
    { name: 'ntvwm-console-state', family: 'fixtures-x64', witness: 'NTVWM-STATE PASS' },
    presentation,
    { name: 'frontend-text-handoff-test', family: frontend, pattern: /^FRONTEND-TEXT-HANDOFF checks=[1-9]\d* failures=0\b/m }
];

const neutralInput = [
    { name: 'frontend-window-keyboard-test', family: frontend, arg: '--cooked' },
    { name: 'frontend-window-controller-test', family: frontend },
    cases[0],
    presentation,
    { ...presentation, suffix: 'input-return', tail: ['--input-return'] }
];

const args = process.argv.slice(2);
const valueOptions = [];
const only = new Set();
let useExpanded = false;
let useNeutralInput = false;
for (let index = 0; index < args.length; ++index) {
    switch (args[index].toLowerCase()) {
        case '--worker-neutral-input':
            useNeutralInput = true;
            break;
        case '--expanded-backend': case '-expandedbackend':
            useExpanded = true;
            break;
        case '--only': case '-only':
            assert(args[index + 1] && !args[index + 1].startsWith('-'), 'Missing contract name');
            only.add(args[++index].toLowerCase());
            break;
        default:
            valueOptions.push(args[index], args[++index]);
    }
}

const { Observer, LogRoot, LogPrefix, BuildRoot } =
    fixtureOptions(['Observer', 'LogRoot', 'LogPrefix'], ['BuildRoot'], valueOptions);
const observer = fs.realpathSync(Observer);
const logs = buildOwnedPath(LogRoot);
assert.match(LogPrefix, /^[a-z0-9-]+$/i, 'Invalid log prefix');
const builds = fs.realpathSync(BuildRoot ?? path.join(repo, 'build/.ninja'));
const buildRelative = path.relative(fs.realpathSync(path.join(repo, 'build')), builds);
assert(buildRelative && !path.isAbsolute(buildRelative) && buildRelative.split(path.sep)[0] !== '..', 'Use a repository build cache');

assert(!(useExpanded && useNeutralInput), 'Choose one additional contract group');
const available = useNeutralInput ? neutralInput : useExpanded ? [...cases, ...expanded] : cases;
for (const name of only) assert(available.some(test => test.name === name), 'Unknown contract: ' + name);
const selected = available.filter(test => !only.size || only.has(test.name)).map(test => ({
    ...test, image: path.join(builds, test.family, test.name + '.exe')
}));
fs.mkdirSync(logs);
requirePrivateDesktop(observer, path.join(logs, 'environment.txt'));
// Explicit alternate trees are caller-supplied frozen inputs. For the
// working cache request only selected targets, including private test objects.
if (builds === fs.realpathSync(path.join(repo, 'build/.ninja'))) {
    const targets = selected.map(({family, name}) => ({
        architecture: family === worker ? 'x86' : 'x64',
        graph: family === 'fixtures-x64' ? 'fixtures' : path.basename(family),
        target: family === 'fixtures-x64' ? name : name + '.exe'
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
            ...(test.arg ? [test.arg] : []), ...(test.pattern ? [output] : []), ...(test.tail ?? [])
        ], {
            timeout: timeout + 20000, stdout: report + '.observer.txt',
            env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' }
        });
        assert.equal(result.exit, 0, 'Observer failed; see ' + report);
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(lines.includes('result=exited') && lines.includes('exit=0x' + expected), 'Unexpected fixture result');
        if (test.pattern) {
            assert.match(fs.readFileSync(output, 'utf8'), test.pattern, 'Missing file witness');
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
