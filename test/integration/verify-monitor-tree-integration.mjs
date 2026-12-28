import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { pinTestProcess } from './observation/pinned-test-process.mjs';
import { requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { signalTestEvent, waitTestEvent, withTestEventGroup, withTestInputEvent } from './observation/test-input-event.mjs';

const { Observer, MonitorRpc, PackageRoot, LogRoot,
    GuiProbe = path.join(repo, 'build/.ninja/msvc-x86-release/worker/native-gui-startup-probe.exe') } =
    fixtureOptions(['Observer', 'MonitorRpc', 'PackageRoot', 'LogRoot'], ['GuiProbe']);
const observer = fs.realpathSync(Observer);
const monitorSource = fs.realpathSync(MonitorRpc);
const guiSource = fs.realpathSync(GuiProbe);
const evidence = freshEvidence('LogRoot', ['--log-root', LogRoot]);
const out = name => path.join(evidence, name);
const read = file => fs.readFileSync(file, 'utf8');
requirePrivateDesktop(observer, out('environment.txt'));
writeJson(out('inputs.json'), [observer, monitorSource, guiSource].map(file => ({ Path: file, Hash: hashFile(file) })));

function bounded(promise, timeout, message) {
    const timer = new AbortController();
    return Promise.race([promise, delay(timeout, undefined, { signal: timer.signal }).then(() => {
        throw new Error(message);
    })]).finally(() => timer.abort());
}

await withPhysicalRuntimeStage(PackageRoot, observer, (stage, binary) =>
    withTestInputEvent(observer, nativeGate => withTestEventGroup(observer, ['ready', 'release'], async guiGate => {
        saveRuntimeManifest(stage, out('stage-manifest.json'));
        const launcher = path.join(binary, 'run16.exe');
        const monitor = path.join(binary, path.basename(monitorSource));
        const guiImage = path.join(binary, path.basename(guiSource));
        const env = Object.fromEntries(Object.entries(process.env).filter(([name]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(name)));
        Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            ...privateDesktop, MVDM_OBSERVER_SHORT_HISTORY: '1', MVDM_OBSERVER_MILESTONE_INPUT: '1' });
        const running = [];
        const pins = [];
        const controller = new AbortController();

        function observe(name, target, text) {
            const report = out(name + '.txt');
            const options = [launcher, stage, report, ...target, '--observation-timeout-ms', '45000'];
            if (text) options.push('--observe-console-input-text', text);
            const process = runOwned(observer, options, { cwd: stage, env: text ? { ...env, MVDM_OBSERVER_INPUT_GATE: nativeGate.name } : env,
                stdout: report + '.stdout', stderr: report + '.stderr', signal: controller.signal, timeout: 55000
            }).then(receipt => ({ receipt }), error => ({ error }));
            running.push(process);
            return { process, report };
        }
        function one(rows, filter, description) {
            const matches = rows.filter(filter);
            assert.equal(matches.length, 1, description);
            return matches[0];
        }
        async function complete(witness, code, timeout) {
            const { receipt, error } = await bounded(witness.process, timeout, 'Observed launcher did not return: ' + witness.report);
            if (error) throw error;
            assert.equal(receipt.exit, 0, 'Observer did not complete: ' + witness.report);
            const record = read(witness.report);
            assert.match(record, /^result=exited\r?$/m);
            assert.match(record, new RegExp('^exit=0x' + code.toString(16).padStart(8, '0') + '\\r?$', 'mi'));
        }
        let sequence = 0;
        async function waitTree(predicate) {
            const deadline = Date.now() + 12000;
            do {
                const prefix = out('snapshot-' + (++sequence));
                const result = await runOwned(monitor, ['--tree-json'], {
                    cwd: stage, stdout: prefix + '.json', stderr: prefix + '.err', timeout: 8000
                });
                if (result.exit === 0) {
                    const rows = JSON.parse(read(prefix + '.json'));
                    if (predicate(rows)) return rows;
                }
                await delay(100);
            } while (Date.now() < deadline);
            throw new Error('Expected authenticated tree state did not arrive');
        }
        async function pin(row, image, label) {
            const held = await pinTestProcess(observer, row.pid, path.join(binary, image), out(label + '-handle.txt'));
            pins.push(held);
            return held;
        }
        async function close(category, node, label, failure = 0) {
            const errors = out(label + '.close.err');
            const result = await runOwned(monitor, ['--close-node', String(category), String(node.pid)], {
                cwd: stage, stdout: out(label + '.close.txt'), stderr: errors, timeout: 18000
            });
            if (failure) {
                assert.notEqual(result.exit, 0, 'Expected a refusal: ' + label);
                assert.match(read(errors), new RegExp('^TerminateWorker pid=' + node.pid + ' error=' + failure + '\\r?$', 'm'));
            } else assert.equal(result.exit, 0, 'Actual node close failed: ' + label);
        }
        const worker = kind => row => row.category === 2 && row.kind === kind;
        try {
            const dos = observe('dos', [path.join(binary, 'COMMAND.COM')]);
            let rows = await waitTree(list => list.filter(row => worker(0)(row) && row.depth === 1).length === 1);
            const dosWorker = one(rows, worker(0), 'Expected one DOS worker');
            const dosRoot = one(rows, row => row.key === dosWorker.parent && row.category === 1, 'Missing authoritative DOS frontend');
            const dosProcess = await pin(dosWorker, 'ntvdm.exe', 'dos');
            const dosFrontend = await pin(dosRoot, 'ntcon.exe', 'dos-frontend');

            const native = observe('native', [path.join(process.env.SystemRoot, 'SysWOW64/cmd.exe'), '/d', '/k'],
                'echo TREE-INDEPENDENT-OK\rexit /b 23\r');
            rows = await waitTree(list => list.filter(row => worker(2)(row) && row.depth === 1).length === 1);
            const nativeWorker = one(rows, worker(2), 'Expected one I386 native worker');
            const nativeRoot = one(rows, row => row.key === nativeWorker.parent && row.category === 1, 'Missing native frontend');
            assert.notEqual(dosRoot.key, nativeRoot.key, 'Independent consoles share a root');
            const nativeProcess = await pin(nativeWorker, 'ntvwm.exe', 'native');
            const nativeFrontend = await pin(nativeRoot, 'ntcon.exe', 'native-frontend');

            observe('wow', [path.join(stage, 'WINMINE.EXE')]);
            rows = await waitTree(list => list.filter(row => worker(1)(row) && row.depth === 0).length === 1);
            const wowWorker = one(rows, worker(1), 'Expected separate WOW worker');
            const wowProcess = await pin(wowWorker, 'ntvdm.exe', 'wow');
            rows = await waitTree(list => list.some(row => row.category === 3 && row.parent === wowWorker.key));
            for (const task of rows.filter(row => row.category === 3)) {
                assert(task.pid === 0 && task.depth === 1 && [0, 1].includes(task.actions) && task.image,
                    'WOW task identity projection is invalid');
            }

            const gui = observe('gui', [guiImage, guiGate.slice('Local\\'.length)]);
            assert(waitTestEvent(observer, guiGate, 'ready', 12000), 'Detached GUI did not reach its real target');
            await complete(gui, 0, 10000);
            rows = await waitTree(list => list.filter(row => row.category === 4).length === 1);
            const guiTarget = one(rows, row => row.category === 4, 'Expected one detached GUI');
            assert(guiTarget.depth === 0 && guiTarget.actions === 0 && /^0+:0:0:0+$/.test(guiTarget.parent), 'GUI is not detached and read-only');
            const guiProcess = await pin(guiTarget, path.basename(guiImage), 'gui');
            writeJson(out('mixed-tree.json'), rows);

            await close(1, dosRoot, 'dos-root');
            // A requested console close drains the worker while its frontend is
            // alive. Losing a worker unexpectedly is a separate broker fault.
            const [frontendExit, workerExit] = await bounded(Promise.all([dosFrontend.exit(), dosProcess.exit()]),
                5000, 'DOS root close did not retire frontend and worker');
            assert.equal(frontendExit, 0, 'Managed DOS frontend did not close normally');
            assert.equal(workerExit, 0xff, 'Unexpected NTVDM console shutdown code');
            await complete(dos, 0, 10000);
            assert([nativeProcess, nativeFrontend, wowProcess, guiProcess].every(held => held.alive()), 'DOS root close ended an unrelated identity');
            rows = await waitTree(list => !list.some(row => row.key === dosRoot.key || row.key === dosWorker.key));
            one(rows, row => row.key === wowWorker.key, 'WOW worker disappeared after unrelated DOS close');

            await close(4, guiTarget, 'gui-target', 50);
            assert([nativeProcess, wowProcess, guiProcess].every(held => held.alive()), 'Read-only close affected a live target');
            signalTestEvent(observer, guiGate, 'release');
            assert.equal(await bounded(guiProcess.exit(), 5000, 'Detached GUI did not finish'), 37);
            await nativeGate.release();
            await complete(native, 23, 15000);
            assert.match(read(native.report + '.console.txt'), /^\[\d+\] TREE-INDEPENDENT-OK\s*$/m);
            assert(wowProcess.alive(), 'WOW followed unrelated native completion');
            writeJson(out('result.json'), { passed: true, dosExit: 0, frontendExit, workerExit, guiStartupExit: 0, guiRefusal: 50, guiExit: 37, nativeExit: 23,
                wowSurvived: true, dosFrontend: dosRoot.pid, nativeFrontend: nativeRoot.pid, guiPid: guiTarget.pid, wowPid: wowWorker.pid });
            console.log('PASS real DOS frontend close/prune, independent CMD verification, detached GUI refusal and WOW survival');
        } finally {
            signalTestEvent(observer, guiGate, 'release');
            await nativeGate.release();
            controller.abort();
            await Promise.all(running);
            await Promise.all(pins.map(held => held.close()));
            const deadline = Date.now() + 5000;
            while (runtimePackageUsers(observer, stage).split(/\r?\n/).some(line =>
                line.split('\t')[1]?.toLowerCase() === guiImage.toLowerCase())) {
                assert(Date.now() < deadline, 'Detached GUI failed to retire after release');
                await delay(100);
            }
        }
    })), { testFiles: [monitorSource, guiSource], testBesideBinary: true,
    replaceTestFiles: true, retireOwnedUsers: true });
