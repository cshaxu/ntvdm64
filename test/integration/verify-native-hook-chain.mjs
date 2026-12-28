import { machine } from '../support/pe-image.mjs';
import { withTestInputEvent } from './observation/test-input-event.mjs';
import assert from 'node:assert/strict';
import { spawnSync, privateDesktop } from '../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, requirePrivateDesktop, retirePhysicalRuntimeUsers, findWorkers,
    saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { RuntimeRoot, Observer, LogRoot, WindowObserver, Scope = 'all', NativeMachine = 'I386' } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'LogRoot'], ['WindowObserver', 'NativeMachine', 'Scope']);
assert(['I386', 'AMD64'].includes(NativeMachine), 'Unknown CMD machine');
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const observer = fs.realpathSync(Observer);
assert(['all','dos','wow'].includes(Scope) && (Scope !== 'wow' || WindowObserver));
const reader = WindowObserver && fs.realpathSync(WindowObserver);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const results = await withPhysicalRuntimeStage(RuntimeRoot, observer, async (root, bin) => {
    const stage = inspectPhysicalRuntimeStage(root);
    const verified = saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const manifest = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe',
        'WOW32.DLL', 'VDMREDIR.DLL', 'nthook32.dll'];
    if (NativeMachine === 'AMD64' || fs.existsSync(path.join(bin, 'nthook64.dll'))) manifest.push('nthook64.dll');
    const inputs = manifest.map(name => ({ name,
        sha256: verified.find(row => row.name.toLowerCase() === name.toLowerCase()).sha256 }));
    writeJson(path.join(out, 'package.json'), inputs);
    const windir = process.env.SystemRoot;
    const wide = NativeMachine === 'AMD64';
    let cmd = path.join(windir, wide ? 'System32' : 'SysWOW64', 'cmd.exe');
    assert.equal(machine(cmd), wide ? 0x8664 : 0x14c, 'Wrong native CMD machine');
    const run16 = path.join(bin, 'run16.exe');
    if (wide && machine(run16) === 0x14c) cmd = path.join(windir, 'Sysnative', 'cmd.exe');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { PATH: bin + ';' + path.join(windir, 'System32'), ...privateDesktop,
        MVDM_OBSERVER_SHORT_HISTORY: '1' });
    const ver = 'MS-DOS Version 5.00.500';
    const mem = 'bytes total conventional memory';
    const cd = 'cd /d ' + bin;
    // One VER and one MEM fit on a DOS page. Require each child to succeed
    // before CMD can emit its own return witness or launch the next child.
    const absolute = bin + '\\command.com /c ver';
    const groups = [
        [['absolute', absolute, ver], ['parent-return', 'echo HOOK-PARENT-RETURN', 'HOOK-PARENT-RETURN'],
            ['absolute-mem', bin + '\\MEM.EXE', mem]],
        [['bare', cd + ' && command.com /c ver', ver], ['bare-mem-extension', 'MEM.EXE', mem]],
        [['bare-command-stem', cd + ' && command /c ver', ver], ['bare-mem-stem', 'mem', mem],
            ['mem-parent-return', 'echo MEM-PARENT-RETURN', 'MEM-PARENT-RETURN']],
        [['interactive-mem', cd + '\rmem\recho MEM-INTERACTIVE-RETURN\rexit\r', mem, 'MEM-INTERACTIVE-RETURN']],
        [['explicit-launcher', run16 + ' ' + absolute, ver]]
    ];
    const results = [];
    for (const group of Scope === 'wow' ? [] : groups) {
        const name = group[0][0];
        const command = group.map(step => step[1]).join(' && ');
        const expected = group.flatMap(step => step.slice(2));
        const interactive = name === 'interactive-mem';
        const args = interactive ? ['--observe-console-input-text', command, '--observe-console-line-delay-ms', '1000'] : ['/c', command];
        try {
            const result = await observe(root, run16, cmd, name, args,
                interactive ? { ...env, MVDM_OBSERVER_MILESTONE_INPUT: '1' } : env);
            const { record, screen } = readObservation(name, result);
            if (interactive) assert(record.some(line => line.startsWith('scripted-console-input=delivered')), 'Interactive input missing');
            // An echoed ">echo MEM-INTERACTIVE-RETURN" is not the parent's output.
            const lines = screen.split(/\r?\n/).map(line => line.replace(/^\[\d+\]\s*/, '').trimEnd());
            const outputs = lines.map(line => /^\d+ bytes total conventional memory$/.test(line) ? mem : line)
                .filter(line => line === ver || line === mem || expected.includes(line));
            assert.deepEqual(outputs, expected, 'Missing, duplicate or misordered output: ' + name);
            const report = name + '.txt';
            for (const [step, , marker, after] of group) results.push({ name: step, marker, after, report, launcherExit: 0 });
            console.log('PASS ' + NativeMachine + ' hook chain ' + group.map(step => step[0]).join(', '));
        } finally {
            retirePhysicalRuntimeUsers(stage, observer);
        }
    }
    if (reader && Scope !== 'dos') results.push(await withTestInputEvent(observer,
        gate => verifyWinMine(root, bin, run16, cmd, env, gate)));
    for (const { name, sha256 } of inputs) assert.equal(hashFile(path.join(bin, name)), sha256, 'Runtime binary changed: ' + name);
    return results;
}, { retireOwnedUsers: true });
writeJson(path.join(out, 'result.json'), { machine: NativeMachine, results });


