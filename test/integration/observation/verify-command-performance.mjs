import { privateDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { performanceRun, readObservation } from './performance-evidence.mjs';
import { packageBinaryRoot, requirePrivateDesktop, retirePhysicalRuntimeUsers, runtimePackageUsers,
    saveRuntimeManifest, withPhysicalRuntimeStage } from './runtime-package.mjs';
import { verifyCommandExitStatus } from '../Verify-CommandExitStatus.mjs';

const { Suite, Observer, ReportRoot, RuntimeRoot, Baseline, Candidate, Iterations } =
    fixtureOptions(['Suite', 'Observer'], ['ReportRoot', 'RuntimeRoot', 'Baseline', 'Candidate', 'Iterations']);
assert(['baseline', 'compare', 'packages', 'console-edit', 'missing-marker'].includes(Suite), 'Unknown command performance suite');
const editOnly = Suite === 'console-edit';
const compare = Suite === 'compare' || Suite === 'packages' || editOnly;
assert(compare ? Baseline && Candidate && !RuntimeRoot : RuntimeRoot && !Baseline && !Candidate,
    'Supply the runtime inputs for the selected suite');
const iterations = Number(Iterations ?? (compare ? '3' : '5'));
assert(Number.isInteger(iterations) && iterations >= 2 && iterations <= (compare ? 10 : 20),
    'Invalid measurement iteration count');
assert(Suite !== 'missing-marker' || !Iterations, 'The missing-marker control always runs twice');

const build = fs.realpathSync(path.join(repo, 'build'));
function localInput(input) {
    const file = fs.realpathSync(input);
    const relative = path.relative(build, file);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Require a build-local input');
    return file;
}
const observer = localInput(Observer);
await performanceRun('command-perf', 'ReportRoot', ReportRoot, measureSuite);

async function measureSuite(output) {
requirePrivateDesktop(observer, path.join(output, 'environment.txt'));
const env = { ...process.env, ...privateDesktop, MVDM_OBSERVER_MILESTONE_INPUT: '1' };
for (const variable of ['MVDM_OBSERVER_SHORT_HISTORY', 'MVDM_OBSERVER_WINDOW_INPUT', 'MVDM_OBSERVER_PERFORMANCE']) delete env[variable];
if (compare) {
    delete env.MVDM_TEST_WORKER_PERFORMANCE;
    delete env.MVDM_WOW_NT_TRACE_PATH;
}
const cases = editOnly ? ['edit'] : ['empty', 'edit', 'direct-seven'];
const modes = editOnly ? ['Console'] : ['Console', 'Window'];
const rows = [];

function identities(root) {
    const binary = packageBinaryRoot(root);
    const extensions = /\.(exe|dll|com|sys|pif|rom|bin)$/i;
    return fs.readdirSync(binary, { withFileTypes: true }).filter(file => file.isFile() && extensions.test(file.name))
        .map(file => ({ Name: file.name, Hash: hashFile(path.join(binary, file.name)) }));
}

function performanceSamples(report, active) {
    if (!active) {
        assert(!/^performance phase=/m.test(report), 'Disabled timeline emitted samples');
        return [];
    }
    const sizes = /^performance-samples=(\d+) overflow=0\r?$/m.exec(report);
    const samples = Array.from(report.matchAll(/^performance phase=(\S+) elapsed-ms=(\d+) wait-ms=(\d+) observed=(\d+) detail=(.*)\r?$/gm),
        ([, Phase, elapsed, wait, observed, Detail]) => {
            assert.equal(observed, '1', 'Missing performance milestone: ' + Phase);
            return { Phase, ElapsedMs: Number(elapsed), WaitMs: Number(wait), Detail: Detail.trimEnd() };
        });
    assert(sizes && Number(sizes[1]) === samples.length && samples.length > 0, 'Incomplete observer performance timeline');
    return samples;
}

async function measure(root, mode, name, prefix, active) {
    const childEnv = { ...env };
    if (mode === 'Window') childEnv.MVDM_OBSERVER_WINDOW_INPUT = '1';
    if (active) childEnv.MVDM_OBSERVER_PERFORMANCE = '1';
    const started = performance.now();
    await verifyCommandExitStatus({ Observer: observer, PackageRoot: root, LogRoot: output, LogPrefix: prefix,
        Cases: name, env: childEnv });
    const WallMs = Math.round(performance.now() - started);
    const Report = prefix + '-' + name + '.txt';
    return { Mode: mode, Case: name, WallMs, Samples: performanceSamples(readObservation(path.join(output, Report)), active), Report };
}

async function paired() {
    const inputs = { baseline: buildOwnedPath(Baseline), candidate: buildOwnedPath(Candidate) };
    const records = Object.fromEntries(Object.entries(inputs).map(([variant, root]) => [variant, identities(root)]));
    const candidate = new Map(records.candidate.map(row => [row.Name.toLowerCase(), row.Hash]));
    const changes = new Set(['ntvdm.exe']);
    if (Suite === 'packages' || editOnly) {
        // Only stamped host images can differ. Compare guest files byte for byte.
        const manifests = Object.entries(inputs).map(([variant, root]) => {
            const hosts = JSON.parse(fs.readFileSync(path.join(root, 'product-system32-manifest.json')));
            const hashes = new Map(records[variant].map(file => [file.Name.toLowerCase(), file.Hash]));
            for (const file of hosts)
                assert.equal(hashes.get(file.Name.toLowerCase()), file.Sha256.toUpperCase(), file.Name);
            return hosts.map(file => [file.Name.toLowerCase(), file.Machine]).sort();
        });
        assert.deepEqual(manifests[0], manifests[1]);
        for (const [name] of manifests[0]) changes.add(name);
        assert.equal(candidate.size, records.baseline.length);
        for (const file of ['EDIT.COM', 'QBASIC.EXE', 'SYSTEM32/AUTOEXEC.NT', 'SYSTEM32/CONFIG.NT'])
            assert.equal(hashFile(path.join(inputs.baseline, file)), hashFile(path.join(inputs.candidate, file)));
    }
    for (const row of records.baseline) {
        const name = row.Name.toLowerCase();
        assert(candidate.has(name) && (changes.has(name) || row.Hash === candidate.get(name)), 'Unmatched comparison input: ' + row.Name);
    }
    try {
        await withPhysicalRuntimeStage(inputs.baseline, observer, async baseline => {
            await withPhysicalRuntimeStage(inputs.candidate, observer, async candidate => {
                const runtimes = { baseline, candidate };
                for (const variant of Object.keys(runtimes)) {
                    saveRuntimeManifest(runtimes[variant], path.join(output, variant + '-manifest.json'));
                }
                for (const mode of modes) for (const name of cases) for (let iteration = 0; iteration <= iterations; ++iteration) {
                    const order = iteration % 2 ? ['candidate', 'baseline'] : ['baseline', 'candidate'];
                    for (const variant of order) {
                        const prefix = [mode, name, iteration, variant].join('-');
                        const sample = await measure(runtimes[variant], mode, name, prefix, true);
                        rows.push({ ...sample, Variant: variant, Iteration: iteration, Warmup: iteration === 0 });
                        console.log('PASS ' + prefix + ' elapsed-ms=' + sample.WallMs);
                    }
                }
            }, { retireOwnedUsers: true });
        }, { retireOwnedUsers: true });
    } finally {
        writeJson(path.join(output, 'measurements.json'), { Profile: 'x86 /MT CCPU40; private desktop; serial paired cold starts',
            Observer: hashFile(observer), Inputs: records, Cases: rows });
    }
}

async function baseline() {
    await withPhysicalRuntimeStage(buildOwnedPath(RuntimeRoot), observer, async root => {
        saveRuntimeManifest(root, path.join(output, 'stage-manifest.json'));
        for (const mode of modes) for (let iteration = -1; iteration <= iterations; ++iteration) {
            for (const name of cases) {
                const prefix = ['baseline', mode.toLowerCase(), iteration + 1, name].join('-');
                const active = iteration !== -1;
                const sample = await measure(root, mode, name, prefix, active);
                rows.push({ ...sample, Route: name === 'direct-seven' ? 'native-no-window-control' : mode,
                    Iteration: iteration, Instrumentation: active });
            }
        }
    }, { retireOwnedUsers: true });
    writeJson(path.join(output, 'measurements.json'), rows);
}

async function missingMarker() {
    const source = buildOwnedPath(RuntimeRoot);
    await withPhysicalRuntimeStage(source, observer, async (root, binary) => {
        for (const active of [false, true]) {
            const report = path.join(output, 'milestone-negative-' + (active ? 'True' : 'False') + '.txt');
            const childEnv = { ...env };
            delete childEnv.MVDM_OBSERVER_MILESTONE_INPUT;
            if (active) childEnv.MVDM_OBSERVER_PERFORMANCE = '1';
            const args = [path.join(binary, 'run16.exe'), root, report, 'cmd.exe', '/d', '/c', 'exit', '7',
                '--observe-console-input-text', 'exit\r', '--observe-console-input-marker', 'S1-NOT-EMITTED'];
            try {
                const result = await runOwned(observer, args, { cwd: root, env: childEnv, timeout: 40000,
                    stdout: report + '.stdout', stderr: report + '.stderr' });
                const record = readObservation(report);
                assert(result.exit === 0 && /^result=exited\r?$/m.test(record) && /^exit=0x00000007\r?$/m.test(record) &&
                    /scripted-console-input-ready=no/.test(record), 'Missing readiness marker changed the real exit or counted as ready');
                if (active) {
                    assert(/performance phase=startup-ready .*observed=0 detail=S1-NOT-EMITTED/.test(record) &&
                        /performance phase=direct-completion .*observed=1/.test(record), 'Missing milestone failure was hidden');
                } else performanceSamples(record, false);
                rows.push({ Instrumentation: active, Exit: 7, Ready: false });
                console.log('PASS absent marker, actual exit 7; instrumentation=' + active);
            } finally {
                if (runtimePackageUsers(observer, root)) retirePhysicalRuntimeUsers({ root, source }, observer);
            }
        }
    }, { retireOwnedUsers: true });
    writeJson(path.join(output, 'measurements.json'), rows);
}

await { compare: paired, packages: paired, 'console-edit': paired, baseline, 'missing-marker': missingMarker }[Suite]();
}
