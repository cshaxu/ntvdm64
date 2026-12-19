import { includesOwner, scope } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../fixture-process.mjs';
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
    { name: 'native-contracts', script: 'test/support/unit/verify-native-contracts.mjs', report: 'timings.json',
        args: ['--suite', 'audited-units'] },
    { name: 'host-objects', script: 'test/support/unit/verify-host-object-fixtures.mjs', report: 'timings.json',
        args: ['--suite', 'audited-units'] },
    { primary: 'native-contracts', name: 'cpu-native-' + otherCpu, script: 'test/support/unit/verify-native-contracts.mjs', report: 'timings.json', args: ['--suite', 'cpu-units'], cpuProfile: otherCpu },
    { primary: 'host-objects', name: 'cpu-host-' + otherCpu, script: 'test/support/unit/verify-host-object-fixtures.mjs', report: 'timings.json', args: ['--suite', 'cpu-units'], cpuProfile: otherCpu }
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
const addonManifest = JSON.parse(fs.readFileSync(path.join(repo, 'assets/release/addon-manifest.json'), 'utf8'));
const addonImages = !includesOwner("addon") ? [] : [...addonManifest.drivers, ...addonManifest.utilities].map(image => image.file);
const trackedPaths = execFileSync('git', ['ls-files', '-z', '--cached', '--', 'src/'],
    {cwd: repo, encoding: 'utf8'}).split('\0');
assert(trackedPaths.some(file => file.startsWith('src/')), 'No tracked production sources discovered');
const preparationMs = Math.round(performance.now() - start);

function save() {
    const components = new Map();
    for (const item of cases) {
        const component = components.get(item.component) ??
            {name: item.component, x86: 0, x64: 0, host: 0, aggregateCaseMs: 0};
        ++component[item.architecture];
        component.aggregateCaseMs += item.elapsedMs;
        components.set(item.component, component);
    }
    const addonCoverage = addonImages.map(image => ({
        image,
        units: cases.filter(item => item.images?.some(name => name.toLowerCase() === image.toLowerCase()))
            .map(item => item.case ?? item.name)
    }));
    const uncoveredAddons = addonCoverage.filter(row => !row.units.length).map(row => row.image);
    const componentCoverage = unitComponentCoverage(trackedPaths, cases, includesOwner);
    const checkpoint = {
        scope: 'audited-unit-checkpoint', fromLayer: scope,
        cpuProfile, cpuProfiles: [cpuProfile, otherCpu],
        passed: stage.every(lane => lane.status === 'passed') && !uncoveredAddons.length &&
            !componentCoverage.uncovered.length && !componentCoverage.unknown.length,
        addonCoverage, uncoveredAddons,
        componentCoverage,
        suites: stage, cases, outsideSelection, components: [...components.values()],
        slowestCases: [...cases].sort((a, b) => b.elapsedMs - a.elapsedMs).slice(0, 10),
        preparationMs: preparationMs + sum(stage, lane => lane.preparationMs ?? 0),
        buildMs: sum(stage, lane => lane.buildMs ?? 0),
        executionMs: sum(stage, lane => lane.executionMs ?? 0),
        elapsedMs: Math.round(performance.now() - start)
    };
    writeJson(path.join(out, 'checkpoint.json'), checkpoint);
    return checkpoint;
}

const plans = new Map();
let workerManifest;
async function runLane(lane) {
    const status = stage.find(item => item.name === lane.name);
    const root = path.join(out, lane.name);
    const executable = process.execPath;
    const args = [path.join(repo, lane.script), ...lane.args, '--output-root', root];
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
            env: {...process.env, NTVDM_UNIT_CPU_PROFILE: lane.cpuProfile ?? cpuProfile},
            onSpawn: pid => writeJson(root + '.owner.json', {pid, executable, args, cwd: repo})
        });
        assert.equal(processResult.exit, 0, 'Unit checkpoint lane failed: ' + lane.name);
        const report = JSON.parse(fs.readFileSync(path.join(root, lane.report), 'utf8'));
        const architectures = lane.name === 'test-support' ? ['host'] : ['x86', 'x64'];
        assert(report.cases.length && report.cases.every(item => item.passed && item.component && includesOwner(item.component) &&
            architectures.includes(item.architecture) && Number.isFinite(item.elapsedMs)),
        'Unit checkpoint lane has missing or failed case receipts: ' + lane.name);
        if (lane.primary) {
            const labels = rows => rows.map(item => [item.suite ?? item.profile, item.case]);
            assert.deepEqual(labels(report.cases), Object.entries(plans.get(lane.primary))
                .flatMap(([name, entries]) => entries.map(label => [name, label])));
            assert(report.cases.every(item => item.architecture === 'x86'));
        } else if (report.selectedCases && hostLanes.some(next => next.primary === lane.name)) {
            if (!workerManifest && report.selectedCases.some(item => item.workerImage && item.architecture === 'x86')) {
                workerManifest = fs.readFileSync(path.join(repo, unitProductRoot('x86'), 'worker/unit-cpu-images.txt'), 'utf8');
            }
            plans.set(lane.name, otherCpuCases(report.selectedCases, workerManifest ?? '', otherCpu,
                lane.name === 'host-objects' && includesOwner('mvdm-host')));
        }
        cases.push(...report.cases.map(item => ({
            lane: lane.name, cpuProfile: lane.name === 'ctest' ? 'shared' : lane.cpuProfile ?? cpuProfile,
            ...(lane.name === 'host-objects' && item.suite === 'w9xfat-provider-unit' ? {images: ['W9XFAT.DLL']} : {}),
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
const results = await Promise.allSettled([
    lanes.includes(addon) && runLane(addon),
    (async () => { for (const lane of [ctest, ...hostLanes]) if (lanes.includes(lane)) await runLane(lane); })()
]);
const errors = results.filter(result => result.status === 'rejected').map(result => result.reason);
if (errors.length) throw new AggregateError(errors, errors.map(error => error.message).join('\n'));

const laneOrder = new Map(lanes.map(({name}, index) => [name, index]));
const compareLanes = (left, right) => laneOrder.get(left.lane) - laneOrder.get(right.lane);
cases.sort(compareLanes);
outsideSelection.sort(compareLanes);
const {uncoveredAddons, componentCoverage} = save();
assert(!uncoveredAddons.length, 'Released addon images without a default unit witness: ' + uncoveredAddons.join(', '));
assert(!componentCoverage.unknown.length, 'Unit executions named unknown component owners: ' + componentCoverage.unknown.join(', '));
assert(!componentCoverage.uncovered.length, 'Production components without a default unit witness: ' + componentCoverage.uncovered.join(', '));
console.log('PASS audited unit checkpoint: ' + cases.length + ' runs; ' +
    outsideSelection.length + ' cases outside this selection are recorded in checkpoint.json');
