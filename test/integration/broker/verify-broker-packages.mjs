import assert from 'node:assert/strict';
import { randomUUID } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, readPackageIdentity, requirePrivateDesktop,
    runtimePackageUsers, saveRuntimeManifest, verifiedPackageManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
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
    const tool = path.join(repo, 'build/.ninja/build-tools/ntvdm-package-id.exe');
    const names = ['identity-test.exe', 'ntvdm.exe', 'WOW32.DLL'];
    return useProcesses(out, async launch => {
        const endpoints = [], roots = [];
        async function invoke(name, image, args) {
            const job = launch(name, image, args);
            assert.equal((await job.result()).exit, 0, name + ' failed');
            return text(job.stdout).trim();
        }
        for (let index = 0; index < 2; ++index) {
            const root = path.join(out, 'package-' + index);
            roots.push(root);
            fs.mkdirSync(root);
            const files = names.map(name => path.join(root, name));
            for (const file of files) fs.copyFileSync(source, file, fs.constants.COPYFILE_EXCL);
            if (moduleSource) {
                const module = path.join(root, 'identity-provider.dll');
                fs.copyFileSync(moduleSource, module, fs.constants.COPYFILE_EXCL);
                files.push(module);
            }
            await invoke('write-' + index, tool, [randomUUID(), ...files]);
            const endpoint = await invoke('accept-' + index, files[0], ['accept']);
            endpoints.push(endpoint);
            if (moduleSource) assert.equal(await invoke('accept-module-' + index, source, ['accept', files.at(-1)]), endpoint);
        }
        assert.notEqual(endpoints[0], endpoints[1], 'Distinct packages share an endpoint');
        const [first, second] = roots;
        const participant = path.join(first, 'ntvdm.exe'), fixture = path.join(first, names[0]);
        const check = (name, file) => invoke(name, fixture, ['check', file]);
        assert.equal(await check('accept-worker', participant), 'image-error=0');
        const wow = path.join(first, 'WOW32.DLL');
        fs.copyFileSync(path.join(second, 'WOW32.DLL'), wow);
        assert.equal(await invoke('unused-mixed', fixture, ['accept']), endpoints[0]);
        assert.equal(await check('reject-selected-wow', wow), 'image-error=1306');
        fs.unlinkSync(wow);
        assert.equal(await invoke('unused-missing', fixture, ['accept']), endpoints[0]);
        assert.match(await check('reject-selected-missing', wow), /^image-error=(2|126)$/);
        fs.copyFileSync(path.join(second, 'ntvdm.exe'), participant);
        assert.equal(await check('reject-mixed', participant), 'image-error=1306');
        if (moduleSource) assert.equal(await invoke('independent-module', source,
            ['accept', path.join(first, 'identity-provider.dll')]), endpoints[0]);
        fs.copyFileSync(source, participant);
        assert.equal(await check('reject-missing-resource', participant), 'image-error=1306');
        assert.match(await invoke('reject-unstamped-self', participant, ['reject']), /^identity-error=13$/);
        return { endpoints, moduleScope: Boolean(moduleSource), mixedRejected: true, missingRejected: true };
    });
}

async function twoCopies() {
    return withPhysicalRuntimeStage(options.PackageRoot, observer, (first, binaryA) =>
        withPhysicalRuntimeStage(options.PackageRoot, observer, (second, binaryB) =>
            useProcesses(out, async launch => {
                const images = [binaryA, binaryB].map(binary => path.join(binary, 'ntsrv.exe'));
                const ids = images.map(readPackageIdentity);
                assert(ids[0] && ids[0] === ids[1], 'Copies changed package identity');
                const broker = launch('first', images[0], [], 20000);
                await until(broker, /basesrv: listening/, 10000);
                assert.notEqual((await launch('second', images[1]).result()).exit, 0, 'Duplicate broker acquired the endpoint');
                assert(!broker.ended(), 'Duplicate broker disturbed the owner');
                return { samePackageIdentity: ids[0], duplicateRejected: true, ownerAlive: true };
            })));
}

function distinct(roots) {
    const ids = roots.map(root => verifiedPackageManifest(root)[0].packageId);
    assert.notEqual(ids[0], ids[1], 'Packages must have distinct identities');
    return ids;
}

