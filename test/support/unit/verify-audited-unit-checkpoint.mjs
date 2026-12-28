import { limitGates } from '../gate-budget.mjs';
import { checkReplay, unitIdentities } from './case-plan.mjs';
import { includesOwner, scope } from './layers.mjs';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { format } from 'node:util';
import fs from 'node:fs';
import path from 'node:path';
import { buildRunnerOptions, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { productionPaths, unitComponentCoverage } from './unit-component-coverage.mjs';
import { workerCpuPlan, unitCpuProfile, unitProductRoot } from './unit-targets.mjs';

if (import.meta.main) {
    const { OutputRoot } = fixtureOptions(['OutputRoot']);
    const run = limitGates((slots, task) => task(), 4, slots => slots);
    await runUnitCheckpoint(OutputRoot, (_, slots, task) => run(slots, task));
}

// The aggregate runner supplies its suite-wide queue. Keep the unit selection,
// CPU replay and receipt identical to the independent checkpoint.
export async function runUnitCheckpoint(OutputRoot, reserve, write = console.log, limit = 4) {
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
        { name: 'addon', script: 'test/addon/verify-units.mjs', report: 'result.json', args: [] },
        { name: 'native-host', slots: 1, script: 'test/support/unit/verify-native-host.mjs', report: 'timings.json', args: ['--suite', 'audited-units'] },
        { primary: 'native-host', name: 'cpu-worker-' + otherCpu, script: 'test/support/unit/verify-native-host.mjs',
            report: 'timings.json', args: ['--suite', 'cpu-units'], cpuProfile: otherCpu }
    ];
    const lanes = allLanes.filter(lane => {
        if (lane.group) return scope === 'all';
        if (lane.name === 'addon') return includesOwner('addon');
        return true;
    });
    const sum = (items, value) => items.reduce((total, item) => total + value(item), 0);
    const stage = lanes.map(({name}) => ({name, status: 'not-run'}));
    const cases = [];
    const outsideSelection = [];
    const shared = [];
    const addonImages = new Map();
    if (includesOwner('addon')) {
        const manifest = JSON.parse(fs.readFileSync(path.join(repo, 'assets/release/addon-manifest.json'), 'utf8'));
        for (const { file } of [...manifest.drivers, ...manifest.utilities])
            addonImages.set(file.toLowerCase(), { image: file, units: [] });
    }
    const sourcePaths = productionPaths(repo);
    assert(sourcePaths.some(file => file.startsWith('src/')), 'No production sources discovered');
    let preparationMs = Math.round(performance.now() - start);

    function save(final = false) {
        const receipt = path.join(out, 'checkpoint.json');
        const progress = {
            scope: 'audited-unit-checkpoint', fromLayer: scope, toolchains,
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
        const componentCoverage = unitComponentCoverage(sourcePaths, cases, includesOwner);
        const checkpoint = {
            ...progress,
            passed: stage.every(lane => lane.status === 'passed') && !uncoveredAddons.length &&
                !componentCoverage.uncovered.length && !componentCoverage.unknown.length,
            addonCoverage, uncoveredAddons,
            componentCoverage,
            cases, shared, outsideSelection, components: [...components.values()],
            slowestCases: [...cases].sort((a, b) => b.elapsedMs - a.elapsedMs).slice(0, 10),
            preparationMs: preparationMs + sum(stage, lane => lane.preparationMs ?? 0),
            buildMs: sum(stage, lane => lane.buildMs ?? 0),
            executionMs: sum(stage, lane => lane.executionMs ?? 0)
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
            const processResult = await runOwned(executable, args, {
                stdout: root + '.stdout', stderr: root + '.stderr', timeout: 600000,
                env: {...process.env, ...runner?.env, CMAKE_BUILD_PARALLEL_LEVEL: String(status.slots),
                    NTVDM_UNIT_CPU_PROFILE: lane.cpuProfile ?? cpuProfile},
                onMessage, onSpawn: pid => writeJson(root + '.owner.json', {pid, executable, args, cwd: repo})
            });
            if (processResult.exit !== 0) {
                process.stderr.write(fs.readFileSync(root + '.stderr'));
                assert.fail('Unit checkpoint lane failed: ' + lane.name + ' exit=' + processResult.exit);
            }
            const report = JSON.parse(fs.readFileSync(path.join(root, lane.report), 'utf8'));
            const architectures = lane.group ? ['host'] : ['x86', 'x64'];
            assert((report.cases.length || lane.primary && report.shared.length) && report.cases.every(item => item.passed && item.component && includesOwner(item.component) &&
                architectures.includes(item.architecture) && Number.isFinite(item.elapsedMs)),
            'Unit checkpoint lane has missing or failed case receipts: ' + lane.name);
            if (lane === ctest) {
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
                lane: lane.name === 'native-host' ? (item.profile ? 'native-contracts' : 'host-objects') : lane.group ? support.name : lane.name,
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
            status.runs = report.cases.length;
            status.processes = report.processes;
            status.byCatalog = report.byCatalog;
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
            log(JSON.stringify({ lane: lane.name, status: status.status, runs: status.runs, processes: status.processes, byCatalog: status.byCatalog,
                rejections: status.rejections, slotUsage: status.slotUsage,
                slots: status.slots, grants: status.grants, startMs: status.startMs,
                elapsedMs: status.elapsedMs, buildMs: status.buildMs, preparationMs: status.preparationMs,
                executionMs: status.executionMs }));
            save();
        }
    }
    const [support, , ctest, addon, host, replay] = allLanes;
    const toolchains = {slots: compilerSlots};
    const schedule = (lane, ...args) => reserve(lane.name, lane.slots ?? 1, () => runLane(lane, ...args));
    // Each compiler probe owns one slot. The two script groups need neither compiler.
    const ready = reserve('unit-toolchains', toolchains.slots, async () => {
        toolchains.startMs = Math.round(performance.now() - start);
        const runner = await buildRunnerOptions(toolchains.slots);
        toolchains.elapsedMs = Math.round(performance.now() - start) - toolchains.startMs;
        preparationMs += toolchains.elapsedMs;
        log(JSON.stringify({toolchains}));
        return runner;
    });

    // CTest owns root configuration. Once built, its tests read independent
    // images. The alternate CPU uses only its own x86 worker build directory.
    const built = Promise.withResolvers();
    const selected = Promise.withResolvers();
    const drained = Promise.withResolvers();
    // The builder keeps one slot. Reuse additional slots only after an
    // earlier group has drained and hold them through child cleanup.
    async function grant(name) {
        const message = await selected.promise;
        if (!message) return;
        await reserve('native-grant-' + name, 1, async () => {
            if (!message.child.connected) return;
            const at = Math.round(performance.now() - start);
            const status = stage.find(item => item.name === host.name);
            (status.grants ??= {})[name] = at;
            message.child.send(name);
            await drained.promise;
        });
    }
    const scripts = lanes.filter(lane => lane.group).map(lane => schedule(lane));
    const results = await Promise.allSettled([
        ...scripts,
        ready.then(runner => schedule(ctest, runner, built.resolve)).finally(() => built.resolve()),
        (async () => {
            const runner = await ready;
            assert.equal(await built.promise, 'built', 'CTest build did not complete');
            await schedule(host, runner, (rows, child) => selected.resolve({rows, child, runner}));
        })().finally(() => { selected.resolve(); drained.resolve(); }),
        // Addon can take a script slot even during a cold CTest build. When
        // both scripts are busy and the graphs are ready, queue the primary first.
        lanes.includes(addon) && ready.then(async runner => {
            if (scripts.length) await Promise.any([built.promise, ...scripts]);
            await schedule(addon, runner);
        }),
        (async () => {
            // Queue replay before lending any more slots to the main catalog.
            const {rows, runner} = await selected.promise ?? {};
            assert(rows, 'Missing primary CPU selection');
            const manifest = rows.some(row => row.workerImage && row.architecture === 'x86')
                ? fs.readFileSync(path.join(repo, unitProductRoot('x86'), 'worker/unit-cpu-images.txt'), 'utf8') : '';
            const {plan, profiles} = workerCpuPlan(rows, manifest, cpuProfile, includesOwner('mvdm-host'));
            host.profiles = profiles;
            await schedule(replay, runner, undefined, plan);
            await grant('replay');
        })(),
        grant('host'),
        grant('independent')
    ]);
    const errors = results.filter(result => result.status === 'rejected').map(result => result.reason);
    if (errors.length) throw new AggregateError(errors, errors.map(error => error.message).join('\n'));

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
    log('Unit selection SHA256', createHash('sha256').update(JSON.stringify(ids)).digest('hex'));
    const byKind = Map.groupBy(outsideSelection, row => row.kind);
    log('Outside unit execution', Object.fromEntries([...byKind].map(([kind, rows]) => [kind, rows.length])));
    log('PASS audited unit checkpoint: ' + cases.length + ' runs; ' +
        outsideSelection.length + ' cases outside this selection are recorded in checkpoint.json');
}
