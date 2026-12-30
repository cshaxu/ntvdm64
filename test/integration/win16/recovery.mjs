import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { runConsole } from '../observation/console-receipt.mjs';
import { runOwned } from '../../support/fixture-process.mjs';
import { withObserverController } from '../observation/test-input-event.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { assertNoConflictingPackageBroker } from '../observation/runtime-package.mjs';
import { stopTestPackageProcess } from '../observation/pinned-test-process.mjs';

// Both services run in one job. Select by ancestry from the launcher observer.
export async function observeTree(observer, cwd, bin, pid, signal, native = false) {
    const image = name => path.join(bin, name + '.exe');
    const system = name => path.join(process.env.SystemRoot, 'System32', name + '.exe');
    const target = native ? system('ping') : image('ntvdm');
    const query = await runOwned(observer, ['--test-children', String(pid), target],
        {cwd, timeout: 12000, signal});
    assert.equal(query.exit, 0, query.stderr);
    const last = query.stdout.split(/^snapshot\r?$/m).at(-1);
    const rows = [...last.matchAll(/^(\d+) (\d+) (.+)$/gm)]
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
    assert.fail('Missing owned live subtree for ' + pid + ': ' + JSON.stringify(rows));
}

function verifyIsolation(mixed, primary, live, closedRoot, survivorPid) {
    assert(!mixed.some(r => r.key === closedRoot), 'Closed DOS root still present');
    for (const {pid} of [live.worker, live.carrier]) {
        assert(mixed.some(row => row.category === 2 && row.pid === pid), JSON.stringify(mixed));
        assert(!primary.some(row => row.pid === pid));
    }
    assert(primary.some(row => row.category === 2 && row.pid === survivorPid));
    assert(!mixed.some(row => row.pid === survivorPid));
    assert(mixed.some(row => row.category === 3 && /winmine/i.test(row.image)), JSON.stringify(mixed));
    const wowNode = mixed.find(row => row.category === 2 && row.pid === live.worker.pid);
    assert(wowNode.kind === 1 && !wowNode.depth);
    for (const row of mixed.filter(r => r.category === 3)) {
        assert(!row.pid && row.depth === 1 && row.parent === wowNode.key && row.actions <= 1 && row.image);
    }
}

