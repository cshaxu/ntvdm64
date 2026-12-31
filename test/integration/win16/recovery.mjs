import { awaitReceipt } from './receipts.mjs';
import { join } from '../../support/gate-budget.mjs';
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

const system = name => path.join(process.env.SystemRoot, 'System32', name + '.exe');

// Both services run in one job. Select by ancestry from the launcher observer.
export async function observeTree(observer, cwd, bin, pid, signal, native = false) {
    const image = name => path.join(bin, name + '.exe');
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
        assert.equal(found.length, 1, 'Expected one ' + file + ' under ' + pid + ': ' + JSON.stringify(rows));
        return found[0];
    }
    const service = child(image('ntsrv'), child(image('run16')));
    const worker = child(image('ntvdm'), service);
    if (!native) return {service, worker};
    const carrier = child(image('ntvwm'), service);
    const shell = child(system('cmd'), carrier);
    return {service, worker, carrier, shell, descendant: child(target, shell)};
}

function timed(start, label) {
    const end = performance.now();
    console.log(label, 'ms', Math.round(end - start));
    return end;
}

function verifyIsolation(mixed, primary, live, closedRoot, survivorPid) {
    assert(!mixed.some(r => r.key === closedRoot), 'Closed DOS root still present');
    const worker = pid => mixed.find(row => row.category === 2 && row.pid === pid);
    const wowNode = worker(live.worker.pid);
    assert(wowNode && worker(live.carrier.pid), JSON.stringify(mixed));
    assert(!primary.some(r => r.pid === live.worker.pid || r.pid === live.carrier.pid));
    assert(primary.some(row => row.category === 2 && row.pid === survivorPid));
    assert(!mixed.some(row => row.pid === survivorPid));
    const tasks = mixed.filter(row => row.category === 3);
    assert(tasks.some(row => /winmine/i.test(row.image)), JSON.stringify(mixed));
    assert(wowNode.kind === 1 && !wowNode.depth);
    for (const row of tasks) {
        assert(!row.pid && row.depth === 1 && row.parent === wowNode.key && row.actions <= 1 && row.image);
    }
}

async function returned(client, code) {
    const {receipt, error} = await client.done;
    if (error) throw error;
    assert.equal(receipt.exit, 0, client.name);
    assert.match(receipt.stdout, /^result=exited\r?$/m);
    assert.equal(Number(/^exit=(0x[0-9a-f]+)\r?$/im.exec(receipt.stdout)?.[1]), code, client.name);
}

function withPins(observer, rows, action) {
    const args = rows.flatMap(row => [String(row.pid), row.image]);
    return withObserverController(observer, ['--watch-process-group', ...args], async send => {
        const pinned = await send('P', /^\d+:[\da-f]{16}( \d+:[\da-f]{16})*$/i);
        const pins = pinned.split(' ').map(pair => pair.split(':'))
            .map(([pid, created]) => ({pid: Number(pid), created}));
        assert.deepEqual(pins.map(p => p.pid), rows.map(r => r.pid));
        await action(pins);
        const codes = (await send('E', /^\d+( \d+)*$/, 30000)).split(' ').map(Number);
        assert.equal(codes.length, rows.length);
        return codes;
    });
}

async function loseService(observer, bin, signal, wow, native, live) {
    const peers = [live.service, live.worker, live.carrier, live.shell, live.descendant];
    const loss = performance.now();
    const retired = withPins(observer, peers, async ([broker]) => {
        assert(!wow.ended && !native.ended);
        const injected = await stopTestPackageProcess(observer, path.dirname(bin), 'broker', broker);
        assert.equal(injected.exit, 0, injected.stderr);
    });
    const finish = Promise.all([returned(wow, 6), returned(native, 6), retired]);
    const [, , codes] = await Promise.race([finish, delay(Math.max(0, 10000 - (performance.now() - loss)),
        null, {signal}).then(() => assert.fail('Service loss did not retire its clients within 10 s'))]);
    assert.equal(codes[0], 1223);
    return Math.round(performance.now() - loss);
}