function observe(root, run16, cmd, name, args, env, options = {}) {
    const report = path.join(out, name + '.txt');
    return runOwned(observer, [run16, root, report, cmd, '/d', ...args, '--observation-timeout-ms', '20000'],
        { cwd: root, env, timeout: 47000, stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr'), ...options });
}

function readObservation(name, receipt) {
    const report = path.join(out, name + '.txt');
    const record = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(receipt.exit === 0 && record.includes('result=exited') && record.includes('exit=0x00000000'),
        'Native command failed: ' + name);
    return { record, screen: fs.readFileSync(report + '.console.txt', 'utf8') };
}

async function verifyWinMine(root, bin, run16, cmd, env, gate) {
    const report = path.join(out, 'winmine-windows.txt');
    const pattern = /^window=\S+ class=Minesweeper visible=1 text=Minesweeper\r?$|^window-utf16=\S+ visible=1 class=(626B96F7|00C900A800C000D7|004D0069006E00650073007700650065007000650072) text=\1\r?$/m;
    const controller = new AbortController();
    let done = false, observerPid;
    const target = path.join(root, 'WINMINE.EXE');
    assert(fs.statSync(target).isFile());
    const running = observe(root, run16, cmd, 'winmine', ['/c', target + ' & echo HOOK-WOW-STARTED'],
        { ...env, MVDM_OBSERVER_POST_EXIT_MS: '5000', MVDM_OBSERVER_POST_EXIT_GATE: gate.name }, {
            signal: controller.signal, onSpawn: pid => { observerPid = pid; }
        }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { done = true; });
    try {
        let signature;
        const deadline = Date.now() + 20000;
        const workerPath = path.join(bin, 'ntvdm.exe').toLowerCase();
        while (!done && Date.now() < deadline) {
            const workers = findWorkers(observer, bin);
            if (observerPid && workers.length) {
                assert.equal(workers.length, 1, 'Expected one owned WOW worker');
                const [pid] = workers;
                const sample = spawnSync(reader, [pid, 'NTVDMConsoleTest-' + observerPid], {
                    encoding: 'utf8', timeout: 8000
                });
                if (sample.error) throw sample.error;
                fs.appendFileSync(report, sample.stdout + sample.stderr);
                assert.equal(sample.status, 0, 'WOW window reader failed');
                assert(sample.stdout.toLowerCase().startsWith('pid=' + pid + ' image=' + workerPath + ' alive='),
                    'WOW snapshot did not describe the owned worker');
                signature = sample.stdout.match(pattern)?.[0].trim();
                if (signature) {
                    await gate.release();
                    break;
                }
            }
            await Promise.race([running, delay(200)]);
        }
        const { receipt, error } = await running;
        if (error) throw error;
        const { screen } = readObservation('winmine', receipt);
        assert(signature && screen.includes('HOOK-WOW-STARTED'), 'Missing actual WinMine startup and launcher return');
        console.log('PASS ' + NativeMachine + ' hook chain WinMine startup');
        return { name: 'winmine', signature, launcherExit: 0, gameplayVerified: false };
    } finally {
        if (!done) controller.abort();
        await running;
    }
}
