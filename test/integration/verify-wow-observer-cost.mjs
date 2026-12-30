import assert from 'node:assert/strict';
import { execFileSync } from '../support/integration-process.mjs';
import { randomUUID } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { setTimeout as delay } from 'node:timers/promises';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { readObservationCsv, recordInputs, writeObservationCsv } from './observation/performance-evidence.mjs';
import { withTestInputEvent } from './observation/test-input-event.mjs';

const cache = path.join(repo, 'build/.ninja/msvc-x86-release');
const fixtures = path.join(repo, 'build/.ninja/fixtures-x86');
const { BuildRoot, Observer, WorkerBuildRoot = path.join(cache, 'worker'), ProviderBuildRoot = path.join(cache, 'wow32'),
    CompilerDriver = path.join(cache, 'wow32/msvc-x86.cmd'), InstalledPackageRoot = 'O:/winnt' } =
    fixtureOptions(['BuildRoot', 'Observer'], ['WorkerBuildRoot', 'ProviderBuildRoot', 'CompilerDriver', 'InstalledPackageRoot']);
const root = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const at = name => path.join(root, name);
const observer = fs.realpathSync(Observer);
const compiler = fs.realpathSync(CompilerDriver);
const installed = path.join(fs.realpathSync(InstalledPackageRoot), 'system32');
const here = path.dirname(fileURLToPath(import.meta.url));
const fixture = name => path.join(repo, 'test/integration/observation', name);
const release = path.join(repo, 'assets/release');
const manifest = path.join(release, 'release-manifest.json');
const prepare = path.join(repo, 'build/.ninja/build-tools/prepare-wow-diagnostic.cmd');
const measurement = path.join(here, 'verify-wow-mine-latency.mjs');
const packageRoot = at('media/WINNT');

try {
    const images = JSON.parse(fs.readFileSync(manifest, 'utf8').replace(/^\uFEFF/, ''));
    assert(images.length && new Set(images.map(row => row.Name.toLowerCase())).size === images.length,
        'Coherent current release manifest required');
    const sources = [fileURLToPath(import.meta.url), observer, compiler, measurement, prepare,
        path.join(repo, 'assets/WINNT.zip'), path.join(repo, 'assets/WIN31.zip'), manifest,
        ...['wow_observer_cost.h', 'wow_observer_cost_fixture.c', 'wow_mine_native_cost_control.c',
            'wow_mine_latency_probe.c', 'wow_mine_gameplay_probe.c', 'wow_gameplay_capture.h'].map(fixture)];
    for (const [name, dir] of [['ntvdm.exe', WorkerBuildRoot], ['wow32.dll', ProviderBuildRoot]]) {
        const image = path.join(dir, name);
        const published = images.find(row => row.Name.toLowerCase() === name);
        assert(published && published.Sha256.toUpperCase() === hashFile(image), 'Build does not match release input: ' + name);
        sources.push(image, image + '.map');
    }
    for (const row of images) {
        assert.equal(path.basename(row.Name), row.Name, 'Invalid manifest image name');
        for (const directory of [release, installed]) {
            const file = path.join(directory, row.Name);
            assert.equal(hashFile(file), row.Sha256.toUpperCase(), 'Release/installed image mismatch: ' + file);
            sources.push(file);
        }
    }
    recordInputs(at('inputs.csv'), sources);
    writeJson(at('contract.json'), { runtimeHead: execFileSync('git.exe', ['rev-parse', 'HEAD'], { cwd: repo, encoding: 'utf8' }).trim(),
        source: 'Exact delivered manifest images; observer-only instrumentation', installed,
        productionChanged: false, guestChanged: false, pollingMilliseconds: 20,
        limits: 'Native reference is not a matching VM workload or physical mouse latency. Leaf wall times can include compositor waits.' });
    const compiled = await buildFixture(['x86', 'wow-observer-probes'],
        { stdout: at('compile.stdout.txt'), stderr: at('compile.stderr.txt') });
    writeJson(at('compile.process.json'), compiled);
    fs.writeFileSync(at('compile.exit.txt'), String(compiled.exit) + '\n');
    assert.equal(compiled.exit, 0, 'Native observer controls did not build');
    await finish(start('unit', path.join(fixtures, 'wow-observer-cost-unit.exe'), ['--control'], 15000));
    assert.match(fs.readFileSync(at('unit.stdout.txt'), 'utf8'),
        /OBSERVER_COST_UNIT errors=0 native_calls=5 exact_args=1 success_failure=1 exact_errors=1 qpc=1 reset=1/,
        'Incomplete transparent native timing controls');
    await finish(start('prepare-measurement', process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c',
        cmdLine(prepare, [at('media'), release, WorkerBuildRoot, ProviderBuildRoot].map(value => path.resolve(value)))], 120000,
        { windowsVerbatimArguments: true }));
    await finish(start('measurement', process.execPath, [measurement, '--package-root', packageRoot,
        '--observer', observer, '--compiler-driver', compiler, '--build-root', at('measurement'),
        '--worker-map', path.join(packageRoot, 'system32/ntvdm.exe.map'), '--wow-map', path.join(packageRoot, 'system32/WOW32.DLL.map'),
        '--observer-cost'], 360000));
    const rows = ['normal', 'normal-sampled', 'private'].flatMap(name =>
        samples(at('measurement/' + name + '-game.stdout.txt'), 'project', name));
    for (const name of ['normal', 'private']) rows.push(...await reference(name));
    assert.equal(rows.length, 60, 'Incomplete observer sample matrix');
    writeObservationCsv(at('samples.csv'), rows);
    const groups = Map.groupBy(rows, row => row.version + '/' + row.environment);
    const summary = [...groups.values()].map(group => {
        const [{ version, environment }] = group;
        const metrics = ['total', 'post', 'blit', 'flush', 'sleep', 'residual'];
        const medians = Object.fromEntries(metrics.map(metric => {
            const times = group.map(row => {
                const ticks = metric === 'residual' ? row.total - row.post - row.blit - row.flush - row.sleep : row[metric];
                return ticks * 1000000 / row.frequency;
            }).sort((a, b) => a - b);
            return [metric + 'MedianUs', (times[5] + times[6]) / 2];
        }));
        return { version, environment, operations: group.length, ...medians };
    });
    writeJson(at('summary.json'), summary);
    for (const row of readObservationCsv(at('inputs.csv'))) {
        assert.equal(hashFile(row.Path), row.Hash, 'Frozen source/runtime input changed: ' + row.Path);
    }
    for (const row of images) assert.equal(hashFile(path.join(packageRoot, 'system32', row.Name)), row.Sha256.toUpperCase(),
        'Sealed runtime changed: ' + row.Name);
    writeJson(at('result.json'), { operations: 60, unit: true, actualGuest: true, nativeReference: true,
        productionChanged: false, interpretationPending: true });
    fs.writeFileSync(at('exit.txt'), '0\n');
    console.log('PASS observer leaf timing and 60 actual input intervals');
} catch (error) {
    fs.writeFileSync(at('failure.txt'), error.stack + '\n');
    fs.writeFileSync(at('exit.txt'), '1\n');
    throw error;
}

