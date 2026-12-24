import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { performanceRun, readObservationCsv, recordInputs } from './observation/performance-evidence.mjs';

const { BuildRoot, BaselineRoot, CandidateRoot, Observer, CompilerDriver } =
    fixtureOptions(['BaselineRoot', 'CandidateRoot', 'Observer', 'CompilerDriver'], ['BuildRoot']);
await performanceRun('wow-latency', 'BuildRoot', BuildRoot, measureSuite);

async function measureSuite(root) {
const at = name => path.join(root, name);
const here = path.dirname(fileURLToPath(import.meta.url));
const baseline = fs.realpathSync(BaselineRoot);
const candidate = fs.realpathSync(CandidateRoot);
const observer = fs.realpathSync(Observer);
const compiler = fs.realpathSync(CompilerDriver);
const sequence = ['baseline', 'composed', 'composed-repeat', 'baseline-repeat'];
const environments = ['normal', 'normal-sampled', 'private'];
const latency = path.join(here, 'verify-wow-mine-latency.mjs');
const ems = path.join(here, 'verify-cpu-guest-programs.mjs');
const release = path.join(repo, 'assets/release');
const manifest = path.join(release, 'release-manifest.json');
const prepare = path.join(repo, 'build/.ninja/build-tools/prepare-wow-diagnostic.cmd');
const source = path.join(repo, 'test/integration/observation');
const packageRoot = at('media/WINNT');
const binary = path.join(packageRoot, 'system32');
const comparisons = ['ntvdm.exe', 'WOW32.DLL'];
try {
    const images = JSON.parse(fs.readFileSync(manifest, 'utf8').replace(/^\uFEFF/, '')).map(row => row.Name);
    recordInputs(at('inputs.csv'), [fileURLToPath(import.meta.url), observer, compiler, latency, ems, prepare,
        path.join(source, 'wow_mine_latency_probe.c'), path.join(source, 'wow_mine_gameplay_probe.c'), path.join(source, 'wow_gameplay_capture.h'),
        path.join(repo, 'assets/winnt.zip'), manifest,
        ...[baseline, candidate].flatMap(dir => comparisons.flatMap(image =>
            [path.join(dir, image), path.join(dir, image + '.map')]))]);
    writeJson(at('plan.json'), { sequence, operationsPerEnvironment: 12, environments,
        policy: 'Fixed ABBA, no retry-until-green; all runs retained',
        limits: 'Posted input plus drawing and pixel polling; no speedup or physical input claim' });
    await owned('package', process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(prepare, [at('media'), release])], 120000, true);
    const summary = [];
    for (const name of sequence) {
        const control = name.startsWith('baseline');
        const sourceRoot = control ? baseline : candidate;
        for (const image of comparisons) {
            fs.copyFileSync(path.join(sourceRoot, image), path.join(binary, image));
        }
        fs.mkdirSync(at(name + '-inputs'));
        recordInputs(at(name + '-inputs/images.csv'), images.map(image => path.join(binary, image)));
        const shared = ['--package-root', packageRoot, '--observer', observer];
        await owned(name + '-ems', process.execPath, [ems, '--workload', 'Mapping', ...shared,
            '--build-root', at(name + '-ems')], 180000);
        await owned(name, process.execPath, [latency, ...shared, '--compiler-driver', compiler,
            '--build-root', at(name), '--worker-map', path.join(sourceRoot, 'ntvdm.exe.map'),
            '--wow-map', path.join(sourceRoot, 'WOW32.DLL.map')], 300000);
        for (const environment of environments) {
            const times = readObservationCsv(at(name + '/' + environment + '/latency.csv')).map(row => {
                assert(/^\d+$/.test(row.microseconds), 'Invalid timing receipt');
                const value = Number(row.microseconds);
                assert(Number.isSafeInteger(value), 'Invalid timing range');
                return value;
            }).sort((a, b) => a - b);
            assert.equal(times.length, 12, 'Missing fixed posted-input observations');
            summary.push({ run: name, version: control ? 'baseline' : 'candidate', environment,
                operations: 12, medianUs: (times[5] + times[6]) / 2, p95Us: times[11],
                totalUs: times.reduce((total, value) => total + value, 0) });
        }
    }
    writeJson(at('summary.json'), summary);
    for (const row of readObservationCsv(at('inputs.csv'))) {
        assert.equal(hashFile(row.Path), row.Hash, 'Frozen paired source/image changed: ' + row.Path);
    }
    writeJson(at('result.json'), { fixedSequenceComplete: true, performanceDispositionPending: true, published: false });
    fs.writeFileSync(at('exit.txt'), '0\n');
    console.log('PASS fixed WOW latency ABBA replay');
} catch (error) {
    fs.writeFileSync(at('failure.txt'), error.stack + '\n');
    fs.writeFileSync(at('exit.txt'), '1\n');
    throw error;
}

async function owned(name, image, args, timeout, windowsVerbatimArguments = false) {
    const result = await runOwned(image, args, { stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt'),
        timeout, windowsVerbatimArguments, onSpawn: pid => writeJson(at(name + '.process.json'),
            { pid, start: new Date().toISOString(), args, deadlineSeconds: timeout / 1000 }) });
    fs.writeFileSync(at(name + '.exit.txt'), String(result.exit) + '\n');
    assert.equal(result.exit, 0, 'Paired step failed: ' + name);
}
}
