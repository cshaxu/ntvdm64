import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { pinTestProcess, testProcessDescendants } from './observation/pinned-test-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { withTestInputEvent } from './observation/test-input-event.mjs';

const { Observer, PackageRoot, OutputRoot, Layout } = fixtureOptions(['PackageRoot', 'OutputRoot'], ['Observer', 'Layout']);
assert(Layout === undefined || ['direct', 'nested'].includes(Layout), 'Layout must be direct or nested');
const observer = fs.realpathSync(Observer ?? path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
requirePrivateDesktop(observer, path.join(output, 'environment.txt'));

async function check(stage, binary, layout) {
    const log = name => path.join(output, layout + '-' + name);
    const report = log('console.txt');
    saveRuntimeManifest(stage, log('manifest.json'));
    const nested = layout === 'nested';
    const launcher = path.join(binary, 'run16.exe');
    const worker = path.join(binary, 'ntvdm.exe');
    const system = path.join(process.env.SystemRoot, 'System32');
    const cmd = path.join(system, 'cmd.exe');
    const knownImages = new Map([
        [launcher.toLowerCase(), 'launcher'],
        [worker.toLowerCase(), 'worker'],
        [cmd.toLowerCase(), 'shell'],
        [path.join(process.env.SystemRoot, 'SysWOW64', 'cmd.exe').toLowerCase(), 'shell']
    ]);
    const target = nested ?
        [cmd, '/d', '/k', 'run16.exe', 'cmd.exe', '/d', '/c', 'run16.exe', 'COMMAND.COM'] :
        [path.join(binary, 'COMMAND.COM')];

    return withTestInputEvent(observer, async gate => {
        const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^MVDM_OBSERVER_/i.test(key)));
        Object.assign(env, { PATH: binary + ';' + system, TEMP: stage, TMP: stage,
            ...privateDesktop, MVDM_OBSERVER_SHORT_HISTORY: '1',
            MVDM_OBSERVER_INPUT_GATE: gate.name, MVDM_OBSERVER_CLOSE_CONSOLE: '1',
            MVDM_OBSERVER_RECORD_CONTROL: '1' });
        let observerPid, finished = false;
        const control = new AbortController();
        const pending = runOwned(observer, [launcher, stage, report, ...target,
            '--observation-timeout-ms', '25000', '--observe-console-input-text', 'exit\r'], {
            cwd: stage, stdout: log('observer.out'), stderr: log('observer.err'), env,
            signal: control.signal, timeout: 35000, onSpawn: pid => { observerPid = pid; }
        }).then(result => ({ result }), error => ({ error })).finally(() => { finished = true; });
        const pins = [];
        try {
            const screen = report + '.pre-input-console.txt.console.txt';
            const deadline = Date.now() + 12000;
            while (!finished && Date.now() < deadline &&
                !(observerPid && fs.existsSync(screen) && /[a-z]:\\[^\r\n]*>/i.test(fs.readFileSync(screen, 'utf8')))) {
                await delay(40);
            }
            assert(!finished && Date.now() < deadline, 'No live COMMAND prompt in the owned Console');
            const chain = testProcessDescendants(observerPid).flatMap(row => {
                const kind = knownImages.get(row.image.toLowerCase());
                return kind ? [{ ...row, kind }] : [];
            });
            writeJson(log('chain.json'), chain);
            for (const [kind, count] of [['launcher', nested ? 3 : 1], ['shell', nested ? 2 : 0], ['worker', 1]]) {
                assert.equal(chain.filter(row => row.kind === kind).length, count, 'Unexpected number of ' + kind + ' processes');
            }
            for (const row of chain) {
                pins.push(await pinTestProcess(observer, row.pid, row.image, log(row.pid + '.handle'), { watchMs: 20000 }));
            }
            assert(!finished && pins.every(pin => pin.alive()), 'A chain process exited before Console close');
            await gate.release();
            const completion = await pending;
            if (completion.error) throw completion.error;
            const event = fs.readFileSync(report + '.control.bin');
            assert(event.length === 4 && event.readUInt32LE(0) === 2, 'Missing native CTRL_CLOSE_EVENT');
            const exits = await Promise.all(pins.map(async pin => ({ pid: pin.pid, exit: await pin.exit() })));
            return { layout, event: 2, observerExit: completion.result.exit >>> 0, chain, exits, beforeScopeCleanup: true };
        } finally {
            if (!finished) control.abort();
            await pending;
            await Promise.all(pins.map(pin => pin.close()));
        }
    });
}

const results = [];
for (const layout of Layout ? [Layout] : ['direct', 'nested']) {
    const result = await withPhysicalRuntimeStage(PackageRoot, observer,
        (stage, binary) => check(stage, binary, layout), { retireOwnedUsers: true });
    results.push(result);
    writeJson(path.join(output, 'results.json'), results);
    console.log('PASS native Console close ' + layout);
}
