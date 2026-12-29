import assert from 'node:assert/strict';

export function testTiers({ gates, suites, tiers }) {
    assert.deepEqual(Object.keys(tiers).sort(), ['L0','L1','L2','L3','L4']);
    assert.deepEqual(tiers.L0, ['unit-tests']);
    const groups = { ...tiers, L5: suites.win9x };
    for (const [tier, names] of Object.entries(groups))
        assert(Array.isArray(names) && names.length, 'Empty tier: ' + tier);
    assert.equal(new Set(Object.keys(gates).map(name => name.toLowerCase())).size,
        Object.keys(gates).length, 'Ambiguous gate spelling');
    assert.deepEqual(Object.values(groups).flat().sort(), Object.keys(gates).sort(), 'Each gate needs exactly one tier');
    return groups;
}

export function tierTimes(manifest, rows, leases) {
    const result = {};
    for (const [tier, names] of Object.entries(testTiers(manifest))) {
        const groups = rows.filter(r => names.includes(r.Gate) && !r.PassedIn);
        if (!groups.length) continue;
        const jobs = leases ? leases.filter(job => job.Tier === tier) : groups.map(row => ({
            StartMs: row.StartMs, ReleasedMs: row.StartMs + row.ElapsedMs + row.CleanupMs
        }));
        jobs.sort((a, b) => a.StartMs - b.StartMs);
        let end = 0, active = 0, slots = 0, queued = 0;
        for (const job of jobs) {
            active += Math.max(0, job.ReleasedMs - Math.max(end, job.StartMs));
            end = Math.max(end, job.ReleasedMs);
            if (leases) {
                slots += job.Slots * (job.ReleasedMs - job.StartMs);
                queued += job.StartMs - job.ReadyMs;
            }
        }
        result[tier] = { Groups: groups.length, ActiveMs: active, SpanMs: end - (jobs[0]?.StartMs ?? 0),
            ...(leases && { SlotMs: slots, QueueMs: queued }) };
    }
    return result;
}

export function gatePlan(manifest, suite, only, skipUnits, level = 'large') {
    assert(['small', 'medium', 'large'].includes(level), 'Unknown test level');
    assert(level !== 'small' || (!skipUnits && only === undefined), 'Small requires the unit checkpoint alone');
    const { gates, suites } = manifest;
    const tiers = testTiers(manifest);
    const names = Object.keys(gates);
    const canonical = new Map(names.map(name => [name.toLowerCase(), name]));
    assert.equal(canonical.size, names.length, 'Duplicate gate registration');
    const available = new Set(level === 'small' ? ['unit-tests'] :
        suite === 'Full' ? names : suites.shared.concat(suites[suite]));
    if (level === 'medium') for (const name of suites.win9x) available.delete(name);
    if (skipUnits) available.delete('unit-tests');
    if (/^L[0-5](,L[0-5])*$/.test(only)) {
        const selected = only.split(',').sort();
        assert(skipUnits === !selected.includes('L0') && suite === 'Full' && level === 'large');
        only = selected.flatMap(tier => tiers[tier]).join(',');
    }
    const requested = only?.split(',').map(name => canonical.get(name.toLowerCase())) ?? [];
    assert(new Set(requested).size === requested.length && requested.every(name => available.has(name)),
        'Unknown or repeated test gate or outside the selected suite');
    const planned = requested.length ? new Set(requested) : available;
    if (!skipUnits) planned.add('unit-tests');
    return { requested, planned };
}

export function dispatch(planned, retained) {
    const pending = new Set(planned);
    for (const name of retained.keys()) assert(pending.delete(name), 'Unplanned retained gate: ' + name);
    const only = (...names) => pending.size > 0 && [...pending].every(name => names.includes(name));
    return {
        wants: (...names) => names.some(name => pending.has(name)),
        only,
        integrationOnly: (...names) => only('unit-tests', ...names),
        start(name) {
            if (!planned.has(name) || retained.has(name)) return false;
            assert(pending.delete(name), 'Repeated gate: ' + name);
            return true;
        },
        verify(rows) {
            assert(!pending.size, 'Missing gates: ' + [...pending]);
            const missing = new Set(planned);
            for (const row of rows)
                assert(row.Passed === true && row.Status === 'passed' && missing.delete(row.Gate),
                    'Invalid gate receipt: ' + row.Gate);
            assert(!missing.size, 'Missing gate receipts: ' + [...missing]);
        }
    };
}

// The registry maps build targets to their actual consumers. Subsumed
// targets and tools shared by several layers need only one receipt.
export function fixturePlan({wants, only}, {fixtures}) {
    const targets = arch => Object.keys(fixtures[arch]).filter(t => wants(...fixtures[arch][t]));
    const full = wants(...fixtures.fullObserver) || !only(...Object.values(fixtures.x86).flat(),
        ...Object.values(fixtures.x64).flat(), 'unit-tests');
    const x86 = targets('x86'), x64 = targets('x64');
    const covered = new Set();
    if (full) covered.add('worker-window-snapshot');
    if (x86.includes('win3-modes')) covered.add('win3-pixel');
    if (x64.includes('private-mouse-tools')) covered.add('console-live-snapshot');
    x64.unshift(full ? 'observation-tools' : 'console-startup-observer');
    return {x86: x86.filter(t => !covered.has(t)), x64: x64.filter(t => !covered.has(t))};
}
