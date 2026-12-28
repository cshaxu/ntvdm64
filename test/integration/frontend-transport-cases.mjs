import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo } from '../support/fixture-process.mjs';
import { unitProductRoot } from '../support/unit/unit-targets.mjs';

const frontend = 'msvc-x64-release/frontend';
const worker = path.basename(unitProductRoot('x86')) + '/worker';
// Native component contracts. Nonzero expected exits identify close branches.
export const transportCases = [
    { name: 'console-frontend-test', family: frontend, privateDesktop: true, witness: 'snapshot geometry' },
    { name: 'console-frontend-test', family: worker, suffix: 'x86', privateDesktop: true, witness: 'snapshot geometry' },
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
        exit: 'c000013a', witness: 'original-shape close callback PASS close join timed out' },
    { name: 'frontend-text-handoff-test', family: frontend, pattern: /^FRONTEND-TEXT-HANDOFF checks=[1-9]\d* failures=0\b/m },
    { name: 'frontend-window-keyboard-test', family: frontend, arg: '--cooked' },
    { name: 'frontend-window-controller-test', family: frontend, privateDesktop: true },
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
    { name: 'console-channel-lifetime-test', family: frontend, suffix: 'management', arg: '--management-return', allocatesConsole: true, privateDesktop: true,
        pattern: /^PASS management return restores mode, closes CAI, rejects late owner\/video and permits terminal disposal\r?$/m },
    { name: 'monitor-layout-test', family: 'msvc-x64-release/monitor', witness: 'monitor input-mode restoration cases=6' }
];

export const transportTargets = {};
for (const { family, name } of transportCases) {
    const targets = transportTargets[path.basename(family)] ??= [];
    if (!targets.includes(name + '.exe')) targets.push(name + '.exe');
}

export function transportInputs(builds = fs.realpathSync(path.join(repo, 'build/.ninja'))) {
    const files = new Set(transportCases.map(({ family, name }) => path.join(builds, family, name + '.exe')));
    return [...files].map(file => ({ path: file, sha256: hashFile(file) }));
}
