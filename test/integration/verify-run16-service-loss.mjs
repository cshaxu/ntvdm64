import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, runOwned, writeJson } from '../support/fixture-process.mjs';
import { pinTestProcess, processRowsForImage, stageProcessRows, stopTestPackageProcess } from './observation/pinned-test-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const args = process.argv.slice(2);
const options = [];
let requireCleanup = false;
for (let index = 0; index < args.length; ++index) {
    const option = args[index].toLowerCase();
    if (option === '-requirecarriercleanup' || option === '--require-carrier-cleanup') {
        assert(!requireCleanup, 'Duplicate carrier-cleanup flag');
        requireCleanup = true;
        continue;
    }
    options.push(option, args[++index]);
}
const input = fixtureOptions(['PackageRoot', 'BuildRoot', 'Observer'], ['ReadinessProbe', 'Kind'], options);
const kind = (input.Kind ?? 'native').toLowerCase();
assert(['native', 'wow'].includes(kind), 'Invalid service-loss target');
const wow = kind === 'wow';
assert(!wow || input.ReadinessProbe, 'WOW requires the private-desktop readiness probe');
const readiness = wow ? fs.realpathSync(input.ReadinessProbe) : null;
const observer = fs.realpathSync(input.Observer);
const root = buildOwnedPath(input.BuildRoot);
fs.mkdirSync(root);
const out = name => path.join(root, name);
const cmd = path.join(process.env.SystemRoot, 'System32', 'cmd.exe');
const ping = path.join(process.env.SystemRoot, 'System32', 'PING.EXE');

function untilDeadline(operation, deadline, message) {
    const control = new AbortController();
    return Promise.race([
        operation,
        delay(Math.max(0, deadline - performance.now()), undefined, { signal: control.signal }).then(() => { throw new Error(message); })
    ]).finally(() => control.abort());
}

await withPhysicalRuntimeStage(input.PackageRoot, observer, async (stage, binary) => {
    saveRuntimeManifest(stage, out('stage-manifest.json'));
    const env = { ...process.env, TEMP: stage, TMP: stage, ...privateDesktop };
    for (const name of Object.keys(env)) if (name.toUpperCase() === 'PATH') delete env[name];
    env.PATH = binary + ';' + path.dirname(cmd);
    const launcher = path.join(binary, 'run16.exe');
    const target = wow ? ['--wait', path.join(stage, 'WINMINE.EXE')] : [cmd, '/d', '/c', 'ping -n 30 127.0.0.1 >nul'];
    const report = out('observer.txt');
    const controller = new AbortController();
    const pinned = [];
    let observerPid;
    let observerDone = false;
    let targetHold;
    let descendantHold;
    const observed = runOwned(observer, [launcher, stage, report, ...target, '--observation-timeout-ms', '30000'], {
        cwd: stage, env, stdout: out('observer.log'), timeout: 36000, signal: controller.signal,
        onSpawn: pid => { observerPid = pid; }
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { observerDone = true; });

    async function pin(row, role) {
        const held = await pinTestProcess(observer, row.pid, row.image, out(role + '.txt'));
        pinned.push(held);
        return held;
    }

    async function waitForRow(select, deadline, description) {
        while (!observerDone && performance.now() < deadline) {
            const row = select();
            if (row) return row;
            await delay(30);
        }
        throw new Error(description);
    }

    function unique(rows, predicate) {
        const matches = rows.filter(predicate);
        assert(matches.length <= 1, 'Ambiguous test process identity');
        return matches[0];
    }

    async function nativeChild(image, parent, role, deadline) {
        const row = await waitForRow(() => unique(processRowsForImage(image), item => item.parent === parent),
            deadline, 'Missing live descendant: ' + role);
        return pin(row, role);
    }

    try {
        const readyBy = performance.now() + 10000;
        const carrierImage = path.join(binary, wow ? 'ntvdm.exe' : 'ntvwm.exe');
        const serviceImage = path.join(binary, 'ntsrv.exe');
        const live = await waitForRow(() => {
            const rows = stageProcessRows(stage, observerPid);
            const service = unique(rows, row => row.image.toLowerCase() === serviceImage.toLowerCase());
            const carrier = unique(rows, row => row.image.toLowerCase() === carrierImage.toLowerCase());
            if (service && carrier) return { service, carrier };
        }, readyBy, 'No exact-package admitted worker');
        assert.equal(live.carrier.parent, live.service.pid, 'Staged broker did not create the carrier');
        const carrier = await pin(live.carrier, 'carrier-handle');
        const service = await pin(live.service, 'service-handle');
        if (wow) {
            const receipt = await runOwned(readiness, [String(carrier.pid), 'NTVDMConsoleTest-' + observerPid, out('mine'), '0', '--ready-only'],
                { cwd: stage, env, stdout: out('readiness.txt'), timeout: 12000 });
            assert.equal(receipt.exit, 0, 'Private-desktop WOW readiness failed');
        } else {
            targetHold = await nativeChild(cmd, carrier.pid, 'target-handle', readyBy);
            descendantHold = await nativeChild(ping, targetHold.pid, 'descendant-handle', readyBy);
        }
        assert(service.alive() && carrier.alive() && !observerDone, 'Service or carrier exited before injection');
        writeJson(out('injection.json'), {
            kind, observer: observerPid, service: service.pid, worker: carrier.pid, target: targetHold?.pid ?? 0,
            descendant: descendantHold?.pid ?? 0, serviceCreationFileTime: service.created, image: service.image
        });

        const started = performance.now();
        const deadline = started + 10000;
        const injected = await stopTestPackageProcess(observer, stage, 'broker', service, out('stop-service.txt'));
        assert.equal(injected.exit, 0, 'Could not stop the pinned package broker');
        assert.equal(await untilDeadline(service.exit(), deadline, 'Injected service did not exit'), 1223);
        const completion = await untilDeadline(observed, deadline, 'Run16 did not return after service loss');
        if (completion.error) throw completion.error;
        assert.equal(completion.receipt.exit, 0, 'Native observer did not complete');
        const record = fs.readFileSync(report, 'utf8');
        assert.match(record, /^result=exited\r?$/m);
        assert.match(record, /^exit=0x00000006\r?$/mi, 'Run16 did not return ERROR_INVALID_HANDLE');

        if (requireCleanup) {
            const carrierCode = await untilDeadline(carrier.exit(), deadline, 'Carrier did not retire within ten seconds');
            for (const [name, held] of [['target', targetHold], ['descendant', descendantHold]]) {
                if (held) await untilDeadline(held.exit(), deadline, 'Native CUI ' + name + ' survived carrier loss');
            }
            const subjects = wow ? 'WOW carrier' : 'Native carrier, CMD and PING';
            fs.writeFileSync(out('carrier-cleanup.txt'), 'PASS ' + subjects +
                ' retired before containment; carrier exit=' + carrierCode + '\n');
        }
        const summary = 'PASS authenticated service loss: Run16 returned 6 in ' +
            Math.round(performance.now() - started) + 'ms\n';
        fs.writeFileSync(out('result.txt'), summary);
        process.stdout.write(summary);
    } finally {
        // The CUI fixture runs a finite command. Join any surviving children
        // after recording the result, so containment cannot satisfy the gate.
        controller.abort();
        await observed;
        try {
            await Promise.all([targetHold, descendantHold].filter(Boolean).map(held => held.exit()));
        } finally {
            await Promise.all(pinned.map(held => held.close()));
        }
    }
}, { retireOwnedUsers: true });
