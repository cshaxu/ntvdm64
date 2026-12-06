import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, requirePrivateDesktop, retirePhysicalRuntimeUsers, runtimePackageUsers,
    saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { RuntimeRoot, Observer, LogRoot, WindowObserver, NativeMachine = 'I386' } =
    fixtureOptions(['RuntimeRoot', 'Observer', 'LogRoot'], ['WindowObserver', 'NativeMachine']);
assert(['I386', 'AMD64'].includes(NativeMachine), 'Unknown CMD machine');
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const observer = fs.realpathSync(Observer);
const reader = WindowObserver && fs.realpathSync(WindowObserver);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const results = await withPhysicalRuntimeStage(RuntimeRoot, observer, async (root, bin) => {
    const stage = inspectPhysicalRuntimeStage(root);
    saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const manifest = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe',
        'WOW32.DLL', 'VDMREDIR.DLL', 'nthook32.dll'];
    if (NativeMachine === 'AMD64' || fs.existsSync(path.join(bin, 'nthook64.dll'))) manifest.push('nthook64.dll');
    const inputs = manifest.map(name => ({ name, sha256: hashFile(path.join(bin, name)) }));
    writeJson(path.join(out, 'package.json'), inputs);
    const windir = process.env.SystemRoot;
    const wide = NativeMachine === 'AMD64';
    let cmd = path.join(windir, wide ? 'System32' : 'SysWOW64', 'cmd.exe');
    assert.equal(machine(cmd), wide ? 0x8664 : 0x14c, 'Wrong native CMD machine');
    const run16 = path.join(bin, 'run16.exe');
    if (wide && machine(run16) === 0x14c) cmd = path.join(windir, 'Sysnative', 'cmd.exe');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { PATH: bin + ';' + path.join(windir, 'System32'), MVDM_OBSERVER_PRIVATE_DESKTOP: '1',
        MVDM_OBSERVER_SHORT_HISTORY: '1' });
    const ver = 'MS-DOS Version 5.00.500';
    const mem = 'bytes total conventional memory';
    const cd = 'cd /d ' + bin;
    const cases = [
        ['absolute', bin + '\\command.com /c ver', ver],
        ['bare', cd + ' & command.com /c ver', ver],
        ['bare-command-stem', cd + ' & command /c ver', ver],
        ['bare-mem-stem', cd + ' & mem', mem],
        ['bare-mem-extension', cd + ' & MEM.EXE', mem],
        ['absolute-mem', bin + '\\MEM.EXE', mem],
        ['mem-parent-return', cd + ' & mem & echo MEM-PARENT-RETURN', mem, 'MEM-PARENT-RETURN'],
        ['interactive-mem', cd + '\rmem\recho MEM-INTERACTIVE-RETURN\rexit\r', mem, 'MEM-INTERACTIVE-RETURN'],
        ['parent-return', bin + '\\command.com /c ver & echo HOOK-PARENT-RETURN', ver, 'HOOK-PARENT-RETURN'],
        ['explicit-launcher', run16 + ' ' + bin + '\\command.com /c ver', ver]
    ];
    const results = [];
    for (const [name, command, marker, after] of cases) {
        const interactive = name === 'interactive-mem';
        const args = interactive ? ['--observe-console-input-text', command, '--observe-console-line-delay-ms', '1000'] : ['/c', command];
        try {
            const result = await observe(root, run16, cmd, name, args,
                interactive ? { ...env, MVDM_OBSERVER_MILESTONE_INPUT: '1' } : env);
            const { record, screen } = readObservation(name, result);
            if (interactive) assert(record.some(line => line.startsWith('scripted-console-input=delivered')), 'Interactive input missing');
            assert(screen.includes(marker) && (!after || screen.indexOf(after) > screen.indexOf(marker)), 'Missing or misordered guest output: ' + name);
            results.push({ name, marker, after, launcherExit: 0 });
            console.log('PASS ' + NativeMachine + ' hook chain ' + name);
        } finally {
            retirePhysicalRuntimeUsers(stage, observer);
        }
    }
    if (reader) results.push(await verifyWinMine(root, bin, run16, cmd, env));
    for (const { name, sha256 } of inputs) assert.equal(hashFile(path.join(bin, name)), sha256, 'Runtime binary changed: ' + name);
    return results;
}, { freshPackageIdentity: true, retireOwnedUsers: true });
writeJson(path.join(out, 'result.json'), { machine: NativeMachine, results });

function machine(file) {
    const pe = fs.readFileSync(file);
    return pe.readUInt16LE(pe.readUInt32LE(60) + 4);
}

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

async function verifyWinMine(root, bin, run16, cmd, env) {
    const report = path.join(out, 'winmine-windows.txt');
    const pattern = /^window=\S+ class=Minesweeper visible=1 text=Minesweeper\r?$|^window-utf16=\S+ visible=1 class=(626B96F7|00C900A800C000D7|004D0069006E00650073007700650065007000650072) text=\1\r?$/m;
    const controller = new AbortController();
    let done = false, observerPid;
    const target = path.join(root, 'WINMINE.EXE');
    assert(fs.statSync(target).isFile());
    const running = observe(root, run16, cmd, 'winmine', ['/c', target + ' & echo HOOK-WOW-STARTED'],
        { ...env, MVDM_OBSERVER_POST_EXIT_MS: '5000' }, {
            signal: controller.signal, onSpawn: pid => { observerPid = pid; }
        }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { done = true; });
    try {
        let signature;
        const deadline = Date.now() + 20000;
        const workerPath = path.join(bin, 'ntvdm.exe').toLowerCase();
        while (!done && Date.now() < deadline) {
            const rows = runtimePackageUsers(observer, root).split(/\r?\n/).map(line => line.split('\t'));
            const workers = rows.filter(([, image]) => image?.toLowerCase() === workerPath);
            if (observerPid && workers.length) {
                assert.equal(workers.length, 1, 'Expected one owned WOW worker');
                const [pid] = workers[0];
                const sample = spawnSync(reader, [pid, 'NTVDMConsoleTest-' + observerPid], {
                    windowsHide: true, encoding: 'utf8', timeout: 8000
                });
                if (sample.error) throw sample.error;
                fs.appendFileSync(report, sample.stdout + sample.stderr);
                assert.equal(sample.status, 0, 'WOW window reader failed');
                assert(sample.stdout.toLowerCase().startsWith('pid=' + pid + ' image=' + workerPath + ' alive='),
                    'WOW snapshot did not describe the owned worker');
                signature = sample.stdout.match(pattern)?.[0].trim();
                if (signature) break;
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
