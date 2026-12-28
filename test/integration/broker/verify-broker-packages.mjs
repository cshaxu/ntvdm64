import { privateDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, requirePrivateDesktop,
    runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { findPackageProcess, pinTestProcess, stopTestPackageProcess } from '../observation/pinned-test-process.mjs';
import { withTestInputEvent } from '../observation/test-input-event.mjs';

const modes = {
    identity: [['Fixture'], ['ScopeDll']],
    'copy-identity': [['PackageRoot'], ['Observer']],
    'fresh-stage': [['PackageRoot', 'RpcProbe', 'Observer', 'TempRoot'], []],
    lifecycle: [['PackageRoot'], ['Observer', 'Fault']],
    isolation: [['PackageA', 'PackageB'], ['Observer']],
    'session-isolation': [['PackageA', 'PackageB', 'Observer', 'TempRoot'], ['Kind']]
};
const [mode, ...args] = process.argv.slice(2);
assert(Object.hasOwn(modes, mode), 'Choose one of: ' + Object.keys(modes).join(', '));
const [required, optional] = modes[mode];
const options = fixtureOptions(['OutputRoot', ...required], optional, args);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, options.OutputRoot)]);
const observer = mode === 'identity' ? undefined : fs.realpathSync(options.Observer ??
    path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const packageBinaries = roots => roots.map(root => packageBinaryRoot(fs.realpathSync(root)));
const text = file => fs.readFileSync(file, 'utf8');

async function useProcesses(output, operation) {
    const jobs = [];
    try {
        return await operation((name, image, args = [], timeout = 10000, env) => {
            const stdout = path.join(output, name + '.stdout');
            const control = new AbortController(), stopped = new Error('Owned test requested exit');
            let ended = false;
            const completion = runOwned(image, args, { cwd: output, stdout, stderr: path.join(output, name + '.stderr'),
                timeout, env, signal: control.signal })
                .then(result => ({ result }), error => ({ error })).finally(() => { ended = true; });
            const result = async () => {
                const { result, error } = await completion;
                if (error) throw error;
                return result;
            };
            const stop = async () => {
                if (!ended) control.abort(stopped);
                const { error } = await completion;
                if (error && error !== stopped) throw error;
            };
            const job = { name, stdout, ended: () => ended, result, stop };
            jobs.push(job);
            return job;
        });
    } finally {
        await Promise.all(jobs.map(job => job.stop()));
    }
}

async function until(job, marker, timeout) {
    const deadline = Date.now() + timeout;
    do {
        assert(!job.ended(), job.name + ' exited before readiness');
        if (fs.existsSync(job.stdout) && marker.test(text(job.stdout))) return;
        await delay(25);
    } while (Date.now() < deadline);
    throw new Error(job.name + ' readiness deadline');
}

async function identity() {
    const source = fs.realpathSync(options.Fixture);
    const moduleSource = options.ScopeDll && fs.realpathSync(options.ScopeDll);
    return useProcesses(out, async launch => {
        async function invoke(name, args, code = 0) {
            const job = launch(name, source, args);
            assert.equal((await job.result()).exit, code, name + ' failed');
            return text(job.stdout).trim();
        }
        const zero = await invoke('default', ['accept']);
        assert.match(zero, /-0$/);
        assert.equal(await invoke('zero', ['--id=000', 'accept']), zero);
        const high = await invoke('max', ['--id=4294967295', 'accept']);
        assert.match(high, /-4294967295$/);
        for (const [index, id] of ['', '-1', '+1', '0x1', '4294967296', ' 1', '1 '].entries())
            await invoke('invalid-' + index, ['--id=' + id, 'accept'], 87);
        if (moduleSource) {
            assert.equal(await invoke('module', ['--id=4294967295', 'accept', moduleSource]), high);
            assert.equal(await invoke('match', ['check', moduleSource]), 'image-error=0');
        }
        const missing = path.join(out, 'missing.dll');
        assert.match(await invoke('missing', ['check', missing]), /^image-error=(2|126)$/);
        assert.equal(await invoke('foreign', ['check', path.join(process.env.SystemRoot, 'system32', 'kernel32.dll')]), 'image-error=1306');
        return { endpoints: [zero, high], moduleScope: Boolean(moduleSource), mixedRejected: true, missingRejected: true };
    });
}

const ids = [process.pid, process.pid + 1];
const idArg = i => '--id=' + ids[i];
async function twoCopies() {
    return withPhysicalRuntimeStage(options.PackageRoot, observer, (first, binaryA) =>
        withPhysicalRuntimeStage(options.PackageRoot, observer, (second, binaryB) =>
            useProcesses(out, async launch => {
                const images = [binaryA, binaryB].map(binary => path.join(binary, 'ntsrv.exe'));
                const broker = launch('first', images[0], [idArg(0)], 20000);
                await until(broker, /basesrv: listening/, 10000);
                assert.notEqual((await launch('second', images[1], [idArg(0)]).result()).exit, 0, 'Duplicate broker acquired the endpoint');
                assert(!broker.ended(), 'Duplicate broker disturbed the owner');
                return { run16Id: ids[0], duplicateRejected: true, ownerAlive: true };
            })));
}

async function serviceIsolation(roots, output, rpc) {
    const bins = packageBinaries(roots), brokers = bins.map(bin => path.join(bin, 'ntsrv.exe'));
    return useProcesses(output, async launch => {
        const services = brokers.map((broker, i) => launch('service-' + i, broker, [idArg(i)], 40000));
        await Promise.all(services.map(service => until(service, /basesrv: listening/, 8000)));
        const clients = bins.map((bin, i) => launch('client-' + i, rpc ?? path.join(bin, 'rpc-probe.exe'), ['hold', '20000', idArg(i)], 30000));
        await Promise.all(clients.map(client => until(client, /^CONNECTED\s*$/m, 15000)));
        assert(services.every(server => !server.ended()), 'Both services must be running');
        for (const mode of ['badapp', 'reject']) {
            const rejected = launch(mode, rpc ?? path.join(bins[0], 'rpc-probe.exe'), [mode, '0', idArg(0)]);
            assert.equal((await rejected.result()).exit, 0, mode + ' version rejection');
        }
        const duplicate = launch('duplicate', brokers[1], [idArg(0)]);
        assert.notEqual((await duplicate.result()).exit, 0);
        await services[0].stop();
        assert(!services[1].ended() && !clients[1].ended(), 'Stopping A disturbed B');
        const again = launch('client-b-again', rpc ?? path.join(bins[1], 'rpc-probe.exe'), ['hold', '100', idArg(1)]);
        assert.equal((await again.result()).exit, 0, 'B failed to reconnect');
        assert.match(text(again.stdout), /^CONNECTED\s*$/m);
        const missing = launch('client-a-after-stop', rpc ?? path.join(bins[0], 'rpc-probe.exe'), ['hold', '100', idArg(0)]);
        assert.notEqual((await missing.result()).exit, 0, 'A fell through to B');
        return { ids, bothConnected: true, sameIdentityRejected: true, reconnectedB: true, noFallthrough: true };
    });
}

async function sessionIsolation(roots, output, kind) {
    const binaries = packageBinaries(roots);
    assert(['dos', 'native'].includes(kind), 'Unknown session kind');
    requirePrivateDesktop(observer, path.join(output, 'environment.txt'));
    const keep = ['systemroot', 'windir', 'comspec', 'pathext', 'systemdrive', 'number_of_processors',
        'processor_architecture', 'processor_identifier', 'os'];
    const env = Object.fromEntries(Object.entries(process.env).filter(([name]) => keep.includes(name.toLowerCase())));
    const system = path.join(process.env.SystemRoot, 'System32');
    env.PATH = system;
    env.TEMP = env.TMP = fs.realpathSync(options.TempRoot);
    Object.assign(env, privateDesktop, { MVDM_OBSERVER_SHORT_HISTORY: '1' });
    return useProcesses(output, async launch => {
        const sessions = roots.map((root, i) => {
            const name = 'session-' + i, binary = binaries[i];
            const report = path.join(output, name + '.report.txt');
            const target = kind === 'dos' ? path.join(binary, 'COMMAND.COM') : path.join(system, 'cmd.exe');
            const job = launch(name, observer, [path.join(binary, 'run16.exe'), root, report, target, '/c', 'exit',
                '--observation-timeout-ms', '20000', '--observe-run16-id', String(ids[i])], 40000, env);
            return { job, report };
        });
        await Promise.all(sessions.map(async ({ job, report }) => {
            assert.equal((await job.result()).exit, 0, job.name + ' observer error');
            assert.match(text(report), /^result=exited\s*$/m);
            assert.match(text(report), /^exit=0x00000000\s*$/m);
        }));
        return { ids, kind, exits: [0, 0] };
    });
}

async function freshStages() {
    const roots = [options.PackageRoot, options.PackageRoot];
    const rpcOut = path.join(out, 'rpc'), dosOut = path.join(out, 'dos');
    fs.mkdirSync(rpcOut);
    fs.mkdirSync(dosOut);
    for (const id of ids)
        assertNoConflictingPackageBroker(observer, path.join(packageBinaryRoot(options.PackageRoot), 'ntsrv.exe'), id);
    const isolation = await serviceIsolation(roots, rpcOut, fs.realpathSync(options.RpcProbe));
    const sessions = await useProcesses(dosOut, async launch => {
        const broker = path.join(packageBinaryRoot(options.PackageRoot), 'ntsrv.exe');
        const services = ids.map((id, i) => launch('dos-service-' + i, broker, [idArg(i)], 50000));
        await Promise.all(services.map(service => until(service, /basesrv: listening/, 8000)));
        return sessionIsolation(roots, dosOut, 'dos');
    });
    return { isolation, sessions, sharedRoot: fs.realpathSync(options.PackageRoot) };
}

async function lifecycle() {
    const fault = options.Fault ?? 'worker';
    assert(['worker', 'launcher', 'frontend', 'broker'].includes(fault), 'Unknown direct DOS lifecycle fault');
    requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
    return withPhysicalRuntimeStage(options.PackageRoot, observer, (stage, binary) =>
        useProcesses(out, async launch => {
            saveRuntimeManifest(stage, path.join(out, 'runtime-manifest.json'));
            const brokerImage = path.join(binary, 'ntsrv.exe');
            const workerImage = path.join(binary, 'ntvdm.exe').toLowerCase();
            const rows = () => runtimePackageUsers(observer, stage).split(/\r?\n/).filter(Boolean).map(line => {
                const [pid, image] = line.split('\t');
                return { pid: Number(pid), image };
            });
            async function workers(count, prompts = []) {
                const deadline = Date.now() + 12500;
                do {
                    const current = rows().filter(row => row.image.toLowerCase() === workerImage);
                    if (current.length === count && prompts.every(name => {
                        const file = path.join(out, name + '.txt.pre-input-console.txt.console.txt');
                        return fs.existsSync(file) && /[a-z]:\\[^\r\n]*>/i.test(text(file));
                    })) return current;
                    await delay(40);
                } while (Date.now() < deadline);
                writeJson(path.join(out, 'readiness-failure.json'), { count, prompts, live: rows() });
                throw new Error('Expected ' + count + ' live DOS workers with COMMAND prompts');
            }

            const system = path.join(process.env.SystemRoot, 'System32');
            const env = { ...process.env, PATH: binary + ';' + system,
                TEMP: stage, TMP: stage, ...privateDesktop, MVDM_OBSERVER_SHORT_HISTORY: '1' };
            for (const key of ['MVDM_OBSERVER_OWN_JOB', 'MVDM_OBSERVER_WINDOW_INPUT',
                'MVDM_OBSERVER_HOLD_INPUT', 'MVDM_OBSERVER_INPUT_GATE']) delete env[key];
            function observe(name, target, gate) {
                const report = path.join(out, name + '.txt');
                const args = [path.join(binary, 'run16.exe'), stage, report, path.join(binary, target),
                    '--observation-timeout-ms', '25000', '--observe-run16-id', String(ids[0])];
                const childEnv = { ...env };
                if (gate) {
                    const marker = 'LIFECYCLE-' + name.toUpperCase();
                    args.push('--observe-console-input-text', 'echo ' + marker + '\rexit\r');
                    childEnv.MVDM_OBSERVER_INPUT_GATE = gate.name;
                }
                const job = launch(name, observer, args, 40000, childEnv);
                return async () => {
                    assert.equal((await job.result()).exit, 0, name + ' observer failed');
                    const record = text(report);
                    assert.match(record, /^result=exited\r?$/m, name + ' did not exit');
                    const exit = /^exit=0x([0-9a-f]{8})\r?$/im.exec(record);
                    assert(exit, name + ' has no exit code');
                    return { name, exit: Number.parseInt(exit[1], 16), console: text(report + '.console.txt') };
                };
            }
            // Only change the disposable stage. Restore each
            // member before the manifest is verified, even on a failed launch.
            async function withPeer(name, replacement, operation) {
                const file = path.join(binary, name), saved = file + '.saved';
                fs.renameSync(file, saved);
                try {
                    if (replacement) {
                        fs.copyFileSync(path.join(process.env.SystemRoot, 'system32', 'kernel32.dll'), file, fs.constants.COPYFILE_EXCL);
                    }
                    await operation();
                } finally {
                    if (fs.existsSync(file)) fs.unlinkSync(file);
                    fs.renameSync(saved, file);
                }
            }
            if (fault === 'worker') {
                await withPeer('ntsrv.exe', true, async () => {
                    const rejected = await observe('wrong-broker', 'MEM.EXE')();
                    assert.equal(rejected.exit, 1306, 'Mixed broker must fail before bootstrap');
                    assert.deepEqual(rows(), []);
                });
            }
            const pins = [];
            async function pin(row, name) {
                const handle = await pinTestProcess(observer, row.pid, row.image, path.join(out, name + '.handle'),
                    { watchMs: 45000 });
                pins.push(handle);
                return handle;
            }
            try {
                const concurrent = await withTestInputEvent(observer, async gate => {
                    let first, firstWorker;
                    const start = async () => {
                        first = observe('first', 'COMMAND.COM', gate);
                        [firstWorker] = await workers(1, ['first']);
                    };
                    if (fault === 'worker' || fault === 'broker')
                        await withPeer('WOW32.DLL', fault === 'broker', start);
                    else await start();
                    const initial = rows();
                    const firstLauncher = findPackageProcess(initial, binary, 'run16.exe');
                    const firstFrontend = findPackageProcess(initial, binary, 'ntcon.exe');
                    const second = observe('peer', 'COMMAND.COM', gate);
                    const finish = [first, second];
                    const running = await workers(2, ['first', 'peer']);
                    const service = await pin(findPackageProcess(rows(), binary, 'ntsrv.exe'), 'first-broker');
                    const firstProcess = await pin(firstWorker, 'first-worker');
                    const victim = fault === 'worker' ? firstProcess : fault === 'broker' ? service :
                        await pin(fault === 'launcher' ? firstLauncher : firstFrontend, 'interrupted-' + fault);
                    const peerRow = running.find(row => row.pid !== firstWorker.pid);
                    assert(running.some(row => row.pid === firstWorker.pid), 'First DOS worker was replaced');
                    const peer = await pin(peerRow, 'surviving-worker');
                    const duplicate = await launch('duplicate', brokerImage).result();
                    assert.equal(duplicate.exit, 1740, 'Same-package duplicate did not reject the endpoint');
                    assert(service.alive() && peer.alive() && victim.alive(), 'Duplicate disturbed the live package');
                    const role = fault === 'worker' ? 'worker' : 'chain-' + fault;
                    const stopped = await stopTestPackageProcess(observer, stage, role, victim, path.join(out, 'stop-' + fault));
                    assert.equal(stopped.exit, 0, 'Could not stop the exact staged ' + fault);
                    const victimExit = await victim.exit();
                    if (fault === 'launcher') assert(firstProcess.alive(), 'Launcher loss stopped the admitted worker');
                    if (fault === 'frontend') await firstProcess.exit();
                    if (fault !== 'broker') assert(peer.alive() && service.alive(), 'Fault disturbed another participant');
                    await gate.release();
                    const [failed, survived] = await Promise.all(finish.map(complete => complete()));
                    if (fault === 'frontend') assert.notEqual(failed.exit, 0, 'Frontend loss reported success');
                    else assert.equal(failed.exit, { worker: 1067, launcher: 0xffffffff, broker: 6 }[fault],
                        'Wrong explicit exit for first launcher');
                    assert.equal(survived.exit, fault === 'broker' ? 6 : 0, 'Wrong peer launcher exit');
                    if (fault !== 'broker') assert.match(survived.console, /^\[\d+\]\s+LIFECYCLE-PEER[ \t]*\r?$/m,
                        'Unrelated guest did not print the actual command output');
                    if (fault === 'broker') await Promise.all([firstProcess.exit(), peer.exit()]);
                    const residualWorker = fault === 'launcher' && firstProcess.alive();
                    if (residualWorker) {
                        const request = await stopTestPackageProcess(observer, stage, 'worker', firstProcess,
                            path.join(out, 'retire-surviving-worker'));
                        assert.equal(request.exit, 0, 'Could not retire the observed surviving worker');
                        await firstProcess.exit();
                    }
                    return { service, victimExit, residualWorker, duplicate: duplicate.exit,
                        outcomes: [failed, survived].map(({ name, exit }) => ({ name, exit })) };
                });
                await workers(0);
                if (fault !== 'worker') {
                    const mem = await observe('after-fault', 'MEM.EXE')();
                    assert.equal(mem.exit, 0, 'Fresh MEM failed after the direct fault');
                    assert.match(mem.console, /bytes available XMS memory/i, 'No actual MEM output after the direct fault');
                    return { fault, victimExit: concurrent.victimExit, residualWorker: concurrent.residualWorker,
                        duplicate: concurrent.duplicate, outcomes: concurrent.outcomes, freshMemExit: 0,
                        verifiedBeforeContainment: true };
                }
                const grace = Number(/#define COMMON_PROTOCOL_LIFECYCLE_GRACE_MS (\d+)u/.exec(
                    text(path.join(repo, 'src/common/protocol/frontend_lifecycle_interface.h')))?.[1]);
                assert(Number.isInteger(grace) && grace > 0 && grace <= 15000, 'Unexpected production idle deadline');
                await withTestInputEvent(observer, async gate => {
                    const complete = observe('grace-arrival', 'COMMAND.COM', gate);
                    await workers(1, ['grace-arrival']);
                    assert.equal(findPackageProcess(rows(), binary, 'ntsrv.exe').pid, concurrent.service.pid,
                        'New client did not acquire the existing broker');
                    await delay(grace + 100);
                    assert(concurrent.service.alive(), 'Old idle deadline retired an active broker');
                    await gate.release();
                    assert.equal((await complete()).exit, 0, 'Arriving client did not complete');
                });
                assert.equal(await concurrent.service.exit(), 0, 'Empty broker did not retire normally');
                const restarted = await withTestInputEvent(observer, async gate => {
                    const complete = observe('restarted', 'COMMAND.COM', gate);
                    await workers(1, ['restarted']);
                    const service = await pin(findPackageProcess(rows(), binary, 'ntsrv.exe'), 'restarted-broker');
                    assert.notEqual(service.created, concurrent.service.created, 'Restart did not create a fresh broker');
                    await gate.release();
                    assert.equal((await complete()).exit, 0, 'Fresh broker did not serve the next command');
                    assert.equal(await service.exit(), 0, 'Fresh broker did not retire normally');
                    return { pid: service.pid, created: service.created };
                });
                assert.equal(runtimePackageUsers(observer, stage), '', 'Package users remain before cleanup');
                return { broker: concurrent.service.pid, created: concurrent.service.created, restarted,
                    workerExit: concurrent.victimExit, duplicate: concurrent.duplicate, outcomes: concurrent.outcomes,
                    idleDeadlineMs: grace, beforeScopeCleanup: true };
            } finally {
                await Promise.all(pins.map(handle => handle.close()));
            }
        }), { retireOwnedUsers: true });
}

const roots = [options.PackageA, options.PackageB].map(root => root && fs.realpathSync(root));
const run = {
    identity, 'copy-identity': twoCopies, 'fresh-stage': freshStages, lifecycle,
    isolation: () => serviceIsolation(roots, out),
    'session-isolation': () => sessionIsolation(roots, out, options.Kind ?? 'dos')
};
const result = await run[mode]();
writeJson(path.join(out, 'result.json'), { mode, ...result });
console.log('PASS broker packages ' + mode);
