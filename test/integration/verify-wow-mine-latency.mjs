import { privateDesktop, observerJob } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { prepareTestMedia, testMedia } from '../support/test-media.mjs';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { readObservationCsv, recordInputs, writeObservationCsv } from './observation/performance-evidence.mjs';
import { assertNoConflictingPackageBroker, runtimePackageUsers, verifiedPackageManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { withTestInputEvent } from './observation/test-input-event.mjs';

const switches = new Set();
const args = process.argv.slice(2).filter(arg => {
    const key = arg.toLowerCase().replaceAll('-', '');
    if (!arg.startsWith('-') || !['observercost', 'callbackworkload', 'installed'].includes(key)) return true;
    assert(!switches.has(key), 'Repeated option: ' + arg);
    switches.add(key);
    return false;
});
const { PackageRoot, Observer, CompilerDriver, BuildRoot, WorkerMap, WowMap, HostWordSymbol, CallbackCostRva } =
    fixtureOptions(['PackageRoot', 'Observer', 'CompilerDriver', 'BuildRoot', 'WorkerMap', 'WowMap'],
        ['HostWordSymbol', 'CallbackCostRva'], args);
const installed = switches.has('installed');
const measureObserver = switches.has('observercost');
const callbackWorkload = switches.has('callbackworkload') || Boolean(CallbackCostRva);
const validRva = value => /^[0-9a-f]{1,8}$/i.test(value) && parseInt(value, 16) > 0;
assert(!CallbackCostRva || (validRva(CallbackCostRva)), 'Callback diagnostic requires one nonzero RVA');
const root = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
prepareTestMedia(['WIN16'], root);
const mine = path.join(testMedia('WIN16'), 'WINMINE.EXE');
const at = name => path.join(root, name);
const observer = fs.realpathSync(Observer);
const pkg = fs.realpathSync(PackageRoot);
const binary = path.join(pkg, 'system32');
assert(!installed || pkg.toLowerCase() === 'o:\\winnt', 'Installed scope mismatch');
const fixture = name => path.join(repo, 'test/integration/observation', name);
const inputs = [mine, fileURLToPath(import.meta.url), observer, fs.realpathSync(CompilerDriver),
    fixture('wow_mine_latency_probe.c'), fixture('wow_mine_gameplay_probe.c'), fixture('wow_gameplay_capture.h'), fixture('wow_native_pc_sample.c'),
    fixture('logon_environment.c'), path.join(repo, 'tools/build/fixtures/wow-latency.cmake')];

try {
    for (const [name, requested] of [['ntvdm.exe', WorkerMap], ['WOW32.DLL', WowMap]]) {
        const map = fs.realpathSync(requested);
        const image = path.join(binary, name);
        const linked = path.join(path.dirname(map), name);
        const input = hashFile(linked);
        if (hashFile(image) !== input) {
            // The publisher stamps package identity after linking. Verify both sides.
            const row = verifiedPackageManifest(pkg).find(item => item.name.toLowerCase() === name.toLowerCase());
            assert.equal(input, row.sha256.toUpperCase(), 'Map build input mismatch: ' + image);
        }
        inputs.push(linked);
        fs.copyFileSync(map, at(name + '.map'), fs.constants.COPYFILE_EXCL);
        inputs.push(image, map);
    }
    if (measureObserver) inputs.push(fixture('wow_observer_cost.h'));
    if (CallbackCostRva) inputs.push(fixture('wow_callback_cost_data.h'), fixture('wow_callback_cost_probe.h'));
    const word = hostWordRva();
    await compile('compile', ['x86', 'wow-latency-probes']);
    const arch = process.arch === 'ia32' ? 'x86' : 'x64';
    await compile('compile-environment', [arch, 'logon-environment']);
    const mask = 2 * Number(measureObserver) +
        4 * Number(Boolean(CallbackCostRva)) + 8 * Number(callbackWorkload);
    const cache = path.join(repo, 'build/.ninja/fixtures-x86');
    const latency = path.join(cache, 'wow-latency-' + mask + '.exe');
    const sampler = path.join(cache, 'wow-native-sample.exe');
    const environment = path.join(repo, 'build/.ninja/fixtures-' + arch + '/logon-environment.exe');
    recordInputs(at('inputs.csv'), [...inputs, latency, sampler, environment]);
    const logon = await logonEnvironmentVariables(environment, at('environment-process.json'));
    writeObservationCsv(at('environment-shape.csv'), Object.entries(logon).map(([name, value]) =>
        ({ name, characters: name.length + value.length + 2 })));
    for (const name of ['normal', 'normal-sampled', 'private']) {
        if (installed) {
            assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
            assert.equal(runtimePackageUsers(observer, pkg), '', 'Preserve existing installed session');
            await observe({ name, stage: pkg, bin: binary, logon, latency, sampler, word });
            assert.equal(runtimePackageUsers(observer, pkg), '', 'Installed observation did not retire');
        } else {
            await withPhysicalRuntimeStage(pkg, observer, (stage, bin) =>
                observe({ name, stage, bin, logon, latency, sampler, word }), { retireOwnedUsers: true });
        }
        fs.writeFileSync(path.join(at(name), 'exit.txt'), '0\n');
    }
    for (const row of readObservationCsv(at('inputs.csv'))) {
        assert.equal(hashFile(row.Path), row.Hash, 'Input changed: ' + row.Path);
    }
    fs.writeFileSync(at('result.txt'), 'PASS actual twelve-input latency measurement and normal exit, ordinary/sampled/private\n');
    fs.writeFileSync(at('exit.txt'), '0\n');
} catch (error) {
    fs.writeFileSync(at('failure.txt'), error.stack + '\n');
    throw error;
}

async function compile(name, args) {
    const result = await buildFixture(args, { stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt') });
    writeJson(at(name + '.process.json'), { args, ...result });
    fs.writeFileSync(at(name + '.exit.txt'), String(result.exit) + '\n');
    assert.equal(result.exit, 0, name + ' failed');
}

function hostWordRva() {
    if (!HostWordSymbol) return null;
    assert.match(HostWordSymbol, /^[a-z_][a-z_0-9]*$/i, 'Expected a plain MAP symbol');
    const map = fs.readFileSync(WorkerMap, 'utf8');
    const preferred = /Preferred load address is ([0-9a-f]+)/i.exec(map)?.[1];
    const symbols = [...map.matchAll(new RegExp('^\\s+[0-9a-f]{4}:[0-9a-f]{8}\\s+' +
        HostWordSymbol + '\\s+([0-9a-f]{8})\\s', 'gim'))];
    assert(preferred && symbols.length === 1, 'Expected one symbol in the exact worker MAP');
    const rva = parseInt(symbols[0][1], 16) - parseInt(preferred, 16);
    assert(rva > 0 && rva <= 0xffffffff, 'Invalid native host symbol RVA');
    writeJson(at('host-word.json'), { symbol: HostWordSymbol, rva,
        interpretation: 'One non-atomic native DWORD read before statistical thread sampling' });
    return rva.toString(16).toUpperCase().padStart(8, '0');
}

async function observe({ name, stage, bin, logon, latency, sampler, word }) {
    const out = at(name);
    fs.mkdirSync(out);
    const report = path.join(out, 'observer.txt');
    const env = { ...logon };
    if (installed) Object.assign(env, observerJob);
    if (name === 'private') Object.assign(env, privateDesktop);
    const prefix = path.join(out, 'mine');
    const owned = new AbortController();
    const processes = [];
    const observed = start('observer', observer, [path.join(bin, 'run16.exe'), stage, report,
        '--wait', mine, '--observation-timeout-ms', '60000'], 75000, env);
    try {
        const workerImage = path.join(bin, 'ntvdm.exe');
        const deadline = Date.now() + 12000;
        let worker;
        do {
            const candidates = runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'))
                .filter(([, image]) => image?.toLowerCase() === workerImage.toLowerCase());
            assert(candidates.length <= 1, 'Expected one owned WOW worker');
            worker = candidates[0]?.[0];
            if (!worker && !observed.ended) await delay(50);
        } while (!worker && !observed.ended && Date.now() < deadline);
        assert(worker && observed.pid, 'Owned worker absent');
        writeJson(path.join(out, 'worker.json'), { ProcessId: Number(worker), ExecutablePath: workerImage });
        await withTestInputEvent(observer, async gate => {
            const desktop = name === 'private' ? 'NTVDMConsoleTest-' + observed.pid : '-';
            const game = start('game', latency, [worker, desktop, prefix, gate.name,
                ...[CallbackCostRva].filter(Boolean)], 45000);
            let ready;
            const boardDeadline = Date.now() + 20000;
            while (!ready && !game.ended && Date.now() < boardDeadline) {
                if (fs.existsSync(prefix + '.ready')) {
                    ready = /^ready-qpc=(\d+)\r?$/m.exec(fs.readFileSync(prefix + '.ready', 'utf8'))?.[1];
                }
                if (!ready) await delay(50);
            }
            assert(ready, 'Actual board not ready');
            const sampling = name === 'normal-sampled' ?
                start('sample', sampler, [worker, '1000', ...(word ? [word] : [])], 30000) : null;
            await gate.release();
            await finish(game);
            if (sampling) await finish(sampling);
            await finish(observed);
            const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(status.includes('result=exited') && status.includes('exit=0x00000000'), 'No normal launcher success');
            const output = fs.readFileSync(at(name + '-game.stdout.txt'), 'utf8');
            const rows = [...output.matchAll(/^latency operation=(\d+) microseconds=(\d+) .*start-qpc=(\d+) stop-qpc=(\d+) frequency=(\d+)/gm)]
                .map(([, operation, microseconds, start, stop, frequency]) => ({ operation, microseconds, start, stop, frequency }));
            assert.equal(rows.length, 12, 'Missing actual operation measurements');
            if (sampling && word) {
                const data = fs.readFileSync(at(name + '-sample.stdout.txt'), 'utf8');
                const matches = [...data.matchAll(/^host-word rva=[0-9a-f]{8} address=[0-9a-f]{8} value=[0-9a-f]{8} qpc=(\d+) non-atomic=1\r?$/gim)];
                assert.equal(matches.length, 1, 'Native host-word observation missing');
                const last = rows.at(-1);
                assert(BigInt(matches[0][1]) >= BigInt(ready) && BigInt(matches[0][1]) <= BigInt(last.stop),
                    'Host word was not read within the board measurement interval');
                fs.writeFileSync(at('host-word.txt'), matches[0][0].trimEnd() + '\n');
                writeJson(at('host-word-interval.json'), { ready, observed: matches[0][1], lastInput: last.stop, frequency: last.frequency });
            }
            writeObservationCsv(path.join(out, 'latency.csv'), rows);
        });
    } finally {
        owned.abort();
        await Promise.all(processes.map(process => process.result));
    }

    function start(role, image, args, timeout, env) {
        const label = name + '-' + role;
        const process = { label, ended: false };
        process.result = runOwned(image, args, { env, cwd: root, timeout, signal: owned.signal,
            stdout: at(label + '.stdout.txt'), stderr: at(label + '.stderr.txt'),
            onSpawn: pid => {
                process.pid = pid;
                writeJson(role === 'observer' ? path.join(out, 'observer.process.json') : at(label + '.process.json'),
                    { pid, start: new Date().toISOString(), image, args, timeoutSeconds: timeout / 1000 });
            }
        }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { process.ended = true; });
        processes.push(process);
        return process;
    }

    async function finish(process) {
        const { receipt, error } = await process.result;
        if (error) throw error;
        fs.writeFileSync(at(process.label + '.exit.txt'), String(receipt.exit) + '\n');
        assert.equal(receipt.exit, 0, process.label + ' failed');
    }
}
