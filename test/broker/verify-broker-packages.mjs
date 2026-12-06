import assert from 'node:assert/strict';
import { randomUUID } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, readPackageIdentity, requirePrivateDesktop,
    verifiedPackageManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const modes = {
    identity: [['Fixture'], ['ScopeDll']],
    'copy-identity': [['PackageRoot'], ['Observer']],
    'fresh-stage': [['PackageRoot', 'RpcProbe', 'Observer', 'TempRoot'], []],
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
    const names = ['identity-test.exe', 'run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe',
        'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL', 'nthook32.dll', 'nthook64.dll', 'NTVDMD.DLL'];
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
        fs.copyFileSync(path.join(second, 'ntvdm.exe'), participant);
        await invoke('reject-mixed', fixture, ['reject']);
        if (moduleSource) assert.match(await invoke('reject-mixed-module', source,
            ['reject', path.join(first, 'identity-provider.dll')]), /^identity-error=1306\r?$/m);
        fs.copyFileSync(source, participant);
        await invoke('reject-missing-resource', fixture, ['reject']);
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

const roots = [options.PackageA, options.PackageB].map(root => root && fs.realpathSync(root));
const run = {
    identity, 'copy-identity': twoCopies, 'fresh-stage': freshStages,
    isolation: () => serviceIsolation(roots, out),
    'session-isolation': () => sessionIsolation(roots, out, options.Kind ?? 'dos')
};
const result = await run[mode]();
writeJson(path.join(out, 'result.json'), { mode, ...result });
console.log('PASS broker packages ' + mode);
