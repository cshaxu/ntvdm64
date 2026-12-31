import { signal as deadline } from '../../../tools/audit/SuiteDeadline.mjs';
import { publishedProof, toolIdentity, unitPublication } from '../proof.mjs';
import { runGatePlan, runGraph } from '../gate-budget.mjs';
import { unitIdentity, unitIdentities } from './case-plan.mjs';
import { exact, includesOwner, scope, unitLayer } from './layers.mjs';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { format } from 'node:util';
import { cpus } from 'node:os';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, prepareSuiteDesktop, repo, runOwned, runnerTrace, writeJson } from '../fixture-process.mjs';
import { unitComponentCoverage, infrastructureCase } from './unit-component-coverage.mjs';
import { workerCpuPlan } from './unit-targets.mjs';
import { prepareNativeUnits } from './verify-native-host.mjs';
import { verifyCTest } from './verify-unit-ctest.mjs';
import { checkedPath } from '../output-path.mjs';
import { unitCpuProfile } from '../build-targets.mjs';

export function unitMedia(view, inputs) {
    if (includesOwner('addon')) inputs.set('WINNT/SYSTEM32/NTIO.SYS', null);
    if (view && unitPublication().keys['classifier-media']) {
        for (const {stamp, digest} of publishedProof('classifier-media').inputs) {
            const [file] = stamp;
            assert.deepEqual(toolIdentity(file), stamp, 'Changed media. Rebuild test inputs: ' + file);
            view.set(file, {digest});
        }
    }
    return ['WINNT', ...(includesOwner('nthook-dll') ? ['DOS', 'WIN31'] : [])];
}

export async function unitGate(root, limit, inputs, write = console.log, persist = false) {
    const foundation = scope === 'all' ? await checkFoundation(root, limit, write) : undefined;
    const gate = { id: 'unit-tests', tier: 'L0', group: true, slots: 0,
        async run(submit) {
            deadline('start', 'L0', gate.id);
            try {
                gate.summary = {...await runUnitCheckpoint(root, submit, write, limit, persist, inputs), foundation};
            } finally {
                deadline('finish', 'L0', gate.id);
            }
        } };
    return gate;
}

async function checkFoundation(out, limit, log) {
    const start = performance.now(), cases = [];
    const {keys} = unitPublication();
    const native = await prepareNativeUnits({output:path.join(out,'base'), include:name => name === 'test-support'});
    const host = {name:'native-host', profiles:native.selectedCases.map(() => 'shared'), coordinator:true};
    const context = {keys:JSON.stringify(keys), host, out, start, log, cpuProfile:unitCpuProfile(),
        cases, outsideSelection:[], retain(file, data) {
            checkedPath(out, {buildOnly:true, mkdir:true});
            writeJson(file, data);
        }};
    const lanes = ['support','tools'].map(group => ({
        name:'test-' + group, group, script:'test/support/unit/verify-test-support-units.mjs', args:['--group',group]
    }));
    lanes.push(host);
    await runGatePlan(lanes.map(lane => ({id:lane.name, tier:'foundation', group:lane.coordinator, run(submit) {
        lane.receipt = {name:lane.name};
        if (lane === host) lane.run = () => native.execute(submit);
        return runLane(context,lane);
    }})), limit);
    assert(cases.every(row => infrastructureCase(row) && row.input && row.fault));
    const summary = {selected:unitIdentities(cases).length, reused:cases.filter(row=>row.reused).length,
        elapsedMs:Math.round(performance.now()-start)};
    log(JSON.stringify({foundation:summary}));
    return summary;
}

function hostTime() {
    const totals = {user: 0, sys: 0, idle: 0, irq: 0};
    for (const {times} of cpus()) for (const key of Object.keys(totals)) totals[key] += times[key];
    return totals;
}

function sum(items, value) { return items.reduce((total, item) => total + value(item), 0); }

