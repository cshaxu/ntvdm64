import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { pinTestProcess, stopTestPackageProcess,
    testProcessDescendants } from './observation/pinned-test-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest } from './observation/runtime-package.mjs';
import { withDosProbeSession } from './dos/probe-session.mjs';
import { withTestInputEvent } from './observation/test-input-event.mjs';

const { Observer, PackageRoot, OutputRoot, Case } = fixtureOptions(['PackageRoot', 'OutputRoot'], ['Observer', 'Case']);
const cases = ['target', 'native-root', 'nested-target', 'nested-launcher', 'nested-control'];
assert(Case === undefined || cases.includes(Case), 'Unknown DOS/native recovery case');
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));

async function runCase(stage, bin, name, gate) {
    const nested = name.startsWith('nested-'), nativeRoot = name === 'native-root';
    const normal = name === 'nested-control', launcherLoss = name === 'nested-launcher';
    const cmd = path.join(system, 'cmd.exe');
    const launcher = path.join(bin, 'run16.exe');
    const log = suffix => path.join(out, name + '-' + suffix);
    const report = log('observer.txt');
    const fixture = path.join(stage, 'tests', nested ? 'NESTLOSS.BAT' : 'NLOSS.BAT');
    const dos = [path.join(bin, 'COMMAND.COM'), '/c', fixture];
    const target = nativeRoot ? [cmd, '/d', '/k', launcher, ...dos] : dos;
    const args = [launcher, stage, report, ...target, '--observation-timeout-ms', '30000'];
    const env = { ...environment, PATH: bin + ';' + system, TEMP: stage, TMP: stage };
    // Observe the target prompt before querying the process tree. The direct
    // target needs the snapshot only, so send no keys before the fault.
    if (!nested) args.push('--observe-console-input-marker', 'S2-NATIVE-WAIT');
    args.push('--observe-console-input-text', nested ? 'exit\r' : nativeRoot ? 'echo OUTER-NATIVE-RECOVERED\rexit /b 23\r' : '');
    if (gate) env.MVDM_OBSERVER_INPUT_GATE = gate.name;
    env.MVDM_OBSERVER_MILESTONE_INPUT = '1';

    let observerPid, ended = false;
    const cancel = new AbortController(), pins = [];
    const pending = runOwned(observer, args, { cwd: stage, env, timeout: 44000, stdout: log('stdout'), stderr: log('stderr'),
        signal: cancel.signal, onSpawn: pid => { observerPid = pid; }
    }).then(result => ({ result }), error => ({ error })).finally(() => { ended = true; });
    const sameImage = (row, file) => row.image.toLowerCase() === file.toLowerCase();
    async function pin(row, role) {
        assert(row, 'Missing process: ' + role);
        const handle = await pinTestProcess(observer, row.pid, row.image, log(role + '.handle'), { watchMs: 27000 });
        pins.push(handle);
        return handle;
    }
    try {
        const marker = nested ? '/c run16.exe COMMAND.COM' : '/k echo S2-NATIVE-WAIT';
        const prompt = report + '.pre-input-console.txt.console.txt';
        const ready = nested ? /[a-z]:\\[^\r\n]*>/i : /S2-NATIVE-WAIT/;
        const deadline = Date.now() + 14000;
        let selected, rows;
        while (!ended && Date.now() < deadline) {
            if (observerPid && fs.existsSync(prompt) && ready.test(fs.readFileSync(prompt, 'utf8'))) {
                rows = testProcessDescendants(observerPid, cmd);
                const candidates = rows.filter(row => sameImage(row, cmd) &&
                    row.commandLine.toLowerCase().includes(marker.toLowerCase()));
                assert(candidates.length <= 1, 'More than one matching test CMD');
                if (candidates.length) { selected = candidates[0]; break; }
            }
            await delay(80);
        }
        if (rows) writeJson(log('chain.json'), { selected, rows });
        assert(selected && !ended, 'No owned native target reached the expected command');
        const carrier = rows.find(row => row.pid === selected.parent && sameImage(row, path.join(bin, 'ntvwm.exe')));
        const dosWorkers = rows.filter(row => sameImage(row, path.join(bin, 'ntvdm.exe')));
        assert(carrier && dosWorkers.length === 1, 'Expected staged carrier and outer DOS worker');
        const pairs = rows.filter(row => row.parent === dosWorkers[0].pid && sameImage(row, launcher));
        assert.equal(pairs.length, 1, 'Expected one DOS-owned native request launcher');
        const targetPin = await pin(selected, 'native-target');
        const pairPin = await pin(pairs[0], 'native-launcher');
        const nestedPin = nested ? await pin(rows.find(row => row.parent === selected.pid && sameImage(row, launcher)), 'nested-dos') : null;
        const outer = nativeRoot ? rows.filter(row => sameImage(row, cmd) && row.pid !== selected.pid) : [];
        if (nativeRoot) assert.equal(outer.length, 1, 'Expected one outer native shell');
        const outerShell = nativeRoot ? await pin(outer[0], 'outer-shell') : null;
        const dosLauncher = nativeRoot ? await pin(rows.find(row => row.parent === outer[0].pid && sameImage(row, launcher)), 'outer-dos-launcher') : null;
        assert(!ended && pins.every(handle => handle.alive()), 'A test participant exited before the action');
        if (normal) await gate.release();
        else {
            const role = launcherLoss ? 'chain-launcher' : 'chain-cmd';
            const victim = launcherLoss ? pairPin : targetPin;
            if (name === 'target') {
                const stale = await stopTestPackageProcess(observer, stage, role, { ...victim, created: '0000000000000000' },
                    log('stale-handle'), carrier.pid);
                const wrongOwner = await stopTestPackageProcess(observer, stage, role, victim, log('wrong-owner'), dosWorkers[0].pid);
                assert.equal(stale.exit, 65, 'Stale creation time was accepted');
                assert.equal(wrongOwner.exit, 65, 'Wrong native owner was accepted');
                assert(victim.alive(), 'Negative control disturbed the target');
            }
            const stop = await stopTestPackageProcess(observer, stage, role, victim, log('stop'),
                launcherLoss ? undefined : carrier.pid);
            assert.equal(stop.exit, 0, 'Selected test process was not stopped');
        }
        const pairExit = await pairPin.exit();
        if (normal) assert.equal(pairExit, await targetPin.exit(), 'Normal target code was not propagated');
        else {
            assert.equal(pairExit, 0xffffffff, 'Native return code did not reach its waiter');
            if (launcherLoss) assert(targetPin.alive(), 'Ending the waiter ended the native target');
            else assert.equal(await targetPin.exit(), 0xffffffff, 'Wrong native target exit');
        }
        if (nested && !normal) {
            assert(nestedPin.alive(), 'Fault swept up the nested DOS launcher');
            await gate.release();
        }
        const nestedExit = nested ? await nestedPin.exit() : null;
        if (launcherLoss) assert.equal(await targetPin.exit(), nestedExit, 'Surviving native target lost the child result');
        if (nativeRoot) {
            assert.equal(await dosLauncher.exit(), 0, 'DOS launcher did not return after recovery');
            assert(outerShell.alive(), 'Outer native shell exited before input');
            await gate.release();
        }
        const complete = await pending;
        if (complete.error) throw complete.error;
        assert.equal(complete.result.exit, 0, 'Observer failed');
        const receipt = fs.readFileSync(report, 'utf8');
        assert.match(receipt, /^result=exited\r?$/m);
        const rootExit = nativeRoot ? 23 : 0;
        assert.match(receipt, new RegExp('^exit=0x' + rootExit.toString(16).padStart(8, '0') + '\\r?$', 'm'));
        const screen = fs.readFileSync(report + '.console.txt', 'utf8')
            .replace(/^\[\d+\]\s?/gm, '').replace(/^[a-z]:\\[^\r\n>]*>/gim, '');
        const markers = ['S2-DOS-RECOVERED', 'bytes total conventional memory', 'S2-DOS-END'];
        if (!normal) markers.push('S2-NATIVE-EXIT-255');
        if (nativeRoot) markers.push('OUTER-NATIVE-RECOVERED');
        for (const witness of markers) {
            const seen = witness.startsWith('bytes ') ? screen.includes(witness) : screen.split(/\r?\n/).some(line => line.trim() === witness);
            assert(seen, 'Missing executed recovery output: ' + witness);
        }
        const targetExit = await targetPin.exit();
        return { name, rootExit, pairExit, targetExit, nestedExit, markers, beforeScopeCleanup: true };
    } finally {
        if (!ended) cancel.abort();
        await pending;
        await Promise.all(pins.map(handle => handle.close()));
    }
}

const system = path.join(process.env.SystemRoot, 'System32');
const environment = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
Object.assign(environment, { ...privateDesktop, MVDM_OBSERVER_SHORT_HISTORY: '1' });
const results = [];
await withDosProbeSession(PackageRoot, observer, async session => {
    for (const name of Case ? [Case] : cases) {
        const nested = name.startsWith('nested-');
        const file = path.join(out, nested ? 'NESTLOSS.BAT' : 'NLOSS.BAT');
        if (!fs.existsSync(file)) {
            const batch = path.join(repo, 'test/integration/dos', nested ? 'dos-native-dos-loss.bat' : 'dos-native-loss.bat');
            fs.writeFileSync(file, fs.readFileSync(batch, 'ascii').replace(/\r?\n/g, '\r\n'), { flag: 'wx' });
        }
        // Share the package, never the RPC instance, handles or outputs of the previous fault.
        const result = await session([file], (stage, bin) => {
            if (!results.length) saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
            return name === 'target' ? runCase(stage, bin, name)
                : withTestInputEvent(observer, gate => runCase(stage, bin, name, gate));
        });
        results.push(result);
        writeJson(path.join(out, 'results.json'), results);
        console.log('PASS DOS/native recovery ' + name);
    }
});
