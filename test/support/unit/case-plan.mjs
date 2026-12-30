import assert from 'node:assert/strict';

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

// One selection contract for both native catalogs. Preserve declaration order
// on the primary CPU and the primary plan's order on replay.
export function registerUnits(profiles, plan, include) {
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
            return include(owner) && (!plan || plan[name].includes(item.name ?? item.image));
        });
        if (!cases.length && (plan || profile.cases.length || !include(profile.component))) continue;
        const architectures = plan ? ['x86'] : profile.architectures ?? ['x86'];
        entries.push([name, {...profile, cases, architectures}]);
    }
    return entries;
}

// A lane serializes consumers of the same resource. Stop assigning work on
// failure, drain the workers already started and retain registration order.
export async function runCaseLanes(items, lane, receipts, run, schedule, priority) {
    const rows = items.map(() => []);
    const queues = Map.groupBy(items.keys(), i => lane(items[i], i));
    let failure;
    const pending = [];
    async function execute(i) {
        if (failure) return;
        try { await run(items[i], rows[i], i); }
        catch (error) { failure ??= error; }
    }
    for (const queue of queues.values()) {
        if (schedule && priority) {
            // One shared resource per queue. Release it after each profile so
            // later owners cannot bypass earlier work on a different graph.
            for (const i of queue)
                pending.push(schedule({ resource: queue, priority: priority(items[i]), run: () => execute(i) }));
            continue;
        }
        const drain = async () => { for (const i of queue) await execute(i); };
        pending.push(schedule ? schedule(drain) : drain());
        // Let peer catalogs enqueue their next resource before we claim another.
        if (schedule) await Promise.resolve();
    }
    await Promise.all(pending);
    for (const group of rows) receipts.push(...group);
    if (failure) throw failure;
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
