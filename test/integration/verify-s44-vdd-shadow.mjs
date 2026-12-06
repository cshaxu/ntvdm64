import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { findPackageProcess, pinTestProcess, stopTestPackageProcess } from '../observation/pinned-test-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { withTestInputEvent } from '../observation/test-input-event.mjs';

const args = process.argv.slice(2);
const options = [];
let workerLoss = false;
for (let index = 0; index < args.length; ++index) {
    const name = args[index].toLowerCase();
    if (name === '-workerloss' || name === '--worker-loss') {
        assert(!workerLoss, 'Duplicate worker-loss flag');
        workerLoss = true;
        continue;
    }
    options.push(name === '-entryhookvdd' || name === '--entry-hook-vdd' ? '--vdd' : name, args[++index]);
}
const input = fixtureOptions(['PackageRoot', 'Observer', 'Vdd', 'LogRoot'], ['Case'], options);
const cases = new Map([
    ['startup', ['S44-ENTRY-HOOK-NTVDM.REG', 's44-entry-hook-vdd.dll']],
    ['memory', ['S44-MEMORY-NTVDM.REG', 's44-memory-vdd.dll']],
    ['terminate', ['S44-TERMINATE-NTVDM.REG', 's44-terminate-vdd.dll']],
    ['multiline', ['S45-VDD-MULTILINE-NTVDM.REG', 's44-entry-hook-vdd.dll']]
]);
const selected = (input.Case ?? 'Startup').toLowerCase();
assert(cases.has(selected) && (!workerLoss || selected === 'startup'), 'Invalid S44 case or worker-loss combination');
const [template, expectedVdd] = cases.get(selected);
const observer = fs.realpathSync(input.Observer);
const vdd = fs.realpathSync(input.Vdd);
assert.equal(path.basename(vdd).toLowerCase(), expectedVdd);
const registryTemplate = path.join(repo, 'test/mvdm-host/fixtures', template);
const logRoot = buildOwnedPath(input.LogRoot);
fs.mkdirSync(logRoot);
const log = name => path.join(logRoot, name);
const read = file => fs.readFileSync(file, 'utf8');
const markers = trace => read(trace).trim().split(/\r?\n/);

function readWorkers(runtime) {
    const receipt = spawnSync('cscript.exe', ['//nologo', path.join(repo, 'test/observation/find-guest-copy-users.js'),
        runtime, String(process.pid), '0'], { encoding: 'utf8', windowsHide: true, timeout: 10000 });
    if (receipt.error) throw receipt.error;
    assert.equal(receipt.status, 0, 'Staged process query failed');
    return receipt.stdout.trim().split(/\r?\n/).filter(Boolean).map(line => {
        const row = /^PID=(\d+) parent=(\d+) image=(.*)$/.exec(line);
        assert(row, 'Malformed staged process row');
        return { pid: Number(row[1]), parent: Number(row[2]), image: row[3] };
    });
}

function assertMem(report, trace) {
    const screen = read(report + '.console.txt');
    assert.match(screen, /bytes total conventional memory/i);
    assert.match(screen, /MS-DOS resident in High Memory Area/i);
    assert.doesNotMatch(screen, /Bad command or filename/i);
    const expected = ['CREATE', 'TERMINATE', 'BLOCK'];
    if (selected === 'memory') expected.push('MEMORY_CYCLE_OK', 'IRQ_CYCLE_OK', 'DMA_CYCLE_OK');
    const actual = markers(trace);
    for (const marker of expected) assert(actual.includes(marker), 'Missing VDD callback: ' + marker);
}

