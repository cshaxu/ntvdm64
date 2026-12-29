import assert from 'node:assert/strict';
import { spawnSync, privateDesktop } from '../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, freshEvidence, hashFile, runOwned, writeJson } from '../support/fixture-process.mjs';
import { pinTestProcess, processRowsForImage, stopTestPackageProcess } from './observation/pinned-test-process.mjs';
import { packageBinaryRoot, requirePrivateDesktop, runtimePackageUsers, saveRuntimeManifest,
    withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { withTestInputEvent } from './observation/test-input-event.mjs';

const minesWindow = /^window=\S+ class=Minesweeper visible=1 text=Minesweeper\r?$|^window-utf16=\S+ visible=1 class=(626B96F7|00C900A800C000D7|004D0069006E00650073007700650065007000650072) text=\1\r?$/m;

export async function verifyDosWowIsolation({ stage, binary, observer, reader, evidence, prefix }, whileRunning) {
    const out = name => path.join(evidence, name);
    const networkProfile = /^network\.drv\s*=\s*wfwnet\.drv\s*$/im.test(fs.readFileSync(path.join(stage, 'system.ini'), 'latin1'));
    saveRuntimeManifest(stage, out('stage-manifest.json'));
    const workerImage = path.join(binary, 'ntvdm.exe');
    const frontendImage = path.join(binary, 'ntcon.exe');
    const report = out(prefix + '.txt');
    const launcher = path.join(binary, 'run16.exe');
    const env = Object.fromEntries(Object.entries(process.env).filter(([name]) => !/^(?:MVDM_OBSERVER_|PATH$|TMP$|TEMP$)/i.test(name)));
    Object.assign(env, { TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        ...privateDesktop });
    if (whileRunning) env.MVDM_OBSERVER_MILESTONE_INPUT = '1';

    await withTestInputEvent(observer, async gate => {
        const ctl = new AbortController();
        const pins = [];
        let observerPid;
        let finished = false;
        let lastWindows = '';
        const observed = runOwned(observer, [launcher, stage, report, '--observation-timeout-ms', '45000',
            '--observe-console-input-text', 'winmine\rmem\rexit\r', '--observe-console-line-delay-ms', '1000', 'COMMAND.COM'], {
            cwd: stage, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 55000, signal: ctl.signal,
            env: { ...env, MVDM_OBSERVER_AFTER_FIRST_LINE_EVENT: gate.name }, onSpawn: pid => { observerPid = pid; }
        }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { finished = true; });

        const workerPids = () => runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'))
            .filter(([, image]) => image?.toLowerCase() === workerImage.toLowerCase()).map(([pid]) => Number(pid));
        async function pin(pid, image, name) {
            const held = await pinTestProcess(observer, pid, image, out(name + '.txt'));
            pins.push(held);
            return held;
        }
        function snapshot(pid) {
            const sample = spawnSync(reader, [String(pid), 'NTVDMConsoleTest-' + observerPid], {
                encoding: 'utf8', timeout: 5000
            });
            if (sample.error) throw sample.error;
            lastWindows += sample.stdout + sample.stderr;
            const frontier = networkProfile ? sample.stdout.match(minesWindow)?.[0].trim()
                : sample.stdout.match(/^.*NETWORK\.DRV.*$/im)?.[0].trim();
            if (sample.status !== 0 || !frontier) return;
            assert(sample.stdout.toLowerCase().startsWith('pid=' + pid + ' image=' + workerImage.toLowerCase() + ' alive='),
                'Window snapshot did not describe the selected test worker');
            return { frontier, text: sample.stdout };
        }
        try {
            const deadline = Date.now() + 30000;
            let wow;
            let signature;
            while (!finished && Date.now() < deadline) {
                // The DOS shell and its WOW child must coexist before a
                // window can establish the isolation witness.
                const candidates = observerPid ? workerPids() : [];
                if (candidates.length >= 2) for (const pid of candidates) {
                    const sample = snapshot(pid);
                    if (!sample) continue;
                    fs.writeFileSync(report + '.wow-windows.txt', sample.text);
                    wow = await pin(pid, workerImage, 'wow-pinned');
                    signature = sample.frontier;
                    break;
                }
                if (wow) break;
                await delay(200);
            }
            if (!wow) fs.writeFileSync(report + '.last-windows.txt', lastWindows);
            assert(wow, 'No actual WinMine window or expected NETWORK.DRV dialog');
            const others = workerPids().filter(pid => pid !== wow.pid);
            const fronts = processRowsForImage(frontendImage, '--session');
            assert(others.length === 1 && fronts.length === 1, 'Expected independent DOS worker and character frontend');
            const dos = await pin(others[0], workerImage, 'dos-pinned');
            const frontend = await pin(fronts[0].pid, frontendImage, 'frontend-pinned');

            if (whileRunning) {
                await whileRunning({ dos, wow, frontend, workerPids });
                assert(!finished && pins.every(p => p.alive()), 'Original session changed during concurrent launch');
                assert.deepEqual(new Set(workerPids()), new Set([dos.pid, wow.pid]));
                const after = snapshot(wow.pid);
                assert.equal(after?.frontier, signature, 'WOW window changed during concurrent launch');
                fs.writeFileSync(report + '.wow-after.txt', after.text);
            }

            const stopped = await stopTestPackageProcess(observer, stage, 'worker', wow, out('stop-wow.txt'));
            assert.equal(stopped.exit, 0, 'Identified test WOW worker did not stop');
            assert.equal(await wow.exit(), 1223);
            assert(dos.alive() && frontend.alive() && workerPids().includes(dos.pid), 'WOW failure ended DOS or its frontend');
            writeJson(out('isolation.json'), { stage, wowPid: wow.pid, dosPid: dos.pid, frontendPid: frontend.pid,
                wowExited: true, dosAndFrontendAliveBeforeRelease: true, networkProfile, signature });
            await gate.release();
            const { receipt, error } = await observed;
            if (error) throw error;
            assert.equal(receipt.exit, 0, 'DOS recovery observer failed');
            const record = fs.readFileSync(report, 'utf8');
            assert.match(record, /^result=exited\r?$/m);
            assert.match(record, /^exit=0x00000001\r?$/mi);
            assert.match(record, /^scripted-console-input=delivered\r?$/m);
            const screen = fs.readFileSync(report + '.console.txt', 'utf8');
            assert.match(screen, /bytes total conventional memory/i);
            assert.doesNotMatch(screen, /Bad command or filename/i);
            console.log('PASS isolated WOW worker loss returns to DOS MEM/COMMAND');
        } finally {
            if (!finished) ctl.abort();
            await observed;
            await Promise.all(pins.map(pinned => pinned.close()));
        }
    });
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const input = fixtureOptions(['Observer', 'WindowReader', 'PackageRoot', 'BuildRoot', 'LogPrefix'], ['ProcessPackageRoot']);
    assert(/^[a-z0-9-]+$/i.test(input.LogPrefix), 'Invalid log prefix');
    const source = fs.realpathSync(input.PackageRoot);
    const observer = fs.realpathSync(input.Observer);
    const reader = fs.realpathSync(input.WindowReader);
    const launch = packageBinaryRoot(source);
    const processBin = packageBinaryRoot(fs.realpathSync(input.ProcessPackageRoot ?? source));
    for (const name of ['run16.exe', 'ntvdm.exe', 'ntcon.exe', 'ntsrv.exe']) {
        assert.equal(hashFile(path.join(launch, name)), hashFile(path.join(processBin, name)), 'Process package differs: ' + name);
    }
    const evidence = freshEvidence('BuildRoot', ['--build-root', input.BuildRoot]);
    requirePrivateDesktop(observer, path.join(evidence, 'environment.txt'));
    await withPhysicalRuntimeStage(source, observer, (stage, binary) =>
        verifyDosWowIsolation({ stage, binary, observer, reader, evidence, prefix: input.LogPrefix }), { retireOwnedUsers: true });
}
