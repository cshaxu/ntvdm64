import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { verifyCommandExitStatus } from './Verify-CommandExitStatus.mjs';

const { Case, RuntimeRoot, Observer, LogRoot, LogPrefix, Iterations = '4', Modes, Cases } =
    fixtureOptions(['Case', 'RuntimeRoot', 'Observer', 'LogRoot'], ['LogPrefix', 'Iterations', 'Modes', 'Cases']);
assert(['cold-start', 'window-input', 'typeahead'].includes(Case), 'Unknown command observation case');
const iterations = Number(Iterations);
assert(Number.isInteger(iterations) && iterations >= 1 && iterations <= 100, 'Iterations must be 1 through 100');
if (Case === 'cold-start') assert.match(LogPrefix ?? '', /^[a-z0-9-]+$/i, 'Cold starts require a valid log prefix');
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(LogRoot)]);
const observer = fs.realpathSync(Observer);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const env = { ...process.env, ...privateDesktop };

const results = [];
// Every launch retires its own processes before the next case, including
// the expected Caps rejection. Only the immutable package is shared.
await withPhysicalRuntimeStage(RuntimeRoot, observer, async root => {
    function observe(prefix, name, options = env, ExpectCapsRejection = false) {
        return verifyCommandExitStatus({ Observer: observer, PackageRoot: root, LogRoot: out,
            LogPrefix: prefix, Cases: name, ExpectCapsRejection, env: options, ManifestPath: path.join(out, prefix + '.manifest.json') });
    }
    if (Case === 'cold-start') {
        for (let iteration = 1; iteration <= iterations; ++iteration) {
            for (const name of ['direct-mem', 'mem', 'native-zero']) {
                results.push(...await observe(LogPrefix + '-' + iteration + '-' + name, name));
            }
        }
        console.log('PASS ' + results.length + ' isolated cold starts');
    } else if (Case === 'typeahead') {
        const modes = (Modes ?? 'Console,Window').split(',');
        const names = (Cases ?? 'nested-mem-typeahead,dos-native-typeahead').split(',');
        assert(new Set(modes).size === modes.length && modes.every(mode => ['Console', 'Window'].includes(mode)), 'Invalid typeahead modes');
        assert(new Set(names).size === names.length && names.every(name =>
            ['nested-mem-typeahead', 'dos-native-typeahead'].includes(name)), 'Invalid typeahead cases');
        for (const key of ['MVDM_OBSERVER_MILESTONE_INPUT', 'MVDM_OBSERVER_WINDOW_INPUT',
            'MVDM_OBSERVER_AFTER_FIRST_LINE_EVENT', 'MVDM_OBSERVER_WAIT_PROMPT_AFTER_FIRST_LINE']) delete env[key];
        env.MVDM_OBSERVER_SHORT_HISTORY = 'blank';
        env.MVDM_OBSERVER_TYPEAHEAD = '1';
        writeJson(path.join(out, 'inputs.json'), { observer: hashFile(observer) });
        const timings = [];
        try {
            for (const mode of modes) {
                const prefix = mode.toLowerCase() + '-typeahead';
                const options = { ...env };
                if (mode === 'Window') options.MVDM_OBSERVER_WINDOW_INPUT = '1';
                const started = Date.now();
                let passed = false;
                try {
                    const summary = await verifyCommandExitStatus({ Observer: observer, PackageRoot: root, LogRoot: out,
                        ManifestPath: path.join(out, prefix + '-manifest.json'), LogPrefix: prefix, Cases: names.join(','),
                        XpGuestMedia: '1', ObservationTimeoutMs: '60000', env: options });
                    assert.deepEqual(summary.map(row => row.Case).sort(), [...names].sort(), 'Typeahead case coverage');
                    assert(summary.every(row => row.Actual === row.Expected), 'Incorrect typeahead case verdict');
                    results.push(...summary.map(row => ({ mode, ...row })));
                    passed = true;
                } finally {
                    timings.push({ Mode: mode, Passed: passed, ElapsedMs: Date.now() - started });
                }
            }
        } finally {
            writeJson(path.join(out, 'timings.json'), timings);
        }
    } else {
        writeJson(path.join(out, 'inputs.json'), { path: observer, sha256: hashFile(observer) });
        Object.assign(env, { MVDM_OBSERVER_WINDOW_INPUT: '1', MVDM_OBSERVER_MILESTONE_INPUT: '1' });
        delete env.MVDM_OBSERVER_SHORT_HISTORY;
        delete env.MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC;
        for (const mode of ['caps-negative', 'normal']) {
            const negative = mode === 'caps-negative';
            const options = { ...env };
            if (negative) options.MVDM_OBSERVER_WINDOW_CAPS_DIAGNOSTIC = '1';
            await observe(mode, 'native-zero', options, negative);
            const report = path.join(out, mode + '-native-zero.txt');
            const record = fs.readFileSync(report, 'utf8');
            const screen = fs.readFileSync(report + '.console.txt', 'utf8');
            if (negative) {
                assert(/^timeout-ms=20000\r?$/m.test(record) && /^scripted-console-input=failed\r?$/m.test(record) &&
                    /^milestone-input=1 milestone-waits=1 /m.test(record) &&
                    /^window-key-message-count=6 window-enter-count=0\r?$/m.test(record) &&
                    /^window-key-failure=none error=0 /m.test(record) &&
                    /^\[\d+\] [A-Za-z]:\\[^>\r\n]*>VER\s*$/m.test(screen), 'Wrong Caps was accepted before Enter');
            } else {
                assert(/^window-key-message-count=\d+ window-enter-count=2\r?$/m.test(record) &&
                    /^scripted-console-input=delivered\r?$/m.test(record), 'Normal Window input did not produce two Enter events');
            }
            results.push({ mode, report, enterEvents: negative ? 0 : 2, input: negative ? 'rejected' : 'delivered' });
            console.log('PASS ' + mode + ' Window input');
        }
    }
}, { retireOwnedUsers: true });
writeJson(path.join(out, 'results.json'), results);
