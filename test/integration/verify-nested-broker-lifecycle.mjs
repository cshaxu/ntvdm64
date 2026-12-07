import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { pinTestProcess, processCommandRowsForImage, stopTestPackageProcess,
    testProcessDescendants } from '../observation/pinned-test-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { withTestInputEvent } from '../observation/test-input-event.mjs';

const { Observer, PackageRoot, OutputRoot, Case, WorkerWindowObserver } =
    fixtureOptions(['PackageRoot', 'OutputRoot'], ['Observer', 'Case', 'WorkerWindowObserver']);
const windowObserver = WorkerWindowObserver ? fs.realpathSync(WorkerWindowObserver) : undefined;
const cases = {
    normal: { status: 0 },
    worker: { victim: 'worker', status: 1067 },
    'worker-interactive': { victim: 'worker', status: 1067, interactive: true },
    launcher: { victim: 'inner', status: 0xffffffff, retainWorker: true },
    'launcher-interactive': { victim: 'inner', status: 0xffffffff, interactive: true, retainWorker: true },
    broker: { victim: 'broker', status: 6, shellStatus: 0xc000013a },
    'root-launcher': { victim: 'root', status: 1067, endRoot: true },
    'root-target': { victim: 'outerShell', status: 1067, endRoot: true },
    'middle-target': { victim: 'middleShell', middle: true, interactive: true },
    'middle-launcher': { victim: 'middle', middle: true, interactive: true },
    'middle-target-input': { victim: 'middleShell', middle: true, interactive: true, inputWithDos: true },
    'middle-launcher-input': { victim: 'middle', middle: true, interactive: true, inputWithDos: true }
};
const selection = Case?.split(',') ?? Object.keys(cases);
assert(selection.every(name => Object.hasOwn(cases, name)) && new Set(selection).size === selection.length, 'Unknown or repeated nested case');
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/msvc-x64-release/message-probes/console-startup-observer.exe'));
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));

const unexpected = 0xffffffff;
const sameImage = (row, image) => row.image.toLowerCase() === image.toLowerCase();
function one(rows, predicate, name) {
    const found = rows.filter(predicate);
    assert.equal(found.length, 1, 'Expected exactly one ' + name);
    return found[0];
}