async function runUnitCheckpoint(OutputRoot, submit, write, limit, persist, inputs) {
    const queueReadyMs = Date.now();
    const before = hostTime();
    const start = performance.now();
    const log = (...args) => write(format(...args));
    const out = checkedPath(OutputRoot, {buildOnly:true});
    assert(!fs.existsSync(out), 'Expected fresh unit output: ' + out);
    function retain(file, report) {
        checkedPath(out, {buildOnly:true, mkdir:true});
        writeJson(file, report);
    }
    const cpuProfile = unitCpuProfile();
    const {cpu, images, keys, owners, addons, matrix} = unitPublication();
    assert(owners?.length && (!includesOwner('lib-win32') || matrix) &&
        (!includesOwner('addon') || addons?.length), 'Rebuild unit inventory and platform qualifications');
    assert.equal(cpu, cpuProfile, 'Build test inputs for the selected CPU');
    const otherCpu = cpuProfile === 'spc486' ? 'spc386' : 'spc486';
    const native = await prepareNativeUnits({output:path.join(out, 'native-host'), include:name => includesOwner(name) && name !== 'test-support'});
    const {plan, profiles} = workerCpuPlan(native.selectedCases, images, cpuProfile, includesOwner('mvdm-host'));
    const host = {name:'native-host', profiles, coordinator:true, run:() => native.execute(submit)};
    const replay = {name:'cpu-worker-' + otherCpu, primary:host.name, priority:unitLayer('mvdm-host'),
        script:'test/support/unit/verify-native-host.mjs', args:['--suite','cpu-units'], cpuProfile:otherCpu};
    const ctest = {name:'ctest', coordinator:true, run:root => verifyCTest(root, limit, false, submit)};
    const lanes = [
        ...exact && !publishedProof('ctest-shared-source').plans[0].tests.some(test => includesOwner(test.name.split('.')[0])) ? [] : [ctest],
        ...includesOwner('addon') ? [{name:'addon', priority:unitLayer('addon'), async run(root) {
            const { verifyAddon } = await import('../../addon/verify-units.mjs');
            return verifyAddon(root, {inputs});
        }}] : [],
        ...native.selectedCases.length ? [host] : [],
        ...Object.keys(plan).length ? [replay] : []
    ];
    for (const lane of lanes) lane.receipt = {name:lane.name, status:'not-run'};
    const stage = lanes.map(lane => lane.receipt);
    const cases = [];
    const outsideSelection = [];
    const shared = [];
    const addonImages = new Map();
    if (includesOwner('addon')) for (const file of addons)
        addonImages.set(file.toLowerCase(), { image: file, units: [] });
    const preparationMs = Math.round(performance.now() - start);

    const receipt = path.join(out, 'checkpoint.json');
    let checkpoint;
    try {
        const context = {keys:JSON.stringify(keys), host, ctest, out, start, log, cpuProfile,
            retain, otherCpu, cases, shared, outsideSelection};
        await runGraph(lanes.map(lane => ({id:lane.name, tier:'L0', lane})), ({id, lane}) => {
            const run = () => runLane(context, lane, lane === replay ? plan : undefined);
            return lane.coordinator ? run() : submit({id, run, priority:lane.priority});
        });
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

        for (const item of cases) {
            if (!item.images) continue;
            for (const name of new Set(item.images.map(image => image.toLowerCase())))
                addonImages.get(name)?.units.push(item.case ?? item.name);
        }
        const addonCoverage = [...addonImages.values()];
        const uncoveredAddons = addonCoverage.filter(row => !row.units.length).map(row => row.image);
        const componentCoverage = unitComponentCoverage(new Set(owners), cases, includesOwner);
        return {
            ...progress,
            addonCoverage, uncoveredAddons,
            componentCoverage,
            cases, shared, outsideSelection,
            preparationMs: preparationMs + sum(stage, lane => lane.preparationMs ?? 0),
            buildMs: sum(stage, lane => lane.buildMs ?? 0),
            executionMs: sum(stage, lane => lane.executionMs ?? 0)
        };
    }
}

const slowest = cases => [...cases].sort((a, b) => b.elapsedMs - a.elapsedMs).slice(0, 10);