// Call while the first desktop is still live, before its normal game actions.
// The disposable instance uses that observer's PID, never the user's instance.
export async function recoverDesktop({cwd, bin, observer, tool, out, env, instance, primaryWorker, monitor, target, survivor, releaseSlot}) {
    const started = performance.now();
    assert(instance > 0 && instance !== process.pid);
    const image = name => path.join(bin, name + '.exe');
    const controller = new AbortController();
    const launches = [];
    // Neither inherited kill-on-close containment nor a second instance's
    // retirement records may provide evidence for the main desktop.
    const inherited = Object.fromEntries(Object.entries(env).filter(([key]) =>
        !/^MVDM_(?:OBSERVER_|WOW_WINDOW_TRACE_PATH$)/i.test(key)));
    const options = {cwd, env: {...inherited, ...privateDesktop}, signal: controller.signal};
    assertNoConflictingPackageBroker(observer, image('ntsrv'), instance);

    function launch(name, args = ['--wait', target], env = options.env) {
        const {promise: started, resolve} = Promise.withResolvers();
        const client = {name, started};
        // Do not put the guest in a kill-on-close observer job. The service
        // loss itself must retire both workers and the native process tree.
        client.done = runConsole(observer, [image('run16'), cwd, '-', ...args,
            '--observation-timeout-ms', '30000', '--observe-run16-id', String(instance)], {
            ...options, env, timeout: 36000, onSpawn: resolve
        }).then(receipt => ({receipt}), error => ({error})).finally(() => { client.ended = true; resolve(0); });
        launches.push(client.done);
        return client;
    }

    async function tree(client, native) {
        const pid = await client.started;
        assert(pid, client.name);
        const rows = await observeTree(observer, cwd, bin, pid, controller.signal, native);
        return {...rows, desktop: 'NTVDMConsoleTest-' + pid};
    }

    async function manage(command, id = instance, ...args) {
        const result = await runOwned(monitor, [command, ...args.map(String), '--id=' + id], {...options, timeout: 18000});
        assert.equal(result.exit, 0, command + ' ' + result.stderr + result.stdout);
        return result.stdout;
    }
    const snapshot = async id => JSON.parse(await manage('--tree-json', id));

    // Closing the DOS root must not retire the same service's live WOW worker.
    async function replacePeer(wow) {
        const start = performance.now();
        const ready = path.join(cwd, 'PEER.OK');
        assert(!fs.existsSync(ready));
        fs.writeFileSync(path.join(cwd, 'PEER.BAT'), '@echo READY>PEER.OK\r\n@pause\r\n', {flag: 'wx'});
        const dos = launch('dos', [path.join(bin, 'COMMAND.COM'), '/c', 'PEER.BAT'], inherited);
        // PEER.BAT is already executing under the registered DOS worker.
        // Its PAUSE keeps that worker alive through selection and pinning.
        await awaitReceipt(ready, 5, 12000, dos.done);
        const rows = await snapshot();
        const row = rows.find(r => r.category === 2 && r.kind === 0 && r.depth === 1);
        assert(row, 'Missing live DOS peer');
        const root = rows.find(r => r.category === 1 && r.key === row.parent);
        assert(root && root.actions);
        const codes = await withPins(observer, [{pid: root.pid, image: image('ntcon')}, {pid: row.pid, image: image('ntvdm')}], async () => {
            assert(!dos.ended, 'DOS peer exited before close');
            assert.equal(fs.readFileSync(ready, 'ascii').trim(), 'READY');
            assert.match(await manage('--close-node', instance, 1, root.pid), /accepted selected live node close/);
        });
        assert.deepEqual(codes, [0, 255]);
        await returned(dos, 0);
        timed(start, 'DOS peer close');
        // Reuse the peer slot only after both pinned processes and the launcher exited.
        const native = launch('native', [system('cmd'), '/d', '/c', 'ping -n 30 127.0.0.1 >nul'], inherited);
        return {closedRoot: root.key, native, live: await tree(wow, true)};
    }

    async function drive(exe, args, timeout, expected) {
        const result = await runOwned(tool(exe), args, {...options, timeout});
        assert.equal(result.exit, 0, exe + ' ' + result.stderr);
        assert.match(result.stdout, expected);
    }

    async function restart(send, survivorPid) {
        let mark = performance.now();
        await send('L', 'lost', 12000);
        mark = timed(mark, 'monitor lost');
        const next = launch('restart');
        const fresh = await tree(next);
        assert.notEqual(fresh.worker.pid, survivorPid);
        // R waits for the live WIN16 row. The game menu has no dependency
        // on that repaint. Both must succeed before closing the new task.
        const menu = drive('wow-multi-dialog.exe',
            [String(fresh.worker.pid), 'winmine', '1', fresh.desktop, '--keep-open'],
            60000, /^PASS menu dialog and parent recovery\r?$/m);
        await join([menu, send('R', 'restored', 12000)]);
        mark = timed(mark, 'restart menu and monitor restored');
        assert.match(await manage('--close-wow-task'), /accepted selected live node close/);
        await returned(next, 0);
        timed(mark, 'close WOW task');
        return fresh.worker.pid;
    }

    try {
        const wow = launch('wow');
        const initial = await tree(wow);
        const board = drive('wow-mine-host.exe',
            [String(initial.worker.pid), initial.desktop, out('loss-board'), '0', '--ready-only'],
            12000, /^PASS owned private-desktop game ready;/m);
        const [{closedRoot, native, live}, , survivorPid] = await join([replacePeer(wow), board, primaryWorker]);
        assert.notEqual(initial.worker.pid, survivorPid);
        assert.deepEqual(live.worker, initial.worker);
        assert.deepEqual(live.service, initial.service);
        // The two disjoint services must each see only their own live rows.
        const projection = performance.now();
        const isolated = join([snapshot(), snapshot(survivor)]).then(([mixed, primary]) => {
            verifyIsolation(mixed, primary, live, closedRoot, survivorPid);
            timed(projection, 'node isolation');
        });
        // The monitor opens a read-only detail. Keep both services alive
        // until the snapshot checks and the monitor are ready.
        const monitorReady = withObserverController(path.join(path.dirname(monitor), 'monitor-session-test.exe'),
            [image('ntmon'), String(instance), String(live.carrier.pid)], async send => {
                await isolated;
                const elapsed = await loseService(observer, bin, controller.signal, wow, native, live);
                console.log('service loss', 'ms', elapsed);
                releaseSlot(); // Both clients exited. Only one restarts.
                const restarted = await restart(send, survivorPid);
                console.log('WOW recovery', JSON.stringify({service: live.service.pid, worker: live.worker.pid,
                    restarted, survivor: survivorPid, lossMs: elapsed, ms: Math.round(performance.now() - started)}));
            }, () => true, 15000);
        await join([isolated, monitorReady]);
    } finally {
        controller.abort();
        await Promise.all(launches);
    }
}