async function runCase(stage, bin, name, gate) {
    const test = cases[name];
    const log = suffix => path.join(out, name + '-' + suffix);
    const system = path.join(process.env.SystemRoot, 'System32');
    const cmd = path.join(system, 'cmd.exe'), launcher = path.join(bin, 'run16.exe');
    const report = log('observer.txt');
    const prompt = report + '.pre-input-console.txt.console.txt';
    saveRuntimeManifest(stage, log('manifest.json'));
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
    Object.assign(env, { PATH: bin + ';' + system, TEMP: stage, TMP: stage, MVDM_OBSERVER_PRIVATE_DESKTOP: '1',
        MVDM_OBSERVER_SHORT_HISTORY: '1' });
    const controlEnv = { ...env, MVDM_OBSERVER_INPUT_GATE: gate.name };
    if (test.endRoot || test.retainWorker || test.inputWithDos) controlEnv.MVDM_OBSERVER_POST_EXIT_MS = '5000';
    const input = test.interactive ? 'echo NESTED-RECOVERED\rexit /b 23\r' : 'exit\r';
    let observerPid, finished = false;
    const cancel = new AbortController(), handles = {}, exits = {};
    const args = [launcher, stage, report, cmd, '/d', test.interactive ? '/k' : '/c', 'run16.exe',
        'cmd.exe', '/d', '/c', 'run16.exe', 'COMMAND.COM', '--observation-timeout-ms', '30000',
        '--observe-console-input-text', input];
    const pending = runOwned(observer, args, { cwd: stage, env: controlEnv, stdout: log('stdout'), stderr: log('stderr'),
        onSpawn: pid => { observerPid = pid; }, signal: cancel.signal, timeout: 46000 })
        .then(result => ({ result }), error => ({ error })).finally(() => { finished = true; });
    const timeout = Date.now() + 14000;
    try {
        while (!finished && Date.now() < timeout && !(observerPid && fs.existsSync(prompt) &&
            /[a-z]:\\[^\r\n]*>/i.test(fs.readFileSync(prompt, 'utf8')))) await delay(50);
        assert(!finished && Date.now() < timeout, 'No live nested COMMAND prompt');
        const rows = testProcessDescendants(observerPid);
        const shells = processCommandRowsForImage(cmd).filter(row => rows.some(item => item.pid === row.pid));
        writeJson(log('observed-chain.json'), { rows, shells });
        const launchers = rows.filter(row => sameImage(row, launcher));
        assert.equal(launchers.length, 3, 'Unexpected number of launchers');
        assert.equal(shells.length, 2, 'Unexpected number of native shells');
        const outerShell = one(shells, row => /\brun16(?:\.exe)?\s+cmd(?:\.exe)?\s/i.test(row.commandLine), 'outer CMD');
        const middleShell = one(shells, row => row.pid !== outerShell.pid, 'middle CMD');
        const middle = one(launchers, row => row.parent === outerShell.pid, 'middle launcher');
        const inner = one(launchers, row => row.parent === middleShell.pid, 'inner launcher');
        const root = one(launchers, row => row.pid !== middle.pid && row.pid !== inner.pid, 'root launcher');
        const worker = one(rows, row => sameImage(row, path.join(bin, 'ntvdm.exe')), 'DOS worker');
        const broker = one(rows, row => sameImage(row, path.join(bin, 'ntsrv.exe')), 'broker');
        const chain = { root, outerShell, middle, middleShell, inner, worker, broker };
        writeJson(log('roles.json'), chain);
        for (const [role, row] of Object.entries(chain)) {
            handles[role] = await pinTestProcess(observer, row.pid, row.image, log(role + '.handle'), { watchMs: 24000 });
        }
        function alive(...roles) {
            for (const role of roles) assert(handles[role].alive(), role + ' exited unexpectedly');
        }
        async function wait(role, expect) {
            exits[role] = await handles[role].exit();
            if (expect !== undefined) assert.equal(exits[role], expect, 'Wrong exit for ' + role);
        }
        async function stop(role) {
            const shell = role.endsWith('Shell');
            if (shell) {
                assert(rows.some(row => row.pid === chain[role].parent && sameImage(row, path.join(bin, 'ntvwm.exe'))),
                    'Native CMD has no exact staged carrier');
            }
            const target = ['broker', 'worker'].includes(role) ? role : shell ? 'cmd' : 'launcher';
            const kind = 'chain-' + target;
            const result = await stopTestPackageProcess(observer, stage, kind, handles[role],
                log('stop-' + role), shell ? chain[role].parent : undefined);
            assert.equal(result.exit, 0, 'Could not interrupt ' + role);
        }

        alive(...Object.keys(chain));
        if (test.victim) await stop(test.victim);
        else await gate.release();
        if (test.middle) {
            await wait('middle', unexpected);
            if (test.victim === 'middleShell') await wait('middleShell', unexpected);
            else alive('middleShell');
            await delay(300);
            alive('root', 'outerShell', 'inner', 'worker', 'broker');
            if (!test.inputWithDos) {
                await stop('worker');
                await wait('worker', unexpected);
                await wait('inner', 1067);
            }
        } else {
            const rootStatus = test.endRoot ? unexpected : test.status;
            await wait('inner', test.status);
            await wait('middle', test.status);
            await wait('middleShell', test.shellStatus ?? test.status);
            if (test.interactive) alive('root', 'outerShell');
            else {
                await wait('root', rootStatus);
                await wait('outerShell', test.victim === 'outerShell' ? unexpected : test.shellStatus ?? test.status);
            }
            if (test.retainWorker) {
                await delay(300);
                alive('worker');
            } else await wait('worker', test.victim === 'worker' ? unexpected : test.victim === 'broker' ? test.status : undefined);
            if (test.victim === 'broker') await wait('broker', unexpected);
            else if (!test.endRoot) alive('broker');
        }
        await gate.release();
        if (test.inputWithDos) {
            await Promise.all([wait('inner'), wait('worker')]);
            assert(!finished, 'DOS endpoint retired only after the observer ended');
        }
        const result = await pending;
        if (result.error) throw result.error;
        assert.equal(result.result.exit, 0, 'Observer could not record the final state');
        const rootExit = test.interactive ? 23 : test.endRoot ? unexpected : test.status;
        const record = fs.readFileSync(report, 'utf8');
        const outcome = /^result=([a-z-]+)\r?$/im.exec(record)?.[1];
        const code = /^exit=0x([0-9a-f]{8})\r?$/im.exec(record)?.[1];
        assert.equal(outcome, 'exited', 'Unexpected observer outcome: ' + outcome + ', exit=' + code);
        assert.equal(Number.parseInt(code, 16), rootExit, 'Wrong observed root exit');
        if (test.interactive) {
            assert.match(fs.readFileSync(report + '.console.txt', 'utf8'), /^\[\d+\]\s*NESTED-RECOVERED[ \t]*\r?$/m,
                'Missing actual outer shell recovery output');
            await wait('root', 23);
            await wait('outerShell', 23);
        }
        const mem = log('mem.txt');
        const after = await runOwned(observer, [launcher, stage, mem, path.join(bin, 'MEM.EXE'),
            '--observation-timeout-ms', '20000'], { cwd: stage, env, stdout: log('mem.out'), timeout: 30000 });
        assert.equal(after.exit, 0, 'MEM observer failed after recovery');
        const memReceipt = fs.readFileSync(mem, 'utf8');
        assert(/^result=exited\r?$/m.test(memReceipt) && /^exit=0x00000000\r?$/m.test(memReceipt),
            'Fresh MEM did not complete normally');
        assert.match(fs.readFileSync(mem + '.console.txt', 'utf8'), /bytes available XMS memory/i);
        return { name, rootExit, exits, beforeScopeCleanup: true };
    } catch (error) {
        let windowProbe;
        if (windowObserver && handles.worker?.alive() && observerPid) {
            try {
                windowProbe = await runOwned(windowObserver, [String(handles.worker.pid), 'NTVDMConsoleTest-' + observerPid],
                    { cwd: stage, stdout: log('worker-windows.txt'), timeout: 5000 });
            } catch (probeError) {
                windowProbe = { error: probeError.message };
            }
        }
        writeJson(log('failure.json'), { error: error.message, exits, windowProbe, seen: Object.fromEntries(
            Object.entries(handles).map(([role, handle]) => [role, handle.diagnostics()])) });
        throw error;
    } finally {
        if (!finished) cancel.abort();
        await pending;
        await Promise.all(Object.values(handles).map(handle => handle.close()));
    }
}

const results = [];
for (const name of selection) {
    try {
        const result = await withPhysicalRuntimeStage(PackageRoot, observer, (stage, bin) =>
            withTestInputEvent(observer, gate => runCase(stage, bin, name, gate)),
        { freshPackageIdentity: true, retireOwnedUsers: true });
        results.push({ ...result, passed: true });
        console.log('PASS nested lifecycle ' + name);
    } catch (error) {
        results.push({ name, passed: false, reason: error.message });
        console.error('FAIL nested lifecycle ' + name + ': ' + error.message);
    }
    writeJson(path.join(out, 'results.json'), results);
}
assert(results.every(row => row.passed), 'One or more nested lifecycle cases failed');
