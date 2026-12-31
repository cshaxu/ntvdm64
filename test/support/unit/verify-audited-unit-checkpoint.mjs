import { runGatePlan, runGraph } from '../gate-budget.mjs';
import { nativeGrants, checkReplay, unitIdentities } from './case-plan.mjs';
import { includesOwner, scope, unitLayer } from './layers.mjs';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { format } from 'node:util';
import { cpus } from 'node:os';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, hashFile, prepareSuiteDesktop, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { productionPaths, unitComponentCoverage, infrastructureCase } from './unit-component-coverage.mjs';
import { workerCpuPlan } from './unit-targets.mjs';
import { checkedPath } from '../output-path.mjs';
import { unitCpuProfile, unitProductRoot } from '../build-targets.mjs';

export const unitMedia = () => ['WINNT', ...(includesOwner('nthook-dll') ? ['DOS', 'WIN31'] : [])];

export function unitGate(root, limit, write = console.log, persist = false) {
    const gate = { id: 'unit-tests', tier: 'L0', group: true, slots: 0,
        async run(submit) {
            gate.summary = await runUnitCheckpoint(root, (id, slots, run, priority) =>
                submit({ id, slots, run, priority }), write, limit, persist);
        } };
    return gate;
}

function hostTime() {
    const totals = {user: 0, sys: 0, idle: 0, irq: 0};
    for (const {times} of cpus()) for (const key of Object.keys(totals)) totals[key] += times[key];
    return totals;
}

function sum(items, value) { return items.reduce((total, item) => total + value(item), 0); }

async function runUnitCheckpoint(OutputRoot, reserve, write, limit, persist) {
    const queueReadyMs = Date.now();
    const before = hostTime();
    const ctestSlots = Math.min(2, limit);
    const start = performance.now();
    const log = (...args) => write(format(...args));
    const out = checkedPath(OutputRoot, {buildOnly:true});
    assert(!fs.existsSync(out), 'Expected fresh unit output: ' + out);
    function retain(file, report) {
        checkedPath(out, {buildOnly:true, mkdir:true});
        writeJson(file, report);
    }
    const cpuProfile = unitCpuProfile();
    const otherCpu = cpuProfile === 'spc486' ? 'spc386' : 'spc486';
    const host = {name:'native-host', script:'test/support/unit/verify-native-host.mjs', args:['--suite','audited-units']};
    const replay = {...host, primary:host.name, name:'cpu-worker-' + otherCpu, priority:unitLayer('mvdm-host'),
        args:['--suite','cpu-units'], cpuProfile:otherCpu};
    const ctest = {name:'ctest', slots:ctestSlots, script:'test/support/unit/verify-unit-ctest.mjs', args:[]};
    const lanes = [
        ...scope === 'all' ? ['support','tools'].map(group => ({
            name:'test-' + group, group, script:'test/support/unit/verify-test-support-units.mjs', args:['--group',group]
        })) : [],
        ctest,
        ...includesOwner('addon') ? [{name:'addon', priority:unitLayer('addon'), script:'test/addon/verify-units.mjs', args:[]}] : [],
        host, replay
    ];
    for (const lane of lanes) lane.receipt = {name:lane.name, status:'not-run'};
    const stage = lanes.map(lane => lane.receipt);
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

    async function inventory() {
        const begin = performance.now();
        sourcePaths = await productionPaths(repo);
        assert(sourcePaths.some(file => file.startsWith('src/')), 'No production sources discovered');
        preparationMs += Math.round(performance.now() - begin);
    }

    const receipt = path.join(out, 'checkpoint.json');
    let checkpoint;
    try {
        // Both CPU workers consume one source tree. Bracket both lifetimes
        // with one content check, including membership changes.
        const video = path.join(repo, 'src/mvdm-templates/new/cvidc');
        const templates = () => includesOwner('mvdm-host') &&
            fs.readdirSync(video).sort().map(file => [file, hashFile(path.join(video, file))]);
        const original = templates();
        await dispatch({reserve, lanes, host, replay, ctest, matrix, out, start, log, cpuProfile,
            inventory, retain, otherCpu, cases, shared, outsideSelection});
        assert.deepEqual(templates(), original, 'Video templates changed during CPU checks');
        checkpoint = report();
        const result = summarize(checkpoint, before, log);
        checkpoint.passed = true;
        return result;
    } finally {
        if (persist || !checkpoint?.passed) retain(receipt, details(checkpoint ?? report()));
    }

    function report() {
        const progress = {
            scope: 'audited-unit-checkpoint', fromLayer: scope, matrix, queueReadyMs,
            cpuProfile, cpuProfiles: [cpuProfile, otherCpu], suites: stage,
            passed: false, elapsedMs: Math.round(performance.now() - start)
        };
        if (!sourcePaths) return progress;

        for (const item of cases) {
            if (!item.images) continue;
            for (const name of new Set(item.images.map(image => image.toLowerCase())))
                addonImages.get(name)?.units.push(item.case ?? item.name);
        }
        const addonCoverage = [...addonImages.values()];
        const uncoveredAddons = addonCoverage.filter(row => !row.units.length).map(row => row.image);
        const componentCoverage = unitComponentCoverage(sourcePaths, cases, includesOwner);
        return {
            ...progress,
            addonCoverage, uncoveredAddons,
            componentCoverage,
            cases, shared, outsideSelection,
            preparationMs: preparationMs + sum(stage, lane => lane.preparationMs ?? 0),
            buildMs: sum(stage, lane => lane.buildMs ?? 0),
            executionMs: sum(stage, lane => lane.executionMs ?? 0) + (matrix?.elapsedMs ?? 0)
        };
    }
}

