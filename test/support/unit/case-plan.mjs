import assert from 'node:assert/strict';

export const nativeGrants = ['host', 'independent', 'replay'];

// A scheduler lane is not a different test. Keep real CPU and ABI variants.
const identity = row => JSON.stringify([row.component, row.architecture, row.cpuProfile,
    row.suite ?? row.profile, row.case ?? row.name, row.source]);

export function unitIdentities(cases) {
    const seen = new Set();
    for (const row of cases) {
        const id = identity(row);
        assert(!seen.has(id), 'Duplicate unit registration: ' + id);
        seen.add(id);
    }
    return [...seen];
}

export function contract(name, item, args) {
    const faults = [name + '/' + (item.name ?? item.image), 'exit != ' + (item.expectedExit ?? item.exit ?? 0)];
    for (const marker of [...(item.markers ?? []), item.marker, item.stderrMarker].filter(Boolean))
        faults.push('missing ' + marker);
    if (item.reject) faults.push('unexpected ' + item.reject);
    for (const [pattern, count] of item.counts ?? (item.count ? [item.count] : []))
        faults.push(pattern + ' count != ' + count);
    if (item.lineCount) faults.push('case lines != ' + item.lineCount);
    if (item.check || item.checkVector) faults.push((item.check ?? item.checkVector).name || 'custom check');
    return {input: [item.image, ...args, item.source].filter(value => value != null).join(' '), fault: faults.join(' | ')};
}

// One selection contract for both native catalogs. Preserve declaration order
// on the primary CPU and the primary plan's order on replay.
export function registerUnits(profiles, plan, include, matches = () => true) {
    const entries = [];
    for (const name of Object.keys(plan || profiles)) {
        if (!Object.hasOwn(profiles, name)) continue;
        const profile = profiles[name];
        const cases = profile.cases.filter(item => {
            const kind = item.testKind ?? profile.testKind ?? item.kind ?? profile.kind;
            assert(kind === undefined || kind === 'unit', 'Unknown fixture class: ' + kind);
            assert(!item.source?.startsWith('test/integration/'), 'Integration fixture in unit selection: ' + item.source);
            const owner = item.component ?? profile.component;
            assert(owner, 'Missing unit owner: ' + name);
            return include(owner) && matches(item, profile) && (!plan || plan[name].includes(item.name ?? item.image));
        });
        if (!cases.length && (plan || !matches({}, profile) || profile.cases.length || !include(profile.component))) continue;
        const architectures = plan ? ['x86'] : profile.architectures ?? ['x86'];
        entries.push([name, {...profile, cases, architectures}]);
    }
    return entries;
}

// A lane serializes consumers of the same resource. Stop assigning work on
// failure, drain the workers already started and retain registration order.
export async function runCaseLanes(items, lane, receipts, run, schedule, priority) {
    const rows = items.map(() => []);
    const resources = new Map();
    let failure;
    await Promise.all(items.map((item, i) => {
        const key = lane(item, i);
        if (!resources.has(key)) resources.set(key, {});
        return schedule({resource: resources.get(key), priority: priority(item), async run() {
            if (failure) return;
            try { await run(item, rows[i], i); }
            catch (error) { failure ??= error; }
        }});
    }));
    for (const group of rows) receipts.push(...group);
    if (failure) throw failure;
}

// Both catalogs describe the same worker images. Their module and
// platform policies stay with the respective build graph.
export function selectedUnits(key, profile, architecture, graph, moduleFor, building = false) {
    const worker = graph === 'worker';
    return profile.cases.map(item => ({
        ...key, case: item.name ?? item.image, architecture,
        component: item.component ?? profile.component,
        workerImage: worker ? item.image : undefined,
        workerModule: moduleFor(item, worker),
        ...(building && (item.platform ?? profile.platform) && {platform: true})
    }));
}

export function verifyReceipts({selectedCases, shared, cases}) {
    planCases(shared ? selectedCases.filter(row => !shared.includes(row)) : selectedCases)(cases);
}

// Native contracts and host objects report in registration order, including replay.
export function planCases(cases) {
    const expected = unitIdentities(cases);
    return actual => {
        assert(actual.every(row => row.passed), 'Failed unit receipt');
        assert.deepEqual(actual.map(identity), expected, 'Unit receipts differ from selection');
    };
}

export function checkReplay(plan, selected) {
    assert.deepEqual(selected.map(row => [row.suite ?? row.profile, row.case, row.architecture]),
        Object.entries(plan).flatMap(([name, labels]) => labels.map(label => [name, label, 'x86'])),
        'CPU replay differs from the primary selection');
}
