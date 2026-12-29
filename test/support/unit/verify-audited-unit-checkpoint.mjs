import { runGatePlan, runGraph } from '../gate-budget.mjs';
import { checkedPath, current } from '../output-path.mjs';
import { checkReplay, unitIdentities } from './case-plan.mjs';
import { includesOwner, scope, unitLayer } from './layers.mjs';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { format } from 'node:util';
import { cpus } from 'node:os';
import fs from 'node:fs';
import path from 'node:path';
import { buildRunnerOptions, fixtureOptions, freshEvidence, prepareSuiteDesktop, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { productionPaths, unitComponentCoverage } from './unit-component-coverage.mjs';
import { workerCpuPlan } from './unit-targets.mjs';
import { unitCpuProfile, unitProductRoot } from '../build-targets.mjs';

if (import.meta.main) {
    const { OutputRoot } = fixtureOptions(['OutputRoot']);
    const limit = await prepareSuiteDesktop();
    await runGatePlan([unitGate(OutputRoot, limit)], limit);
}

export function unitGate(root, limit, write = console.log) {
    return { id: 'unit-tests', tier: 'L0', group: true, slots: 0,
        run: submit => runUnitCheckpoint(root, (id, slots, run, priority) => submit({ id, slots, run, priority }), write, limit) };
}

function hostTime() {
    const totals = {user: 0, sys: 0, idle: 0, irq: 0};
    for (const {times} of cpus()) for (const key of Object.keys(totals)) totals[key] += times[key];
    return totals;
}

async function runUnitCheckpoint(OutputRoot, reserve, write, limit) {
    const queueReadyMs = Date.now();
    const before = hostTime();
    const compilerSlots = Math.min(2, limit);
    const start = performance.now();
    const log = (...args) => write(format(...args));
    const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
    const cpuProfile = unitCpuProfile();
    const otherCpu = cpuProfile === 'spc486' ? 'spc386' : 'spc486';
    const allLanes = [
        ...['support', 'tools'].map(group => ({
            name: 'test-' + group, group, script: 'test/support/unit/verify-test-support-units.mjs',
            report: 'result.json', args: ['--group', group]
        })),
        { name: 'ctest', slots: compilerSlots, script: 'test/support/unit/verify-unit-ctest.mjs', report: 'result.json', args: [] },
        { name: 'addon', priority: unitLayer('addon'), script: 'test/addon/verify-units.mjs', report: 'result.json', args: [] },
        { name: 'native-host', slots: 1, script: 'test/support/unit/verify-native-host.mjs', report: 'timings.json', args: ['--suite', 'audited-units'] },
        { primary: 'native-host', priority: unitLayer('mvdm-host'), name: 'cpu-worker-' + otherCpu, script: 'test/support/unit/verify-native-host.mjs',
            report: 'timings.json', args: ['--suite', 'cpu-units'], cpuProfile: otherCpu }
    ];
    const lanes = allLanes.filter(lane => {
        if (lane.group) return scope === 'all';
        if (lane.name === 'addon') return includesOwner('addon');
        return true;
    });
    const sum = (items, value) => items.reduce((total, item) => total + value(item), 0);
    const stage = lanes.map(({name}) => ({name, status: 'not-run'}));
    const matrix = includesOwner('lib-win32') ? {} : undefined;
    const cases = [];
    const outsideSelection = [];
    const shared = [];
    const addonImages = new Map();
    if (includesOwner('addon')) {
        const manifest = JSON.parse(fs.readFileSync(path.join(repo, 'assets/release/addon-manifest.json'), 'utf8'));
        for (const { file } of [...manifest.drivers, ...manifest.utilities])
            addonImages.set(file.toLowerCase(), { image: file, units: [] });
    }
    let sourcePaths;
    let preparationMs = Math.round(performance.now() - start);

    function save(final = false) {
        const receipt = path.join(out, 'checkpoint.json');
        const progress = {
            scope: 'audited-unit-checkpoint', fromLayer: scope, toolchains, matrix, queueReadyMs,
            cpuProfile, cpuProfiles: [cpuProfile, otherCpu], suites: stage,
            passed: false, elapsedMs: Math.round(performance.now() - start)
        };
        if (!final && (!sourcePaths || !stage.some(lane => lane.status === 'failed'))) {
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
        const componentCoverage = unitComponentCoverage(sourcePaths, cases, includesOwner);
        const checkpoint = {
            ...progress,
            passed: (!matrix || matrix.exit === 0) && stage.every(lane => lane.status === 'passed') && !uncoveredAddons.length &&
                !componentCoverage.uncovered.length && !componentCoverage.unknown.length,
            addonCoverage, uncoveredAddons,
            componentCoverage,
            cases, shared, outsideSelection, components: [...components.values()],
            slowestCases: [...cases].sort((a, b) => b.elapsedMs - a.elapsedMs).slice(0, 10),
            preparationMs: preparationMs + sum(stage, lane => lane.preparationMs ?? 0),
            buildMs: sum(stage, lane => lane.buildMs ?? 0),
            executionMs: sum(stage, lane => lane.executionMs ?? 0) + (matrix?.elapsedMs ?? 0)
        };
        writeJson(receipt, checkpoint);
        return checkpoint;
    }

    async function runLane(lane, runner, onMessage, plan) {
        const status = stage.find(item => item.name === lane.name);
        const root = path.join(out, lane.name);
        const executable = process.execPath;
        const args = [...(runner?.args ?? []), path.join(repo, lane.script), ...lane.args, '--output-root', root];
        if (lane.name === 'ctest') args.push('--jobs', String(lane.slots));
        if (lane.primary) {
            if (!Object.keys(plan).length) {
                status.status = 'passed';
                status.runs = 0;
                status.reason = 'No profile-dependent images in this layer';
                return;
            }
            writeJson(root + '.json', plan);
            args.push('--cpu-plan', root + '.json');
        }
        status.slots = lane.slots ?? 1;
        status.startMs = Math.round(performance.now() - start);
        status.status = 'running';
        save();
        try {
            const capture = {};
            const processResult = await runOwned(executable, args, {
                capture, timeout: 600000,
                env: {...process.env, ...runner?.env, CMAKE_BUILD_PARALLEL_LEVEL: String(status.slots),
                    NTVDM_UNIT_CPU_PROFILE: lane.cpuProfile ?? cpuProfile},
                onMessage, onSpawn: pid => writeJson(root + '.owner.json', {pid, executable, args, cwd: repo})
            });
            if (processResult.exit !== 0) {
                process.stderr.write(capture.stdout + capture.stderr);
                assert.fail('Unit checkpoint lane failed: ' + lane.name + ' exit=' + processResult.exit);
            }
            const report = JSON.parse(fs.readFileSync(path.join(root, lane.report), 'utf8'));
            const architectures = lane.group ? ['host'] : ['x86', 'x64'];
            assert((report.cases.length || lane.primary && report.shared.length) && report.cases.every(item => item.passed && item.component && includesOwner(item.component) &&
                architectures.includes(item.architecture) && Number.isFinite(item.elapsedMs)),
            'Unit checkpoint lane has missing or failed case receipts: ' + lane.name);
            if (lane === ctest) {
                if (process.env.NTVDM_TRACE_ENTRY) {
                    const slow = report.cases.filter(row => !row.reused).sort((a,b) => b.elapsedMs - a.elapsedMs)
                        .slice(0, 10).map(({architecture, name, elapsedMs}) => [architecture, name, elapsedMs]);
                    log(JSON.stringify({ctestCosts: report.components, slow}));
                }
                for (const name of report.shared) {
                    const original = report.cases.find(row => row.name === name && row.architecture === 'x86');
                    assert(original, 'Missing source check receipt: ' + name);
                    shared.push({name, component: original.component, architecture: 'x64', coveredBy: 'x86', cpuProfile: 'shared'});
                }
            }
            if (lane.primary) {
                checkReplay(plan, report.selectedCases);
                for (const row of report.shared)
                    shared.push({...row, coveredBy: cpuProfile, cpuProfile: otherCpu});
            }
            if (lane === host) assert.equal(lane.profiles.length, report.cases.length);
            cases.push(...report.cases.map((item, index) => ({
                ...item,
                disposition: item.reused ? 'reused' : 'executed',
                lane: lane.name === 'native-host' ? (item.profile ? 'native-contracts' : 'host-objects') : lane.name,
                cpuProfile: lane.profiles?.[index] ?? lane.cpuProfile ?? 'shared',
                ...(item.suite === 'w9xfat-provider-unit' ? {images: ['W9XFAT.DLL']} : {})
            })));
            outsideSelection.push(...(report.outsideSelection ?? []).map(item => ({lane: lane.name, ...item})));
            outsideSelection.push(...(report.compileOnly ?? []).map(profile => ({
                lane: lane.name, profile, kind: 'compile-only'
            })));
            status.buildMs = report.buildMs ?? sum(report.builds, item => item.elapsedMs);
            status.preparationMs = report.preparationMs + (report.discoveryMs ?? 0);
            status.executionMs = report.executionMs ?? report.elapsedMs - status.buildMs - status.preparationMs;
            status.selected = report.cases.length;
            status.reused = report.cases.filter(row => row.reused).length;
            status.runs = status.selected - status.reused;
            status.processes = report.processes;
            status.byCatalog = report.byCatalog;
            if (lane === host && process.env.NTVDM_TRACE_ENTRY) {
                const groups = Map.groupBy(report.cases, row => row.profile ?? row.suite);
                const nativeCases = Array.from(groups, ([name, rows]) => ({
                    name, count: rows.length, ms: Math.round(sum(rows, row => row.elapsedMs + (row.checkMs ?? 0)))
                })).sort((a, b) => b.ms - a.ms);
                log(JSON.stringify({nativeCases, graphs: report.builds.map(({architecture, graph, elapsedMs}) =>
                    [architecture, graph, elapsedMs])}));
            }
            status.rejections = report.rejections;
            status.slotUsage = report.slotUsage;
            status.cpuProfile = lane === host ? cpuProfile : lane.cpuProfile ?? 'shared';
            if (report.cpuInputs) status.cpuInputs = report.cpuInputs;
            status.status = 'passed';
        } catch (error) {
            status.status = 'failed';
            status.error = error.message;
            throw error;
        } finally {
            status.elapsedMs = Math.round(performance.now() - start) - status.startMs;
            log(JSON.stringify({ lane: lane.name, status: status.status, selected: status.selected, reused: status.reused,
                runs: status.runs, processes: status.processes, byCatalog: status.byCatalog,
                rejections: status.rejections, slotUsage: status.slotUsage,
                slots: status.slots, grants: status.grants, startMs: status.startMs,
                elapsedMs: status.elapsedMs, buildMs: status.buildMs, preparationMs: status.preparationMs,
                executionMs: status.executionMs }));
            save();
        }
    }
    const [, , ctest, addon, host, replay] = allLanes;
    const toolchains = {slots: compilerSlots};
    const jobs = [];
    function add(id, dependsOn, run) {
        jobs.push({ id, tier: 'L0', dependsOn, run });
    }
    const schedule = (lane, ...args) => reserve(lane.name, lane.slots ?? 1,
        () => runLane(lane, ...args), lane.priority ?? 0);
    // Each compiler probe owns one slot. The two script groups need neither compiler.
    const compiler = 'unit-toolchains';
    add(compiler, [], () => reserve(compiler, toolchains.slots, async () => {
        toolchains.startMs = Math.round(performance.now() - start);
        const runner = await buildRunnerOptions(toolchains.slots);
        toolchains.elapsedMs = Math.round(performance.now() - start) - toolchains.startMs;
        preparationMs += toolchains.elapsedMs;
        log(JSON.stringify({toolchains}));
        return runner;
    }));

    // Only the final coverage verdict consumes the checkout inventory.
    // Prefer jobs that unlock more graph nodes when both fit.
    add('unit-owners', [], () => reserve('unit-owners', 1, async () => {
        const begin = performance.now();
        sourcePaths = await productionPaths(repo);
        assert(sourcePaths.some(file => file.startsWith('src/')), 'No production sources discovered');
        preparationMs += Math.round(performance.now() - begin);
    }, Number.MAX_SAFE_INTEGER));

    // CTest owns root configuration. Once built, its tests read independent
    // images. The alternate CPU uses only its own x86 worker build directory.
    const built = Promise.withResolvers();
    const selected = Promise.withResolvers();
    const drained = Promise.withResolvers();
    // The builder keeps one slot. Reuse additional slots only after an
    // earlier group has drained and hold them through child cleanup.
    async function grant(name, message) {
        await reserve('native-grant-' + name, 1, async () => {
            if (!message.child.connected) return;
            const at = Math.round(performance.now() - start);
            const status = stage.find(item => item.name === host.name);
            (status.grants ??= {})[name] = at;
            message.child.send(name);
            await drained.promise;
        }, Number.MAX_SAFE_INTEGER);
    }
    // Only real prerequisites block admission. CTest publishes its build
    // milestone before running tests. The primary publishes its CPU selection
    // as soon as it can dispatch the alternate image.
    add(ctest.name, [compiler], runner => schedule(ctest, runner, built.resolve));
    jobs.push({ id: 'built', tier: 'L0', milestone: {from: ctest.name, ready: built.promise} });
    if (matrix) add('library-matrix', [ctest.name], () =>
        reserve('library-matrix', 1, async () => {
            const prefix = path.join(out, 'ctest', 'library-matrix');
            const capture = {};
            matrix.startMs = Math.round(performance.now() - start);
            const result = await runOwned(process.execPath, [
                'test/lib-win32/verify_matrix.mjs',
                '--x86', path.join(repo, unitProductRoot('x86'), 'shared-tests'),
                '--x64', path.join(repo, unitProductRoot('x64'), 'shared-tests'),
                '--log-root', prefix, '--skip-unit-direct', '1'
            ], { capture, timeout: 900000 });
            if (result.exit !== 0) process.stderr.write(capture.stdout + capture.stderr);
            matrix.elapsedMs = Math.round(performance.now() - start) - matrix.startMs;
            matrix.exit = result.exit;
            log(JSON.stringify({matrix}));
            assert.equal(result.exit, 0, 'library-matrix');
        }));
    add(host.name, [compiler, 'built'], async (runner, signal) => {
        assert.equal(signal, 'built', 'CTest build did not complete');
        try {
            await schedule(host, runner, (rows, child) => selected.resolve({rows, child, runner}));
        } finally {
            drained.resolve();
        }
    });
    jobs.push({ id: 'selected', tier: 'L0', milestone: {from: host.name, ready: selected.promise} });
    add(replay.name, ['selected'], async ({rows, runner}) => {
        const manifest = rows.some(row => row.workerImage && row.architecture === 'x86')
            ? fs.readFileSync(path.join(repo, unitProductRoot('x86'), 'worker/unit-cpu-images.txt'), 'utf8') : '';
        const {plan, profiles} = workerCpuPlan(rows, manifest, cpuProfile, includesOwner('mvdm-host'));
        host.profiles = profiles;
        await schedule(replay, runner, undefined, plan);
    });
    if (lanes.includes(addon)) add(addon.name, [compiler], runner => schedule(addon, runner));
    for (const lane of lanes.filter(lane => lane.group)) add(lane.name, [], () => schedule(lane));
    for (const name of ['host', 'independent', 'replay'])
        add('grant-' + name, name === 'replay' ? ['selected', replay.name] : ['selected'],
            message => grant(name, message));
    await runGraph(jobs, (node, ...inputs) => node.run(...inputs));
    const hostMs = hostTime();
    for (const key of Object.keys(hostMs)) hostMs[key] -= before[key];
    log(JSON.stringify({hostMs}));

    const laneOrder = new Map(lanes.map(({name}, index) => [name, index]));
    for (const name of ['native-contracts', 'host-objects']) laneOrder.set(name, laneOrder.get('native-host'));
    const compareLanes = (left, right) => laneOrder.get(left.lane) - laneOrder.get(right.lane);
    cases.sort(compareLanes);
    outsideSelection.sort(compareLanes);
    const ids = unitIdentities([...cases, ...shared]).sort();
    const primaryIds = new Set(unitIdentities(cases.filter(row => row.cpuProfile === cpuProfile)));
    const aliases = shared.filter(row => row.coveredBy === cpuProfile);
    for (const row of aliases) {
        const [id] = unitIdentities([{...row, cpuProfile}]);
        assert(primaryIds.has(id), 'No successful primary CPU receipt: ' + id);
    }
    log('Shared CTest source checks', shared.length - aliases.length);
    log('Shared CPU cases', aliases.length);
    const {uncoveredAddons, componentCoverage} = save(true);
    assert(!uncoveredAddons.length, 'Released addon images without a default unit witness: ' + uncoveredAddons.join(', '));
    assert(!componentCoverage.unknown.length, 'Unit executions named unknown component owners: ' + componentCoverage.unknown.join(', '));
    assert(!componentCoverage.uncovered.length, 'Production components without a default unit witness: ' + componentCoverage.uncovered.join(', '));
    const selection = createHash('sha256').update(JSON.stringify(ids)).digest('hex');
    log('Unit selection SHA256', selection);
    for (const item of cases) {
        assert(item.fault && item.input, 'Missing assertion or input: ' + unitIdentities([item])[0]);
        if (item.reused) assert.match(item.proofKey, /^[a-f0-9]{64}$/);
    }
    if (scope === 'all') {
        // Keep the latest crosswalk after standalone cleanup. Never read it
        // as authority to skip an execution.
        const file = checkedPath(path.join(current, 'unit-coverage.json'));
        writeJson(file, {selection, cases, shared});
    }
    const byKind = Map.groupBy(outsideSelection, row => row.kind);
    log('Outside unit execution', Object.fromEntries([...byKind].map(([kind, rows]) => [kind, rows.length])));
    const reused = cases.filter(item => item.reused).length;
    log('PASS audited unit checkpoint: ' + cases.length + ' selected, ' +
        (cases.length - reused) + ' executed, ' + reused + ' reused; ' +
        outsideSelection.length + ' cases outside this selection are recorded in checkpoint.json');
}
