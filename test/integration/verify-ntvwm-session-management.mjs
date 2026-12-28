import { privateDesktop } from '../support/integration-process.mjs';
import { shortSlot } from '../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, hashFile, runOwned, writeJson } from '../support/fixture-process.mjs';
import { assertNoConflictingPackageBroker, inspectPhysicalRuntimeStage, packageBinaryRoot, verifiedPackageManifest,
    retirePhysicalRuntimeUsers, runtimePackageUsers, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { Observer, MonitorRpc, PackageRoot, ProcessPackageRoot = PackageRoot, LogRoot, LogPrefix,
    TwoSessions = '0', TaskTrace = '0', Mode = 'worker-close' } = fixtureOptions(
    ['Observer', 'MonitorRpc', 'PackageRoot', 'LogRoot', 'LogPrefix'], ['ProcessPackageRoot', 'TwoSessions', 'TaskTrace', 'Mode']);
assert(/^[01]$/.test(TwoSessions) && /^[01]$/.test(TaskTrace), 'Switch options require 0 or 1');
assert(['worker-close', 'worker-loss', 'frontend-loss', 'frontend-close'].includes(Mode), 'Unknown session management mode');
assert(/^[a-z0-9-]+$/i.test(LogPrefix), 'Invalid log prefix');
const prefix = buildOwnedPath(path.join(LogRoot, LogPrefix));
const observer = fs.realpathSync(Observer);
const inputMonitor = fs.realpathSync(MonitorRpc);
const source = fs.realpathSync(ProcessPackageRoot);
const launch = packageBinaryRoot(fs.realpathSync(PackageRoot));
const physical = packageBinaryRoot(source);
for (const name of ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvwm.exe']) {
    assert.equal(hashFile(path.join(launch, name)), hashFile(path.join(physical, name)), 'Candidate differs: ' + name);
}

async function runSessions(root, binary) {
    const monitor = path.join(binary, path.basename(inputMonitor));
    const launcher = path.join(binary, 'run16.exe');
    const env = { ...process.env, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        ...privateDesktop };
    for (const key of ['MVDM_OBSERVER_OWN_JOB', 'MVDM_OBSERVER_HOLD_INPUT', 'MVDM_OBSERVER_INPUT_GATE', 'MVDM_OBSERVER_WINDOW_INPUT']) {
        delete env[key];
    }
    const controller = new AbortController();
    const sessions = [];
    const ownedWorkers = new Set();
    const outputs = [];
    let index = 0;
    let pinned;

    async function rpc(args, suffix) {
        const report = prefix + '-' + suffix + '-' + (++index) + '.txt';
        const result = await runOwned(monitor, args, { cwd: binary, env, stdout: report,
            stderr: report + '.stderr', timeout: 18000 });
        return { exit: result.exit, text: fs.readFileSync(report, 'utf8') };
    }

    function start(suffix, hold = false) {
        const report = prefix + suffix + '.txt';
        assert(!fs.existsSync(report) && !fs.existsSync(report + '.release'), 'Use fresh session evidence');
        const args = [launcher, root, report, 'cmd.exe', '/d', '/k', '--observation-timeout-ms', '25000'];
        if (hold) args.push('--observe-console-input-text', 'echo ISOLATED-SESSION-OK\rexit /b 23\r');
        const child = { report, done: false };
        child.finish = runOwned(observer, args, { cwd: root, stdout: report + '.stdout', stderr: report + '.stderr',
            env: hold ? { ...env, MVDM_OBSERVER_HOLD_INPUT: '1' } : env, signal: controller.signal, timeout: 45000 })
            .then(result => ({ result }), error => ({ error })).finally(() => { child.done = true; });
        sessions.push(child);
        return child;
    }

    function liveImages(name) {
        const expected = path.join(binary, name).toLowerCase();
        return runtimePackageUsers(observer, root).split(/\r?\n/).filter(Boolean).map(line => {
            const [pid, image] = line.split('\t');
            return { pid: Number(pid), image };
        }).filter(row => row.image?.toLowerCase() === expected).map(row => row.pid);
    }

    async function trace(worker, suffix) {
        const observed = await rpc(['--trace-json', String(worker)], suffix);
        if (observed.exit !== 0) return undefined;
        const nodes = JSON.parse(observed.text).nodes.filter(node => node.relation === 1);
        if (nodes.length !== 1) return undefined;
        const [node] = nodes;
        assert(node.node && node.parent === 0 && node.source === 1 && /(?:^|\\)cmd\.exe$/i.test(node.image),
            'Management trace did not identify the actual Direct CMD');
        return node.pid;
    }

    async function waitPair(child, exclude, tag) {
        const deadline = Date.now() + 12000;
        while (!child.done && Date.now() < deadline) {
            const active = liveImages('ntvwm.exe').filter(pid => pid !== exclude);
            if (active.length === 1) {
                const [worker] = active;
                ownedWorkers.add(worker);
                const target = await trace(worker, 'identify-' + tag);
                if (target) return { worker, target };
            }
            await delay(75);
        }
        throw new Error('Owned NTVWM/CMD pair did not start: ' + tag);
    }

    async function checkTrace(pair, tag) {
        const before = await rpc(['--tree-json'], 'tree-before-' + tag);
        assert.equal(before.exit, 0, 'Pre-trace management tree failed');
        assert.equal(await trace(pair.worker, 'trace-' + tag), pair.target);
        const after = await rpc(['--tree-json'], 'tree-after-' + tag);
        assert.equal(after.exit, 0, 'Post-trace management tree failed');
        assert.equal(after.text, before.text, 'Trace query changed the management tree');
    }

    async function close(worker) {
        const result = await rpc(['--terminate', String(worker)], 'close');
        assert.equal(result.exit, 0, 'Management RPC rejected the close request');
    }

    function live(pid) {
        try { return process.kill(pid, 0); }
        catch (error) { if (error.code === 'ESRCH') return false; throw error; }
    }

    async function waitPin(phase) {
        const deadline = Date.now() + 7000;
        while (!fs.existsSync(pinned.report + '.' + phase)) {
            assert(!pinned.done && Date.now() < deadline, 'Session process holder did not reach ' + phase);
            await delay(35);
        }
    }

    async function pinSession(pair, frontend) {
        const report = prefix + '-held';
        pinned = { report, done: false };
        pinned.finish = runOwned(observer, ['--hold-test-session', root, String(pair.worker), String(pair.target),
            String(frontend), Mode, report], {
            cwd: root, env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 50000
        }).then(result => ({ result }), error => ({ error })).finally(() => { pinned.done = true; });
        await waitPin('ready');
    }

    async function act(pair, frontend) {
        if (Mode === 'worker-close') return close(pair.worker);
        if (Mode === 'frontend-close') {
            const result = await rpc(['--close-node', '1', String(frontend)], 'close-frontend');
            assert.equal(result.exit, 0, 'Management RPC rejected the frontend close request');
        } else {
            fs.writeFileSync(pinned.report + '.inject', '', { flag: 'wx' });
            await waitPin('injected');
        }
    }

    async function completed(child) {
        const outcome = await child.finish;
        if (outcome.error) throw outcome.error;
        assert.equal(outcome.result.exit, 0, 'Observer failed: ' + child.report);
        const text = fs.readFileSync(child.report, 'utf8');
        assert.match(text, /^result=exited\r?$/m, 'Observer timeout is not completion');
        const exit = /^exit=0x([0-9a-f]+)\r?$/mi.exec(text);
        assert(exit, 'Missing actual launcher exit');
        return { code: parseInt(exit[1], 16), text };
    }

    try {
        const first = start('');
        const pair = await waitPair(first, undefined, 'first');
        if (TaskTrace === '1') await checkTrace(pair, 'first');
        let frontend = 0;
        if (Mode.startsWith('frontend-')) {
            const owners = liveImages('ntcon.exe');
            assert.equal(owners.length, 1, 'Expected one owned frontend before isolation launch');
            [frontend] = owners;
        }
        if (Mode !== 'worker-close') await pinSession(pair, frontend);
        let second, other;
        if (TwoSessions === '1') {
            second = start('-other', true);
            other = await waitPair(second, pair.worker, 'second');
            assert(pair.target !== other.target, 'Independent CMD process required');
            if (TaskTrace === '1') {
                await checkTrace(other, 'second');
                await checkTrace(pair, 'first-isolated');
            }
        }
        await act(pair, frontend);
        const firstResult = await completed(first);
        assert(firstResult.code !== 0, 'Explicit close unexpectedly reported success');
        if (Mode === 'worker-loss') {
            assert.equal(firstResult.code, 1067, 'Lost worker must return 1067');
            assert(!live(pair.worker) && live(pair.target), 'Lost worker must leave its attached CMD alive');
        } else {
            const deadline = Date.now() + 5000;
            while (live(pair.worker) || live(pair.target) || (frontend && live(frontend))) {
                assert(Date.now() < deadline, 'Acknowledged close did not retire the selected processes');
                await delay(50);
            }
        }
        outputs.push({ ...pair, exit: firstResult.code, mode: Mode, frontend,
            targetSurvived: Mode === 'worker-loss' });
        if (second) {
            assert(!second.done && liveImages('ntvwm.exe').includes(other.worker) && live(other.target), 'Closing first session ended the second');
            fs.writeFileSync(second.report + '.release', '', { flag: 'wx' });
            const result = await completed(second);
            assert.equal(result.code, 23, 'Independent CMD lost its exit status');
            assert.match(result.text, /^scripted-console-input=delivered\r?$/m);
            assert.match(fs.readFileSync(second.report + '.console.txt', 'utf8'), /^\[\d+\] ISOLATED-SESSION-OK[ \t]*\r?$/m,
                'Independent CMD did not execute input');
            outputs.push({ ...other, exit: result.code });
        }
        writeJson(prefix + '-sessions.json', outputs);
        console.log('PASS session management ' + Mode + (second ? ', independent CMD input and exit 23' : ''));
    } finally {
        // Only management-authorized workers from this physical stage are
        // closed. A successful observer exit is never manufactured here.
        try {
            for (const worker of liveImages('ntvwm.exe').filter(pid => ownedWorkers.has(pid))) {
                try { await close(worker); } catch (error) { console.error(error.message); }
            }
        } finally {
            controller.abort();
            try {
                if (pinned && !pinned.done) fs.writeFileSync(pinned.report + '.cleanup', '', { flag: 'wx' });
            } finally {
                await Promise.all(sessions.map(child => child.finish));
                if (pinned) {
                    const outcome = await pinned.finish;
                    if (outcome.error) throw outcome.error;
                    assert.equal(outcome.result.exit, 0, 'Held session processes did not clean up');
                }
            }
        }
    }
}

if (shortSlot.test(source)) {
    const stage = inspectPhysicalRuntimeStage(source);
    const sibling = path.join(physical, path.basename(inputMonitor));
    const broker = path.join(physical, 'ntsrv.exe');
    assert.equal(inputMonitor.toLowerCase(), sibling.toLowerCase(), 'Monitor must belong to the selected stage');
    verifiedPackageManifest(source);
    assert.equal(hashFile(sibling), hashFile(inputMonitor), 'Monitor image changed');
    assertNoConflictingPackageBroker(observer, broker);
    assert.equal(runtimePackageUsers(observer, source), '', 'Existing stage user; no test ownership');
    try {
        await runSessions(source, physical);
    } finally {
        if (runtimePackageUsers(observer, source)) retirePhysicalRuntimeUsers(stage, observer);
    }
} else {
    await withPhysicalRuntimeStage(source, observer, runSessions,
        { testFiles: [inputMonitor], testBesideBinary: true, replaceTestFiles: true,
            retireOwnedUsers: true });
}
