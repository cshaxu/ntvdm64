import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { runOwned } from '../../support/fixture-process.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { assertNoConflictingPackageBroker } from '../observation/runtime-package.mjs';
import { pinTestProcess, stopTestPackageProcess } from '../observation/pinned-test-process.mjs';

// Call while the first desktop is still live, before its normal game actions.
// The disposable instance uses that observer's PID, never the user's instance.
export async function recoverDesktop({cwd, bin, observer, tool, out, env, session, monitor, survivor, releaseSlot}) {
    const started = performance.now();
    const instance = session.pid;
    assert(instance > 0 && instance !== process.pid);
    const image = name => path.join(bin, name + '.exe');
    const system = name => path.join(process.env.SystemRoot, 'System32', name + '.exe');
    const report = name => out('loss-' + name + '.txt');
    const mine = ['--wait', path.join(cwd, 'WINMINE.EXE')];
    const controller = new AbortController();
    const launches = [], held = [];
    // Neither inherited kill-on-close containment nor a second instance's
    // retirement records may provide evidence for the main desktop.
    const inherited = Object.fromEntries(Object.entries(env).filter(([key]) =>
        !/^MVDM_(?:OBSERVER_|WOW_WINDOW_TRACE_PATH$)/i.test(key)));
    const options = {cwd, env: {...inherited, ...privateDesktop}, signal: controller.signal};
    assertNoConflictingPackageBroker(observer, image('ntsrv'), instance);

    function launch(name, args) {
        const client = {report: report(name)};
        // Do not put the guest in a kill-on-close observer job. The service
        // loss itself must retire both workers and the native process tree.
        client.done = runOwned(observer, [image('run16'), cwd, client.report, ...args,
            '--observation-timeout-ms', '30000', '--observe-run16-id', String(instance)], {
            ...options, stdout: client.report + '.out', timeout: 36000,
            onSpawn(pid) { client.pid = pid; }
        }).then(receipt => ({receipt}), error => ({error})).finally(() => { client.ended = true; });
        launches.push(client);
        return client;
    }

    async function returned(client, code) {
        const {receipt, error} = await client.done;
        if (error) throw error;
        assert.equal(receipt.exit, 0, client.report);
        const text = fs.readFileSync(client.report, 'utf8');
        assert.match(text, /^result=exited\r?$/m);
        assert.equal(Number(/^exit=(0x[0-9a-f]+)\r?$/im.exec(text)?.[1]), code, client.report);
    }

    // Start at the observer we launched. Never select a service by filename,
    // machine-wide instance number, or first matching process in the stage.
    async function tree(client, native) {
        const deadline = performance.now() + 10000;
        do {
            if (client.pid) {
                const capture = {};
                const query = await runOwned(observer, ['--test-children', String(client.pid)],
                    {cwd, capture, timeout: 10000, signal: controller.signal});
                assert.equal(query.exit, 0);
                const rows = [...capture.stdout.matchAll(/^(\d+) (\d+) (.+)$/gm)]
                    .map(([, pid, parent, image]) => ({pid: +pid, parent: +parent, image}));
                function child(file, parent) {
                    const found = rows.filter(r => r.image.toLowerCase() === file.toLowerCase() &&
                        (!parent || r.parent === parent.pid));
                    assert(found.length <= 1, 'Ambiguous test child ' + file);
                    return found[0];
                }
                const launcher = child(image('run16'));
                const service = launcher && child(image('ntsrv'), launcher);
                const worker = service && child(image('ntvdm'), service);
                if (worker && !native) return {service, worker};
                if (worker) {
                    const carrier = child(image('ntvwm'), service);
                    const shell = carrier && child(system('cmd'), carrier);
                    const descendant = shell && child(system('ping'), shell);
                    if (descendant) return {service, worker, carrier, shell, descendant};
                }
            }
            await delay(30);
        } while (!client.ended && performance.now() < deadline);
        assert.fail('Missing owned live subtree for ' + client.report);
    }

    async function manage(id, command) {
        const capture = {};
        const result = await runOwned(monitor, [command, '--id=' + id], {...options, capture, timeout: 10000});
        assert.equal(result.exit, 0, command + ' ' + capture.stderr + capture.stdout);
        return capture.stdout;
    }

    async function drive(client, worker, restart) {
        const desktop = 'NTVDMConsoleTest-' + client.pid;
        const id = String(worker.pid);
        const result = restart
            ? await runOwned(tool('wow-multi-dialog.exe'), [id, 'winmine', report('dialog'), '1', desktop, '--keep-open'],
                {...options, stdout: report('menu'), timeout: 60000})
            : await runOwned(tool('wow-mine-host.exe'), [id, desktop, out('loss-board'), '0', '--ready-only'],
                {...options, stdout: report('ready'), timeout: 12000});
        assert.equal(result.exit, 0, client.report);
        if (restart) assert.match(fs.readFileSync(report('dialog'), 'utf8'), /^PASS menu dialog and parent recovery\r?$/m);
        else assert.match(fs.readFileSync(report('ready'), 'utf8'), /^PASS owned private-desktop game ready;/m);
    }

    try {
        const wow = launch('wow', mine);
        const initial = await tree(wow, false);
        assert.notEqual(initial.worker.pid, session.worker);
        // The finite child is only a live descendant. Never wait for its natural timeout.
        const native = launch('native', [system('cmd'), '/d', '/c', 'ping -n 30 127.0.0.1 >nul']);
        const [live] = await Promise.all([tree(wow, true), drive(wow, initial.worker, false)]);
        assert.deepEqual(live.worker, initial.worker);
        assert.deepEqual(live.service, initial.service);
        const mixed = JSON.parse(await manage(instance, '--tree-json'));
        const primary = JSON.parse(await manage(survivor, '--tree-json'));
        for (const {pid} of [live.worker, live.carrier]) {
            assert(mixed.some(row => row.category === 2 && row.pid === pid), JSON.stringify(mixed));
            assert(!primary.some(row => row.pid === pid));
        }
        assert(primary.some(row => row.category === 2 && row.pid === session.worker));
        assert(!mixed.some(row => row.pid === session.worker));
        assert(mixed.some(row => row.category === 3 && /winmine/i.test(row.image)), JSON.stringify(mixed));
        // All handles must refer to the same live tree before service loss.
        // Drain every waiter so a partial failure still closes every pin.
        const pins = await Promise.allSettled(Object.entries(live).map(([name, row]) =>
            pinTestProcess(observer, row.pid, row.image, report('pin-' + name))));
        for (const pin of pins) if (pin.status === 'fulfilled') held.push(pin.value);
        for (const pin of pins) if (pin.status === 'rejected') throw pin.reason;
        assert(!wow.ended && !native.ended && held.every(pin => pin.alive()));
        const loss = performance.now();
        const service = held.find(pin => pin.pid === live.service.pid);
        const injected = await stopTestPackageProcess(observer, cwd, 'broker', service, report('stop'));
        assert.equal(injected.exit, 0);
        const finish = Promise.all([returned(wow, 6), returned(native, 6), ...held.map(async pin => {
            const code = await pin.exit();
            if (pin === service) assert.equal(code, 1223);
        })]);
        await Promise.race([finish, delay(Math.max(0, 10000 - (performance.now() - loss)),
            null, {signal: controller.signal}).then(() => assert.fail('Service loss did not retire its clients within 10 s'))]);
        const elapsed = Math.round(performance.now() - loss);

        releaseSlot(); // Both clients exited. Only one restarts.
        const next = launch('restart', mine);
        const fresh = await tree(next, false);
        assert.notEqual(fresh.worker.pid, session.worker);
        await drive(next, fresh.worker, true);
        assert.match(await manage(instance, '--close-wow-task'), /accepted selected live node close/);
        await returned(next, 0);
        console.log('WOW recovery', JSON.stringify({service: live.service.pid, worker: live.worker.pid,
            restarted: fresh.worker.pid, survivor: session.worker, lossMs: elapsed, ms: Math.round(performance.now() - started)}));
    } finally {
        controller.abort();
        await Promise.allSettled([...launches.map(client => client.done), ...held.map(pin => pin.close())]);
    }
}
