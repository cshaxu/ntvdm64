import assert from 'node:assert/strict';

export function tierTimes(tiers, rows, leases) {
    const result = {};
    for (const [tier, names] of Object.entries(tiers)) {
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
    assert(['Full', 'Product', 'Control'].includes(suite), 'Invalid verification suite');
    const tiers = { L0: [], L1: [], L2: [], L3: [], L4: [], L5: [] };
    const canonical = new Map();
    for (const [name, { tier, requires }] of Object.entries(manifest.gates)) {
        assert(typeof tier === 'string' && Object.hasOwn(tiers, tier) && Array.isArray(requires), name);
        tiers[tier].push(name);
        canonical.set(name.toLowerCase(), name);
    }
    assert.equal(canonical.size, Object.keys(manifest.gates).length, 'Ambiguous gate spelling');
    assert.deepEqual(tiers.L0, ['unit-tests']);
    for (const [tier, names] of Object.entries(tiers)) assert(names.length, 'Empty tier: ' + tier);
    const available = new Set(level === 'small' ? tiers.L0 :
        suite === 'Full' ? canonical.values() : suite === 'Control' ? [...tiers.L0, ...tiers.L2] :
            [...tiers.L0, ...tiers.L2, ...tiers.L1]);
    if (level === 'medium') for (const name of tiers.L5) available.delete(name);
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
    return { requested, planned, tiers };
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

// Runtime payloads may require an observer without any fixture build.
export function fixturePlan({wants, only}, {fixtures, gates}) {
    const targets = arch => Object.keys(fixtures[arch]).filter(t => wants(...fixtures[arch][t]));
    const full = wants(...fixtures.fullObserver) || !only(...Object.keys(gates));
    return {x86: targets('x86'), x64: [full ? 'observation-tools' : 'console-startup-observer', ...targets('x64')]};
}