const slowest = cases => [...cases].sort((a, b) => b.elapsedMs - a.elapsedMs).slice(0, 10);

function details(checkpoint) {
    if (!checkpoint.cases) return checkpoint;
    const {cases} = checkpoint;
    const components = new Map();
    for (const item of cases) {
        const component = components.get(item.component) ??
            {name: item.component, x86: 0, x64: 0, host: 0, aggregateCaseMs: 0};
        ++component[item.architecture];
        component.aggregateCaseMs += item.elapsedMs;
        components.set(item.component, component);
    }
    return {...checkpoint, components: [...components.values()],
        slowestCases: slowest(cases)};
}

function summarize({suites: stage, cpuProfile, cases, shared, outsideSelection,
    uncoveredAddons, componentCoverage, elapsedMs, queueReadyMs, matrix}, before, log) {
    assert(!matrix || matrix.exit === 0);
    assert(stage.every(lane => lane.status === 'passed'));
    // Attribute the wall interval of single-slot script lanes and measured
    // occupied time of native/CTest workers, without charging borrowed slots twice.
    const slotMs = stage.reduce((sum, row) => sum + (row.slotUsage
        ? row.slotUsage.reduce((ms, use) => ms + use.occupiedMs, 0)
        : (row.elapsedMs ?? 0) * (row.slots ?? 1)), 0);
    log(JSON.stringify({unitLaneSlotMs:slotMs}));
    const hostMs = hostTime();
    for (const key of Object.keys(hostMs)) hostMs[key] -= before[key];
    log(JSON.stringify({hostMs}));

    const laneOrder = new Map(stage.map(({name}, index) => [name, index]));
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
    assert(!uncoveredAddons.length, 'Released addon images without a default unit witness: ' + uncoveredAddons.join(', '));
    assert(!componentCoverage.unknown.length, 'Unit executions named unknown component owners: ' + componentCoverage.unknown.join(', '));
    assert(!componentCoverage.uncovered.length, 'Production components without a default unit witness: ' + componentCoverage.uncovered.join(', '));
    const selection = createHash('sha256').update(JSON.stringify(ids)).digest('hex');
    log('Unit selection SHA256', selection);
    for (const item of cases) {
        assert(item.fault && item.input, 'Missing assertion or input: ' + unitIdentities([item])[0]);
        if (item.reused) assert.match(item.proofKey, /^[a-f0-9]{64}$/);
    }
    const byKind = Map.groupBy(outsideSelection, row => row.kind);
    log('Outside unit execution', Object.fromEntries([...byKind].map(([kind, rows]) => [kind, rows.length])));
    const support = cases.filter(infrastructureCase);
    const proved = support.filter(item => item.reused).length;
    const reused = cases.filter(item => item.reused).length;
    log(JSON.stringify({unitScope: {
        product: {selected: cases.length - support.length, reused: reused - proved},
        infrastructure: {selected: support.length, reused: proved}
    }}));
    if (process.env.NTVDM_TRACE_ENTRY) {
        for (const row of slowest(cases))
            log('unit latency', unitIdentities([row])[0], row.elapsedMs);
    }
    log('PASS audited unit checkpoint: ' + cases.length + ' selected, ' +
        (cases.length - reused) + ' executed, ' + reused + ' reused; ' +
        outsideSelection.length + ' cases outside this selection');
    return { elapsedMs, queueReadyMs, selected: cases.length, reused, selection };
}