// Call while the first desktop is still live, before its normal game actions.
// The disposable instance uses that observer's PID, never the user's instance.
export async function recoverDesktop({cwd, bin, observer, tool, out, env, instance, primaryWorker, monitor, target, survivor, releaseSlot}) {
    const started = performance.now();
    assert(instance > 0 && instance !== process.pid);
    const image = name => path.join(bin, name + '.exe');
    const system = name => path.join(process.env.SystemRoot, 'System32', name + '.exe');
    const mine = ['--wait', target];
    const controller = new AbortController();
    const launches = [];
    // Neither inherited kill-on-close containment nor a second instance's
    // retirement records may provide evidence for the main desktop.
    const inherited = Object.fromEntries(Object.entries(env).filter(([key]) =>
        !/^MVDM_(?:OBSERVER_|WOW_WINDOW_TRACE_PATH$)/i.test(key)));
    const options = {cwd, env: {...inherited, ...privateDesktop}, signal: controller.signal};
    assertNoConflictingPackageBroker(observer, image('ntsrv'), instance);

    function launch(name, args, desktop = false) {
        const {promise, resolve} = Promise.withResolvers();
        const client = {name, started: promise};
        // Do not put the guest in a kill-on-close observer job. The service
        // loss itself must retire both workers and the native process tree.
        client.done = runConsole(observer, [image('run16'), cwd, '-', ...args,
            '--observation-timeout-ms', '30000', '--observe-run16-id', String(instance)], {
            ...options, env: desktop ? options.env : inherited, timeout: 36000,
            onSpawn(pid) { client.pid = pid; resolve(pid); }
        }).then(receipt => ({receipt}), error => ({error})).finally(() => { client.ended = true; });
        launches.push(client);
        return client;
    }

    async function returned(client, code) {
        const {receipt, error} = await client.done;
        if (error) throw error;
        assert.equal(receipt.exit, 0, client.name);
        const text = receipt.stdout;
        assert.match(text, /^result=exited\r?$/m);
        assert.equal(Number(/^exit=(0x[0-9a-f]+)\r?$/im.exec(text)?.[1]), code, client.name);
    }

    // Start at the observer we launched. Never select a service by filename,
    // machine-wide instance number, or first matching process in the stage.
    async function tree(client, native) {
        assert(await Promise.race([client.started, client.done.then(() => false)]), client.name);
        return observeTree(observer, cwd, bin, client.pid, controller.signal, native);
    }

    async function manage(id, command, args = []) {
        const result = await runOwned(monitor, [command, ...args.map(String), '--id=' + id], {...options, timeout: 18000});
        assert.equal(result.exit, 0, command + ' ' + result.stderr + result.stdout);
        return result.stdout;
    }
    const snapshot = async (id = instance) => JSON.parse(await manage(id, '--tree-json'));

    async function projected(client, match) {
        const deadline = performance.now() + 12000;
        do {
            const rows = await snapshot();
            const row = rows.find(match);
            if (row) return {rows, row};
            await delay(35);
        } while (!client.ended && performance.now() < deadline);
        assert.fail('Expected live projection for ' + client.name);
    }

    function withPins(rows, action) {
        const args = rows.flatMap(row => [String(row.pid), row.image]);
        return withObserverController(observer, ['--watch-process-group', ...args], async send => {
            const pinned = await send('P', /^\d+:[\da-f]{16}( \d+:[\da-f]{16})*$/i);
            const pins = pinned.split(' ').map(pair => {
                const [pid, created] = pair.split(':');
                return {pid: Number(pid), created};
            });
            assert.deepEqual(pins.map(p => p.pid), rows.map(r => r.pid));
            await action(pins);
            const codes = (await send('E', /^\d+( \d+)*$/, 30000)).split(' ').map(Number);
            assert.equal(codes.length, rows.length);
            return codes;
        });
    }

    // Closing the DOS root must not retire the same service's live WOW worker.
    async function closeDosPeer() {
        // Registration precedes guest readiness. Close a live DOS peer
        // after it has run a command, never a worker still starting up.
        const start = performance.now();
        const ready = path.join(cwd, 'PEER.OK');
        assert(!fs.existsSync(ready));
        fs.writeFileSync(path.join(cwd, 'PEER.BAT'), '@echo READY>PEER.OK\r\n@pause\r\n', {flag: 'wx'});
        const dos = launch('dos', [path.join(bin, 'COMMAND.COM'), '/c', 'PEER.BAT']);
        const {rows, row} = await projected(dos, r => r.category === 2 && r.kind === 0 && r.depth === 1);
        const root = rows.find(r => r.category === 1 && r.key === row.parent);
        assert(root && root.actions);
        const codes = await withPins([{pid: root.pid, image: image('ntcon')}, {pid: row.pid, image: image('ntvdm')}], async () => {
            // Pin the registered processes while the guest runs its batch.
            const deadline = performance.now() + 12000;
            while (!dos.ended && !fs.existsSync(ready) && performance.now() < deadline) await delay(15);
            assert.equal(fs.readFileSync(ready, 'ascii').trim(), 'READY');
            assert.match(await manage(instance, '--close-node', [1, root.pid]), /accepted selected live node close/);
        });
        assert.deepEqual(codes, [0, 255]);
        await returned(dos, 0);
        console.log('DOS peer close', 'ms', Math.round(performance.now() - start));
        return root.key;
    }

    async function loseService(wow, native, live) {
        const peers = Object.values(live);
        const loss = performance.now();
        const service = peers.indexOf(live.service);
        const retired = withPins(peers, async pins => {
            assert(!wow.ended && !native.ended);
            const injected = await stopTestPackageProcess(observer, path.dirname(bin), 'broker', pins[service]);
            assert.equal(injected.exit, 0, injected.stderr);
        });
        const finish = Promise.all([returned(wow, 6), returned(native, 6), retired]);
        await Promise.race([finish, delay(Math.max(0, 10000 - (performance.now() - loss)),
            null, {signal: controller.signal}).then(() => assert.fail('Service loss did not retire its clients within 10 s'))]);
        assert.equal((await retired)[service], 1223);
        return Math.round(performance.now() - loss);
    }

    async function drive(client, worker, restart) {
        const desktop = 'NTVDMConsoleTest-' + client.pid;
        const id = String(worker.pid);
        const result = restart
            ? await runOwned(tool('wow-multi-dialog.exe'), [id, 'winmine', '1', desktop, '--keep-open'],
                {...options, timeout: 60000})
            : await runOwned(tool('wow-mine-host.exe'), [id, desktop, out('loss-board'), '0', '--ready-only'],
                {...options, timeout: 12000});
        assert.equal(result.exit, 0, client.name + ' ' + result.stderr);
        if (restart) assert.match(result.stdout, /^PASS menu dialog and parent recovery\r?$/m);
        else assert.match(result.stdout, /^PASS owned private-desktop game ready;/m);
    }

    try {
        const wow = launch('wow', mine, true);
        const initial = await tree(wow, false);
        // Reuse the peer slot as soon as the DOS root has actually exited.
        // Discovering the native subtree requires neither the board nor the survivor.
        async function replacePeer() {
            const closedRoot = await closeDosPeer();
            const native = launch('native', [system('cmd'), '/d', '/c', 'ping -n 30 127.0.0.1 >nul']);
            return {closedRoot, native, live: await tree(wow, true)};
        }
        const ready = await Promise.allSettled([
            replacePeer(), drive(wow, initial.worker, false), primaryWorker
        ]);
        for (const step of ready) if (step.status === 'rejected') throw step.reason;
        const [{value: {closedRoot, native, live}}, , {value: survivorPid}] = ready;
        assert.notEqual(initial.worker.pid, survivorPid);
        assert.deepEqual(live.worker, initial.worker);
        assert.deepEqual(live.service, initial.service);
        // The two disjoint services must each see only their own live rows.
        const projection = performance.now();
        const [mixed, primary] = await Promise.all([snapshot(), snapshot(survivor)]);
        verifyIsolation(mixed, primary, live, closedRoot, survivorPid);
        console.log('node isolation', 'ms', Math.round(performance.now() - projection));
        await withObserverController(path.join(path.dirname(monitor), 'monitor-session-test.exe'),
            [image('ntmon'), String(instance), String(live.carrier.pid)], async send => {
                const elapsed = await loseService(wow, native, live);
                console.log('service loss', 'ms', elapsed);
                releaseSlot(); // Both clients exited. Only one restarts.
                const lost = performance.now();
                await send('L', 'lost', 12000);
                console.log('monitor lost', 'ms', Math.round(performance.now() - lost));
                const restart = performance.now();
                const next = launch('restart', mine, true);
                const fresh = await tree(next, false);
                assert.notEqual(fresh.worker.pid, survivorPid);
                await drive(next, fresh.worker, true);
                console.log('restart menu', 'ms', Math.round(performance.now() - restart));
                const restored = performance.now();
                await send('R', 'restored', 12000);
                console.log('monitor restored', 'ms', Math.round(performance.now() - restored));
                const close = performance.now();
                assert.match(await manage(instance, '--close-wow-task'), /accepted selected live node close/);
                await returned(next, 0);
                console.log('close WOW task', 'ms', Math.round(performance.now() - close));
                console.log('WOW recovery', JSON.stringify({service: live.service.pid, worker: live.worker.pid,
                    restarted: fresh.worker.pid, survivor: survivorPid, lossMs: elapsed, ms: Math.round(performance.now() - started)}));
            }, () => true, 15000);
    } finally {
        controller.abort();
        await Promise.allSettled(launches.map(client => client.done));
    }
}