await withPhysicalRuntimeStage(input.PackageRoot, observer, async (runtime, binary) => {
    saveRuntimeManifest(runtime, log('stage-manifest.json'));
    writeJson(log('inputs.json'), [observer, vdd, registryTemplate].map(file => ({ file, sha256: hashFile(file) })));
    const prefix = '"VDD"=hex(7):';
    const original = prefix + '4f,3a,5c,77,69,6e,6e,74,';
    const registration = read(registryTemplate);
    assert(registration.includes(original), 'Missing original fixture root');
    const payload = Buffer.from(runtime, 'ascii').toString('hex').match(/../g).join(',');
    const registry = registration.replaceAll(original, prefix + payload + ',');
    for (const file of [path.join(binary, 'NTVDM.REG'), log('NTVDM.REG')]) fs.writeFileSync(file, registry, 'ascii');

    const observations = [];
    const start = (name, command, trace, gate, text) => {
        const report = log(name + '.txt');
        const observerArgs = [path.join(binary, 'run16.exe'), runtime, report, '--observation-timeout-ms', '20000'];
        const env = { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', S44_VDD_TRACE_PATH: trace };
        delete env.MVDM_OBSERVER_INPUT_GATE;
        if (gate) {
            env.MVDM_OBSERVER_INPUT_GATE = gate.name;
            observerArgs.push('--observe-console-input-text', text);
        }
        const observation = { report, done: false };
        observation.result = runOwned(observer, [...observerArgs, command], {
            cwd: runtime, env, stdout: log(name + '.log'), timeout: 30000
        }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { observation.done = true; });
        observations.push(observation);
        return observation;
    };
    async function exitCode(observation) {
        const end = await observation.result;
        if (end.error) throw end.error;
        assert.equal(end.receipt.exit, 0, 'Observer failed: ' + observation.report);
        const record = read(observation.report);
        assert.match(record, /^result=exited\r?$/m, 'No natural launcher exit');
        const exit = /^exit=0x([0-9a-f]+)\r?$/im.exec(record);
        assert(exit, 'Missing launcher exit code');
        return Number.parseInt(exit[1], 16);
    }
    async function waitPrompt(observation) {
        const snapshot = observation.report + '.pre-input-console.txt.console.txt';
        const deadline = Date.now() + 16000;
        do {
            if (fs.existsSync(snapshot) && read(snapshot).split(/\r?\n/).some(line =>
                line.replace(/^\[\d+\]\s*/, '').toLowerCase().startsWith(runtime.toLowerCase() + '>'))) return;
            if (observation.done) break;
            await delay(50);
        } while (Date.now() < deadline);
        throw new Error('No held COMMAND prompt: ' + snapshot);
    }
    function pair() {
        const rows = readWorkers(runtime);
        const worker = findPackageProcess(rows, binary, 'ntvdm.exe');
        const broker = findPackageProcess(rows, binary, 'ntsrv.exe');
        assert.equal(worker.parent, broker.pid, 'Worker was not created by the staged broker');
        return { worker, broker };
    }

    const trace = log('startup-vdd.txt');
    let pinnedBroker;
    let pinnedWorker;
    try {
        if (!workerLoss) {
            const startup = start('startup-mem', 'MEM.EXE', trace);
            assert.equal(await exitCode(startup), 0);
            if (selected === 'terminate') {
                assert.deepEqual(markers(trace), ['CREATE', 'TERMINATE_VDM_REQUEST']);
                const rows = readWorkers(runtime);
                const broker = findPackageProcess(rows, binary, 'ntsrv.exe');
                assert.match(read(startup.report), new RegExp('^direct-child pid=' + broker.pid + ' name=ntsrv\\.exe ', 'm'));
                assert(!rows.some(row => row.image.toLowerCase() === path.join(binary, 'ntvdm.exe').toLowerCase()));
                assert.doesNotMatch(read(startup.report + '.console.txt'), /bytes total conventional memory/i);
                console.log('S44_VDD_TERMINATE_END_TO_END_OK');
            } else {
                assertMem(startup.report, trace);
                console.log('S44_VDD_SHADOW_END_TO_END_OK');
            }
            return;
        }

        const before = await withTestInputEvent(observer, async gate => {
            const loss = start('before-loss', 'COMMAND.COM', trace, gate, 'exit\r');
            await waitPrompt(loss);
            const live = pair();
            assert(markers(trace).includes('CREATE'), 'VDD was not enrolled before worker loss');
            pinnedBroker = await pinTestProcess(observer, live.broker.pid, live.broker.image, log('broker.txt'));
            pinnedWorker = await pinTestProcess(observer, live.worker.pid, live.worker.image, log('worker.txt'));
            const stale = { ...pinnedWorker, created: '0000000000000000' };
            assert.equal((await stopTestPackageProcess(observer, runtime, 'worker', stale, log('stale-identity.txt'))).exit, 65);
            assert.equal((await stopTestPackageProcess(observer, runtime, 'broker', pinnedWorker, log('wrong-image.txt'))).exit, 65);
            assert(pinnedWorker.alive(), 'Rejected control terminated the test worker');
            assert.equal((await stopTestPackageProcess(observer, runtime, 'worker', pinnedWorker, log('inject-loss.txt'))).exit, 0);
            assert.equal(await pinnedWorker.exit(), 1223);
            await gate.release();
            assert.equal(await exitCode(loss), 1067, 'Worker loss must return 1067');
            return live;
        });
        const restartTrace = log('restart-vdd.txt');
        await withTestInputEvent(observer, async gate => {
            const recovery = start('restart-mem', 'COMMAND.COM', restartTrace, gate, 'mem.exe\rexit\r');
            await waitPrompt(recovery);
            const after = pair();
            assert(pinnedBroker.alive() && after.broker.pid === before.broker.pid, 'Original broker did not survive');
            assert.notEqual(after.worker.pid, before.worker.pid);
            writeJson(log('worker-lifecycle.json'), {
                broker: before.broker.pid, lostWorker: before.worker.pid, replacementWorker: after.worker.pid
            });
            await gate.release();
            assert.equal(await exitCode(recovery), 1, 'Expected normal interactive COMMAND exit');
            assertMem(recovery.report, restartTrace);
        });
        console.log('S44_VDD_WORKER_LOSS_END_TO_END_OK');
    } finally {
        await Promise.all(observations.map(observation => observation.result));
        await pinnedWorker?.close();
        await pinnedBroker?.close();
    }
}, { freshPackageIdentity: true, testFiles: [vdd], retireOwnedUsers: true });