async function serviceIsolation(roots, output) {
    const ids = distinct(roots);
    const bins = packageBinaries(roots), brokers = bins.map(bin => path.join(bin, 'ntsrv.exe'));
    for (const broker of brokers) assertNoConflictingPackageBroker(observer, broker);
    return useProcesses(output, async launch => {
        const services = brokers.map((broker, i) => launch('service-' + i, broker, [], 40000));
        await Promise.all(services.map(service => until(service, /basesrv: listening/, 8000)));
        const clients = bins.map((bin, i) => launch('client-' + i, path.join(bin, 'rpc-probe.exe'), ['hold', '20000'], 30000));
        await Promise.all(clients.map(client => until(client, /^CONNECTED\s*$/m, 15000)));
        assert(services.every(server => !server.ended()), 'Both services must be running');
        await services[0].stop();
        assert(!services[1].ended() && !clients[1].ended(), 'Stopping A disturbed B');
        assertNoConflictingPackageBroker(observer, brokers[0]);
        assert.throws(() => assertNoConflictingPackageBroker(observer, brokers[1]), /Existing live broker /);
        const again = launch('client-b-again', path.join(bins[1], 'rpc-probe.exe'), ['hold', '100']);
        assert.equal((await again.result()).exit, 0, 'B failed to reconnect');
        assert.match(text(again.stdout), /^CONNECTED\s*$/m);
        const missing = launch('client-a-after-stop', path.join(bins[0], 'rpc-probe.exe'), ['hold', '100']);
        assert.notEqual((await missing.result()).exit, 0, 'A fell through to B');
        return { ids, bothConnected: true, sameIdentityRejected: true, reconnectedB: true, noFallthrough: true };
    });
}

async function sessionIsolation(roots, output, kind) {
    const ids = distinct(roots), binaries = packageBinaries(roots);
    assert(['dos', 'native'].includes(kind), 'Unknown session kind');
    for (const binary of binaries) assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
    requirePrivateDesktop(observer, path.join(output, 'environment.txt'));
    const keep = ['systemroot', 'windir', 'comspec', 'pathext', 'systemdrive', 'number_of_processors',
        'processor_architecture', 'processor_identifier', 'os'];
    const env = Object.fromEntries(Object.entries(process.env).filter(([name]) => keep.includes(name.toLowerCase())));
    const system = path.join(process.env.SystemRoot, 'System32');
    env.PATH = system;
    env.TEMP = env.TMP = fs.realpathSync(options.TempRoot);
    env.MVDM_OBSERVER_PRIVATE_DESKTOP = env.MVDM_OBSERVER_SHORT_HISTORY = '1';
    return useProcesses(output, async launch => {
        const sessions = roots.map((root, i) => {
            const name = 'session-' + i, binary = binaries[i];
            const report = path.join(output, name + '.report.txt');
            const target = kind === 'dos' ? path.join(binary, 'COMMAND.COM') : path.join(system, 'cmd.exe');
            const job = launch(name, observer, [path.join(binary, 'run16.exe'), root, report, target, '/c', 'exit',
                '--observation-timeout-ms', '20000'], 40000, env);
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
    const rpc = path.join(out, 'rpc-probe.exe');
    fs.copyFileSync(options.RpcProbe, rpc, fs.constants.COPYFILE_EXCL);
    const staging = { freshPackageIdentity: true, testFiles: [rpc], bindTestIdentity: true, retireOwnedUsers: true };
    return withPhysicalRuntimeStage(options.PackageRoot, observer, first =>
        withPhysicalRuntimeStage(options.PackageRoot, observer, async second => {
            const roots = [first, second];
            const rpcOut = path.join(out, 'rpc'), dosOut = path.join(out, 'dos');
            fs.mkdirSync(rpcOut);
            fs.mkdirSync(dosOut);
            const isolation = await serviceIsolation(roots, rpcOut);
            const sessions = await sessionIsolation(roots, dosOut, 'dos');
            return { isolation, sessions, cleanedStages: roots };
        }, staging), staging);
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
                TEMP: stage, TMP: stage, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_SHORT_HISTORY: '1' };
            for (const key of ['MVDM_OBSERVER_OWN_JOB', 'MVDM_OBSERVER_WINDOW_INPUT',
                'MVDM_OBSERVER_HOLD_INPUT', 'MVDM_OBSERVER_INPUT_GATE']) delete env[key];
            function observe(name, target, gate) {
                const report = path.join(out, name + '.txt');
                const args = [path.join(binary, 'run16.exe'), stage, report, path.join(binary, target),
                    '--observation-timeout-ms', '25000'];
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
            // Only change the disposable, freshly stamped stage. Restore each
            // member before the manifest is verified, even on a failed launch.
            async function withPeer(name, replacement, operation) {
                const file = path.join(binary, name), saved = file + '.saved';
                fs.renameSync(file, saved);
                try {
                    if (replacement) {
                        const source = path.join(packageBinaryRoot(options.PackageRoot), name);
                        assert.notEqual(readPackageIdentity(source), readPackageIdentity(saved));
                        fs.copyFileSync(source, file, fs.constants.COPYFILE_EXCL);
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
                const grace = Number(/#define OPENNT_LIFECYCLE_GRACE_MS (\d+)u/.exec(
                    text(path.join(repo, 'src/common/protocol/frontend_lifecycle.h')))?.[1]);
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
        }), { freshPackageIdentity: true, retireOwnedUsers: true });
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
