import { checkReplay } from './case-plan.mjs';
import { includesOwner, scope } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { buildRunnerOptions, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { unitComponentCoverage } from './unit-component-coverage.mjs';
import { otherCpuCases, unitCpuProfile, unitProductRoot } from './unit-targets.mjs';

const start = performance.now();
const { OutputRoot } = fixtureOptions(['OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const cpuProfile = unitCpuProfile();
const otherCpu = cpuProfile === 'spc486' ? 'spc386' : 'spc486';
const allLanes = [
    { name: 'test-support', script: 'test/support/unit/verify-test-support-units.mjs', report: 'result.json', args: [] },
    { name: 'ctest', script: 'test/support/unit/verify-unit-ctest.mjs', report: 'result.json', args: [] },
    { name: 'addon', script: 'test/addon/verify-units.mjs', report: 'result.json', args: [] },
    { name: 'native-host', script: 'test/support/unit/verify-native-host.mjs', report: 'timings.json', args: ['--suite', 'audited-units'] },
    { primary: 'native-host', name: 'cpu-worker-' + otherCpu, script: 'test/support/unit/verify-native-host.mjs',
        report: 'timings.json', args: ['--suite', 'cpu-units'], cpuProfile: otherCpu }
];
const lanes = allLanes.filter(lane => {
    if (lane.name === 'test-support') return scope === 'all';
    if (lane.name === 'addon') return includesOwner('addon');
    return true;
});
const sum = (items, value) => items.reduce((total, item) => total + value(item), 0);
const stage = lanes.map(({name}) => ({name, status: 'not-run'}));
const cases = [];
const outsideSelection = [];
const addonImages = new Map();
if (includesOwner('addon')) {
    const manifest = JSON.parse(fs.readFileSync(path.join(repo, 'assets/release/addon-manifest.json'), 'utf8'));
    for (const { file } of [...manifest.drivers, ...manifest.utilities])
        addonImages.set(file.toLowerCase(), { image: file, units: [] });
}
const trackedPaths = execFileSync('git', ['ls-files', '-z', '--cached', '--', 'src/'],
    {cwd: repo, encoding: 'utf8'}).split('\0');
assert(trackedPaths.some(file => file.startsWith('src/')), 'No tracked production sources discovered');
let preparationMs = Math.round(performance.now() - start);

function save(final = false) {
    const receipt = path.join(out, 'checkpoint.json');
    const progress = {
        scope: 'audited-unit-checkpoint', fromLayer: scope,
        cpuProfile, cpuProfiles: [cpuProfile, otherCpu], suites: stage,
        passed: false, elapsedMs: Math.round(performance.now() - start)
    };
    if (!final && !stage.some(lane => lane.status === 'failed')) {
        writeJson(receipt, progress);
        return;
    }
    for (const row of addonImages.values()) row.units.length = 0;
    const components = new Map();
    for (const item of cases) {
        const component = components.get(item.component) ??
            {name: item.component, x86: 0, x64: 0, host: 0, aggregateCaseMs: 0};
        ++component[item.architecture];
        component.aggregateCaseMs += item.elapsedMs;
        components.set(item.component, component);
        if (!item.images) continue;
        for (const name of new Set(item.images.map(image => image.toLowerCase())))
            addonImages.get(name)?.units.push(item.case ?? item.name);
    }
    const addonCoverage = [...addonImages.values()];
    const uncoveredAddons = addonCoverage.filter(row => !row.units.length).map(row => row.image);
    const componentCoverage = unitComponentCoverage(trackedPaths, cases, includesOwner);
    const checkpoint = {
        ...progress,
        passed: stage.every(lane => lane.status === 'passed') && !uncoveredAddons.length &&
            !componentCoverage.uncovered.length && !componentCoverage.unknown.length,
        addonCoverage, uncoveredAddons,
        componentCoverage,
        cases, outsideSelection, components: [...components.values()],
        slowestCases: [...cases].sort((a, b) => b.elapsedMs - a.elapsedMs).slice(0, 10),
        preparationMs: preparationMs + sum(stage, lane => lane.preparationMs ?? 0),
        buildMs: sum(stage, lane => lane.buildMs ?? 0),
        executionMs: sum(stage, lane => lane.executionMs ?? 0)
    };
    writeJson(receipt, checkpoint);
    return checkpoint;
}

const plans = new Map();
let workerManifest;
async function runLane(lane, runner) {
    const status = stage.find(item => item.name === lane.name);
    const root = path.join(out, lane.name);
    const executable = process.execPath;
    const args = [...(runner?.args ?? []), path.join(repo, lane.script), ...lane.args, '--output-root', root];
    if (lane.primary) {
        const plan = plans.get(lane.primary);
        if (!Object.keys(plan).length) {
            status.status = 'passed';
            status.runs = 0;
            status.reason = 'No profile-dependent images in this layer';
            return;
        }
        writeJson(root + '.json', plan);
        args.push('--cpu-plan', root + '.json');
    }
    const started = performance.now();
    status.status = 'running';
    save();
    try {
        const processResult = await runOwned(executable, args, {
            stdout: root + '.stdout', stderr: root + '.stderr', timeout: 600000,
            env: {...process.env, ...runner?.env, NTVDM_UNIT_CPU_PROFILE: lane.cpuProfile ?? cpuProfile},
            onSpawn: pid => writeJson(root + '.owner.json', {pid, executable, args, cwd: repo})
        });
        assert.equal(processResult.exit, 0, 'Unit checkpoint lane failed: ' + lane.name);
        const report = JSON.parse(fs.readFileSync(path.join(root, lane.report), 'utf8'));
        const architectures = lane.name === 'test-support' ? ['host'] : ['x86', 'x64'];
        assert(report.cases.length && report.cases.every(item => item.passed && item.component && includesOwner(item.component) &&
            architectures.includes(item.architecture) && Number.isFinite(item.elapsedMs)),
        'Unit checkpoint lane has missing or failed case receipts: ' + lane.name);
        if (lane.primary) {
            checkReplay(plans.get(lane.primary), report.cases);
        } else if (report.selectedCases && hostLanes.some(next => next.primary === lane.name)) {
            if (!workerManifest && report.selectedCases.some(item => item.workerImage && item.architecture === 'x86')) {
                workerManifest = fs.readFileSync(path.join(repo, unitProductRoot('x86'), 'worker/unit-cpu-images.txt'), 'utf8');
            }
            plans.set(lane.name, otherCpuCases(report.selectedCases, workerManifest ?? '', otherCpu,
                includesOwner('mvdm-host')));
        }
        cases.push(...report.cases.map(item => ({
            lane: lane.name === 'native-host' ? (item.profile ? 'native-contracts' : 'host-objects') : lane.name,
            cpuProfile: lane.name === 'ctest' ? 'shared' : lane.cpuProfile ?? cpuProfile,
            ...(item.suite === 'w9xfat-provider-unit' ? {images: ['W9XFAT.DLL']} : {}),
            ...item
        })));
        outsideSelection.push(...(report.outsideSelection ?? []).map(item => ({lane: lane.name, ...item})));
        outsideSelection.push(...(report.compileOnly ?? []).map(profile => ({
            lane: lane.name, profile, kind: 'compile-only'
        })));
        status.buildMs = report.buildMs ?? sum(report.builds, item => item.elapsedMs);
        status.preparationMs = report.preparationMs + (report.discoveryMs ?? 0);
        status.executionMs = report.executionMs ?? report.elapsedMs - status.buildMs - status.preparationMs;
        status.runs = report.cases.length;
        status.cpuProfile = lane.name === 'ctest' ? 'shared' : lane.cpuProfile ?? cpuProfile;
        if (report.cpuInputs) status.cpuInputs = report.cpuInputs;
        status.status = 'passed';
        console.log('PASS ' + lane.name + ' ' + status.runs + ' runs');
    } catch (error) {
        status.status = 'failed';
        status.error = error.message;
        throw error;
    } finally {
        status.elapsedMs = Math.round(performance.now() - started);
        save();
    }
}
const [support, ctest, addon, ...hostLanes] = allLanes;
// The support runner reads JS only. Keep one writer per host graph and
// start the independent addon graph alongside CTest after support passes.
if (lanes.includes(support)) await runLane(support);
const setupStart = performance.now();
const runner = await buildRunnerOptions();
preparationMs += Math.round(performance.now() - setupStart);
const results = await Promise.allSettled([
    lanes.includes(addon) && runLane(addon, runner),
    (async () => { for (const lane of [ctest, ...hostLanes]) if (lanes.includes(lane)) await runLane(lane, runner); })()
]);
const errors = results.filter(result => result.status === 'rejected').map(result => result.reason);
if (errors.length) throw new AggregateError(errors, errors.map(error => error.message).join('\n'));

const laneOrder = new Map(lanes.map(({name}, index) => [name, index]));
for (const name of ['native-contracts', 'host-objects']) laneOrder.set(name, laneOrder.get('native-host'));
const compareLanes = (left, right) => laneOrder.get(left.lane) - laneOrder.get(right.lane);
cases.sort(compareLanes);
outsideSelection.sort(compareLanes);
const {uncoveredAddons, componentCoverage} = save(true);
assert(!uncoveredAddons.length, 'Released addon images without a default unit witness: ' + uncoveredAddons.join(', '));
assert(!componentCoverage.unknown.length, 'Unit executions named unknown component owners: ' + componentCoverage.unknown.join(', '));
assert(!componentCoverage.uncovered.length, 'Production components without a default unit witness: ' + componentCoverage.uncovered.join(', '));
console.log('PASS audited unit checkpoint: ' + cases.length + ' runs; ' +
    outsideSelection.length + ' cases outside this selection are recorded in checkpoint.json');