function accept(lane, plan, report, {ctest, host, cpuProfile, otherCpu, cases, shared, outsideSelection, log}) {
    const status = lane.receipt;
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
    if (report.trace) status.trace = report.trace;
    status.buildMs = report.buildMs ?? sum(report.builds, item => item.elapsedMs);
    status.preparationMs = report.preparationMs + (report.discoveryMs ?? 0);
    status.executionMs = report.executionMs ?? report.elapsedMs - status.buildMs - status.preparationMs;
    status.selected = report.cases.length;
    status.reused = report.cases.filter(row => row.reused).length;
    status.runs = status.selected - status.reused;
    status.processes = report.processes;
    status.byCatalog = report.byCatalog;
    if (lane.name === 'addon' && process.env.NTVDM_TRACE_ENTRY)
        log(JSON.stringify({addonCases: report.cases.map(({name,elapsedMs})=>[name,elapsedMs])}));
    if (lane === host && process.env.NTVDM_TRACE_ENTRY) {
        const groups = Map.groupBy(report.cases, row => row.profile ?? row.suite);
        const nativeCases = Array.from(groups, ([name, rows]) => ({
            name, count: rows.length, ms: Math.round(sum(rows, row => row.elapsedMs + (row.checkMs ?? 0))),
            slow: rows.filter(row => row.elapsedMs >= 500).map(row => [row.case, row.elapsedMs])
        })).sort((a, b) => b.ms - a.ms);
        log(JSON.stringify({nativeCases, graphs: report.builds.map(({architecture, graph, elapsedMs}) =>
            [architecture, graph, elapsedMs])}));
    }
    status.rejections = report.rejections;
    status.slotUsage = report.slotUsage;
    status.cpuProfile = lane === host ? cpuProfile : lane.cpuProfile ?? 'shared';
    if (report.cpuInputs) status.cpuInputs = report.cpuInputs;
    status.status = 'passed';
}