function details(checkpoint) {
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
    uncoveredAddons, componentCoverage, elapsedMs, queueReadyMs}, before, log) {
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
    // CPU is part of the identity. Only actual case receipts can witness an alias.
    const ids = unitIdentities([...cases, ...shared]);
    const primaryIds = new Set(ids.slice(0, cases.length));
    const aliases = shared.filter(row => row.coveredBy === cpuProfile);
    for (const row of aliases) {
        const id = unitIdentity({...row, cpuProfile});
        assert(primaryIds.has(id), 'No successful primary CPU receipt: ' + id);
    }
    log('Shared CTest source checks', shared.length - aliases.length);
    log('Shared CPU cases', aliases.length);
    assert(!uncoveredAddons.length, 'Released addon images without a default unit witness: ' + uncoveredAddons.join(', '));
    assert(!componentCoverage.unknown.length, 'Unit executions named unknown component owners: ' + componentCoverage.unknown.join(', '));
    assert(!componentCoverage.uncovered.length, 'Production components without a default unit witness: ' + componentCoverage.uncovered.join(', '));
    for (const [index, item] of cases.entries()) {
        assert(item.fault && item.input, 'Missing assertion or input: ' + ids[index]);
        if (item.reused) assert.match(item.proofKey, /^[a-f0-9]{64}$/);
    }
    const selection = createHash('sha256').update(JSON.stringify(ids.sort())).digest('hex');
    log('Unit selection SHA256', selection);
    const byKind = Map.groupBy(outsideSelection, row => row.kind);
    log('Outside unit execution', Object.fromEntries([...byKind].map(([kind, rows]) => [kind, rows.length])));
    assert(cases.length && !cases.some(infrastructureCase), 'Expected product units only');
    const reused = sum(stage, row => row.reused ?? 0);
    if (process.env.NTVDM_TRACE_ENTRY) {
        log(JSON.stringify({unitRunner: runnerTrace()}));
        for (const row of slowest(cases))
            log('unit latency', unitIdentity(row), row.elapsedMs);
    }
    log('PASS audited unit checkpoint: ' + cases.length + ' selected, ' +
        (cases.length - reused) + ' executed, ' + reused + ' reused; ' +
        outsideSelection.length + ' cases outside this selection');
    return { elapsedMs, queueReadyMs, selected: cases.length, reused, selection };
}

function accept(lane, report, {ctest, host, cpuProfile, otherCpu, cases, shared, outsideSelection, log}) {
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
        const witnesses = new Map(report.cases.filter(row => row.architecture === 'x86').map(row => [row.name, row]));
        for (const name of report.shared) {
            const original = witnesses.get(name);
            assert(original, 'Missing source check receipt: ' + name);
            shared.push({name, component: original.component, architecture: 'x64', coveredBy: 'x86', cpuProfile: 'shared'});
        }
    }
    if (lane.primary) {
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

async function runLane(context, lane, plan) {
    const {out, start, log, cpuProfile, retain} = context;
    const status = lane.receipt;
    const root = path.join(out, lane.name);
    const executable = process.execPath;
    const args = lane.script && [path.join(repo, lane.script), ...lane.args, '--output-root', root];
    status.slots = lane.coordinator ? 0 : 1;
    status.startMs = Math.round(performance.now() - start);
    status.status = 'running';
    let pid;
    const capture = {};
    try {
        if (lane.run) return accept(lane, await lane.run(root, status.slots), context);
        const processResult = await runOwned(executable, args, {
            capture, timeout: 600000,
            env: {...process.env, CMAKE_BUILD_PARALLEL_LEVEL: String(status.slots),
                NTVDM_TEST_MEDIA: undefined,
                NTVDM_UNIT_REPORT: 'stdout', NTVDM_UNIT_KEYS:context.keys,
                NTVDM_CPU_PLAN: lane.primary ? JSON.stringify(plan) : undefined,
                NTVDM_UNIT_CPU_PROFILE: lane.cpuProfile ?? cpuProfile},
            onSpawn: id => { pid = id; }
        });
        if (processResult.exit !== 0) {
            process.stderr.write(capture.stdout + capture.stderr);
            assert.fail('Unit checkpoint lane failed: ' + lane.name + ' exit=' + processResult.exit);
        }
        accept(lane, JSON.parse(capture.stdout.trimEnd().split('\n').at(-1)), context);
    } catch (error) {
        status.status = 'failed';
        status.error = error.message;
        if (!lane.run) retain(root + '.failure.json', { pid, executable, args, cwd: repo, plan, ...capture });
        throw error;
    } finally {
        status.elapsedMs = Math.round(performance.now() - start) - status.startMs;
        const {name, ...detail} = status;
        log(JSON.stringify({lane:name, ...detail}));
    }
}
if (import.meta.main) {
    const { OutputRoot } = fixtureOptions(['OutputRoot']);
    const limit = await prepareSuiteDesktop();
    delete process.env.NTVDM_TEST_MEDIA;
    const gate = await unitGate(OutputRoot, limit, undefined, console.log, Boolean(process.env.NTVDM_DELIVERY_TEST_ROOT));
    deadline('queue', 1);
    await runGatePlan([gate], limit);
    console.log('unit-summary', JSON.stringify(gate.summary));
}