function samples(file, version, environment) {
    const output = fs.readFileSync(file, 'utf8');
    const fields = ['operation', 'total', 'post', 'blit', 'flush', 'sleep', 'blitCalls', 'flushCalls', 'sleepCalls', 'frequency'];
    const rows = [...output.matchAll(/^observer-cost operation=(\d+) total-qpc=(\d+) post-qpc=(\d+) blit-qpc=(\d+) flush-qpc=(\d+) sleep-qpc=(\d+) blit-calls=(\d+) flush-calls=(\d+) sleep-calls=(\d+) frequency=(\d+)\r?$/gm)]
        .map(([, ...values]) => ({ version, environment, ...Object.fromEntries(fields.map((name, i) => [name, Number(values[i])])) }));
    const timing = [...output.matchAll(/^latency operation=(\d+) microseconds=(\d+) .*start-qpc=(\d+) stop-qpc=(\d+) frequency=(\d+)\r?$/gm)];
    assert(rows.length === 12 && timing.length === 12, 'Incomplete observer samples: ' + file);
    for (const [index, row] of rows.entries()) {
        assert(Object.values(row).slice(2).every(Number.isSafeInteger), 'Observer sample exceeds integer range');
        assert(row.operation === index && row.frequency && row.blitCalls && row.flushCalls === row.blitCalls &&
            row.sleepCalls === row.blitCalls - 1 && row.total >= row.post + row.blit + row.flush + row.sleep,
            'Inconsistent/nonexclusive observer leaf timing');
        const [, operation, micros, begin, end, frequency] = timing[index];
        assert(Number(operation) === index && Number(frequency) === row.frequency &&
            BigInt(end) - BigInt(begin) === BigInt(row.total) &&
            BigInt(row.total) * 1000000n / BigInt(row.frequency) === BigInt(micros), 'Observer leaves do not match input stopwatch');
    }
    return rows;
}

async function reference(environment) {
    const name = 'native-' + environment;
    const out = at(name);
    fs.mkdirSync(out);
    const desktop = environment === 'normal' ? '-' : 'NTVDMObserverCost-' + randomUUID();
    const control = new AbortController(), options = { signal: control.signal };
    const native = start(name + '-host', path.join(fixtures, 'wow-observer-cost-native.exe'), [desktop], 45000, options);
    let probe;
    try {
        return await withTestInputEvent(observer, async gate => {
            const deadline = Date.now() + 20000;
            while (!native.pid && !native.ended && Date.now() < deadline) await delay(25);
            assert(native.pid && !native.ended, 'Native board reference did not start');
            const prefix = path.join(out, 'mine');
            probe = start(name + '-probe', path.join(fixtures, 'wow-latency-2.exe'),
                [String(native.pid), desktop, prefix, gate.name], 45000, options);
            while (!fs.existsSync(prefix + '.ready') && !probe.ended && !native.ended && Date.now() < deadline) await delay(50);
            assert(fs.existsSync(prefix + '.ready'), 'Native board reference not ready');
            await gate.release();
            await finish(probe);
            await finish(native);
            assert.match(fs.readFileSync(at(name + '-host.stdout.txt'), 'utf8'),
                /NATIVE_OBSERVER_CONTROL errors=0 down=12 up=12 paints=\d+ flag=0/, 'Native repaint/pair/normal-exit control failed');
            return samples(at(name + '-probe.stdout.txt'), 'native', environment);
        });
    } finally {
        control.abort();
        await Promise.all([native.result, probe?.result]);
    }
}

function start(name, image, args, timeout, options = {}) {
    const process = { name, ended: false };
    process.result = runOwned(image, args, { cwd: root, ...options, stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt'),
        timeout, onSpawn: pid => {
            process.pid = pid;
            writeJson(at(name + '.process.json'), { pid, start: new Date().toISOString(), image, args, deadlineSeconds: timeout / 1000 });
        }
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { process.ended = true; });
    return process;
}

async function finish(process) {
    const { receipt, error } = await process.result;
    if (error) throw error;
    fs.writeFileSync(at(process.name + '.exit.txt'), String(receipt.exit) + '\n');
    assert.equal(receipt.exit, 0, 'Observer step failed: ' + process.name);
}