async function runLane(context, lane, onMessage, plan) {
    const {out, start, log, ctest, cpuProfile, retain} = context;
    const status = lane.receipt;
    const root = path.join(out, lane.name);
    const executable = process.execPath;
    const args = [path.join(repo, lane.script), ...lane.args, '--output-root', root];
    if (lane === ctest) args.push('--jobs', String(lane.slots));
    if (lane.primary && !Object.keys(plan).length) {
        Object.assign(status, {status:'passed', runs:0, reason:'No profile-dependent images in this layer'});
        return;
    }
    status.slots = lane.slots ?? 1;
    status.startMs = Math.round(performance.now() - start);
    status.status = 'running';
    let pid;
    const capture = {};
    try {
        const processResult = await runOwned(executable, args, {
            capture, timeout: 600000,
            env: {...process.env, CMAKE_BUILD_PARALLEL_LEVEL: String(status.slots),
                NTVDM_TEST_MEDIA: ['native-host','addon'].includes(lane.name) ? process.env.NTVDM_TEST_MEDIA : undefined,
                NTVDM_UNIT_REPORT: 'stdout', NTVDM_CPU_PLAN: lane.primary ? JSON.stringify(plan) : undefined,
                NTVDM_UNIT_CPU_PROFILE: lane.cpuProfile ?? cpuProfile},
            onMessage, onSpawn: id => { pid = id; }
        });
        if (processResult.exit !== 0) {
            process.stderr.write(capture.stdout + capture.stderr);
            assert.fail('Unit checkpoint lane failed: ' + lane.name + ' exit=' + processResult.exit);
        }
        accept(lane, plan, JSON.parse(capture.stdout.trimEnd().split('\n').at(-1)), context);
    } catch (error) {
        status.status = 'failed';
        status.error = error.message;
        retain(root + '.failure.json', { pid, executable, args, cwd: repo, plan, ...capture });
        throw error;
    } finally {
        status.elapsedMs = Math.round(performance.now() - start) - status.startMs;
        const {name, ...detail} = status;
        log(JSON.stringify({lane:name, ...detail}));
    }
}
async function dispatch(context) {
    const {reserve, lanes, host, replay, ctest, matrix, out, start, log, cpuProfile, inventory} = context;
    const jobs = [];
    function add(id, dependsOn, run) {
        jobs.push({ id, tier: 'L0', dependsOn, run });
    }
    const schedule = (lane, ...args) => reserve(lane.name, lane.slots ?? 1,
        () => runLane(context, lane, ...args), lane.priority ?? 0);
    // Only the final coverage verdict consumes the checkout inventory.
    // Prefer jobs that unlock more graph nodes when both fit.
    add('unit-owners', [], () => reserve('unit-owners', 1, inventory, Number.MAX_SAFE_INTEGER));

    const selected = Promise.withResolvers();
    const drained = Promise.withResolvers();
    // Native Host keeps one slot. Reuse additional slots only after an
    // earlier group has drained and hold them through child cleanup.
    async function grant(name, message) {
        await reserve('native-grant-' + name, 1, async () => {
            if (!message.child.connected) return;
            const at = Math.round(performance.now() - start);
            const status = host.receipt;
            (status.grants ??= {})[name] = at;
            message.child.send(name);
            await drained.promise;
        }, Number.MAX_SAFE_INTEGER);
    }
    add(ctest.name, [], () => schedule(ctest));
    if (matrix) add('library-matrix', [ctest.name], () =>
        reserve('library-matrix', 1, async () => {
            const prefix = path.join(out, 'library-matrix');
            const capture = {};
            matrix.startMs = Math.round(performance.now() - start);
            const result = await runOwned(process.execPath, [
                'test/lib-win32/verify_matrix.mjs',
                '--x86', path.join(repo, unitProductRoot('x86'), 'shared-tests'),
                '--x64', path.join(repo, unitProductRoot('x64'), 'shared-tests'),
                '--log-root', prefix, '--skip-unit-direct', '1'
            ], { capture, timeout: 900000, env: {...process.env, NTVDM_UNIT_REPORT: 'stdout'} });
            if (result.exit !== 0) process.stderr.write(capture.stdout + capture.stderr);
            matrix.elapsedMs = Math.round(performance.now() - start) - matrix.startMs;
            matrix.exit = result.exit;
            log(JSON.stringify({matrix}));
            assert.equal(result.exit, 0, 'library-matrix');
        }));
    add(host.name, [], async () => {
        try {
            await schedule(host, (rows, child) => selected.resolve({rows, child}));
        } finally {
            drained.resolve();
        }
    });
    jobs.push({ id: 'selected', tier: 'L0', milestone: {from: host.name, ready: selected.promise} });
    add(replay.name, ['selected'], async ({rows}) => {
        const manifest = rows.some(row => row.workerImage && row.architecture === 'x86')
            ? fs.readFileSync(path.join(repo, unitProductRoot('x86'), 'worker/unit-cpu-images.txt'), 'utf8') : '';
        const {plan, profiles} = workerCpuPlan(rows, manifest, cpuProfile, includesOwner('mvdm-host'));
        host.profiles = profiles;
        await schedule(replay, undefined, plan);
    });
    for (const lane of lanes.filter(lane => lane.group || lane.name === 'addon')) add(lane.name, [], () => schedule(lane));
    for (const name of nativeGrants)
        add('grant-' + name, name === 'replay' ? ['selected', replay.name] : ['selected'],
            message => grant(name, message));
    await runGraph(jobs, (node, ...inputs) => node.run(...inputs));
}

if (import.meta.main) {
    const { OutputRoot } = fixtureOptions(['OutputRoot']);
    const limit = await prepareSuiteDesktop();
    delete process.env.NTVDM_TEST_MEDIA;
    const gate = unitGate(OutputRoot, limit, console.log, Boolean(process.env.NTVDM_DELIVERY_TEST_ROOT));
    await runGatePlan([gate], limit);
    console.log('unit-summary', JSON.stringify(gate.summary));
}
