import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { performanceRun, readObservationCsv, recordInputs } from './observation/performance-evidence.mjs';

const { BuildRoot, BaselineImages, BaselineWorker, BaselineProvider, CandidateImages, CandidateWorker,
    CandidateProvider, Observer, CompilerDriver, InstalledPackageRoot } = fixtureOptions(
    ['BaselineImages', 'BaselineWorker', 'BaselineProvider', 'CandidateImages', 'CandidateWorker',
        'CandidateProvider', 'Observer', 'CompilerDriver'], ['BuildRoot', 'InstalledPackageRoot']);
await performanceRun('wow-callback', 'BuildRoot', BuildRoot, measureSuite);

async function measureSuite(out) {
const at = name => path.join(out, name);
const here = path.dirname(fileURLToPath(import.meta.url));
const entry = path.join(here, 'verify-wow-diagnostic-cost.mjs');
const sequence = ['baseline', 'composed', 'composed-repeat', 'baseline-repeat'];
const environments = ['normal', 'normal-sampled', 'private'];
const majorInputs = [fileURLToPath(import.meta.url), entry, fs.realpathSync(Observer), fs.realpathSync(CompilerDriver),
    path.join(repo, 'test/integration/observation/summarize-wow-callback-cost.mjs'),
    path.join(repo, 'test/support/wow-callback-correlation.mjs'),
    path.join(repo, 'test/support/wow-callback-correlation.test.mjs'),
    path.join(repo, 'test/integration/observation/performance-evidence.mjs')];
const published = readManifest(path.join(repo, 'assets/release'));
try {
    const baseline = frozenSet(BaselineImages, BaselineWorker, BaselineProvider);
    const candidate = frozenSet(CandidateImages, CandidateWorker, CandidateProvider);
    recordInputs(at('inputs.csv'), [...new Set(majorInputs)]);
    writeJson(at('plan.json'), { sequence, environments, flagPairs: 12, revealPairs: 3,
        protocol: 'Fixed ABBA with original runtime and reversible diagnostic copy',
        limits: 'Inclusive callback time with signed lags and one-tick ordering uncertainty; no speedup or physical input claim' });
    const summary = [];
    let instrumentedCallbacks = 0;
    for (const name of sequence) {
        const version = name.startsWith('baseline') ? baseline : candidate;
        const args = [entry, 'callback', '--build-root', at(name), '--image-root', version.directory,
            '--worker-build-root', version.worker, '--provider-build-root', version.provider,
            '--observer', fs.realpathSync(Observer), '--compiler-driver', fs.realpathSync(CompilerDriver)];
        if (InstalledPackageRoot) args.push('--installed-package-root', fs.realpathSync(InstalledPackageRoot));
        const result = await runOwned(process.execPath, args, {
            stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt'), timeout: 1800000,
            onSpawn: pid => writeJson(at(name + '.process.json'), { pid, start: new Date().toISOString(), args, deadlineSeconds: 1800 })
        });
        fs.writeFileSync(at(name + '.exit.txt'), String(result.exit) + '\n');
        assert.equal(result.exit, 0, 'Fixed-order callback run failed: ' + name);
        if (name === 'composed') {
            fs.mkdirSync(at('composed-inputs'));
            const files = version.rows.map(row => {
                const image = at(name + '/media/WINNT/system32/' + row.Name);
                assert.equal(hashFile(image), row.Sha256.toUpperCase(), 'Paired baseline image differs from selected manifest');
                return image;
            });
            recordInputs(at('composed-inputs/images.csv'), files);
        }
        for (const environment of environments) {
            const callbacks = readObservationCsv(at(name + '/measurement/' + environment + '/callbacks.csv'));
            assert.equal(callbacks.length, 30, 'Incomplete callback interval set');
            instrumentedCallbacks += callbacks.length;
        }
        const report = JSON.parse(fs.readFileSync(at(name + '/summary.json'), 'utf8'));
        summary.push(...report.map(row => ({ ...row, run: name })));
    }
    assert.equal(instrumentedCallbacks, 360);
    for (const row of readObservationCsv(at('inputs.csv'))) {
        assert.equal(hashFile(row.Path), row.Hash, 'Frozen paired input changed: ' + row.Path);
    }
    writeJson(at('summary.json'), summary);
    writeJson(at('result.json'), { fixedSequenceComplete: true, instrumentedCallbacks, actualPairsPerVersionRun: 45,
        performanceDispositionPending: true, published: false, goalComplete: false });
    fs.writeFileSync(at('exit.txt'), '0\n');
    console.log('PASS fixed WOW callback cost ABBA replay');
} catch (error) {
    fs.writeFileSync(at('failure.txt'), error.stack + '\n');
    fs.writeFileSync(at('exit.txt'), '1\n');
    throw error;
}

function readManifest(directory) {
    const rows = JSON.parse(fs.readFileSync(path.join(directory, 'release-manifest.json'), 'utf8').replace(/^\uFEFF/, ''));
    assert(rows.length > 0 && new Set(rows.map(row => row.Name.toLowerCase())).size === rows.length, 'Expected unique component manifest');
    return rows;
}

function frozenSet(imageRoot, workerRoot, providerRoot) {
    const directory = fs.realpathSync(imageRoot), worker = fs.realpathSync(workerRoot), provider = fs.realpathSync(providerRoot);
    const rows = readManifest(directory);
    assert.deepEqual(rows.map(row => row.Name.toLowerCase()).sort(), published.map(row => row.Name.toLowerCase()).sort(),
        'Paired package component set differs from the current release');
    majorInputs.push(path.join(directory, 'release-manifest.json'), path.join(worker, 'ntvdm.exe'), path.join(worker, 'ntvdm.exe.map'),
        path.join(provider, 'WOW32.DLL'), path.join(provider, 'WOW32.DLL.map'));
    for (const row of rows) {
        assert.equal(path.basename(row.Name), row.Name, 'Invalid manifest component name');
        const file = path.join(directory, row.Name);
        assert.equal(hashFile(file), row.Sha256.toUpperCase(), 'Selected manifest mismatch: ' + file);
        majorInputs.push(file);
    }
    return { directory, worker, provider, rows };
}
}
