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

const editors = versions => versions.map(v => 'win' + v + '-vdmboot-windowed-editors');
const editors3x = editors(['30', '31', '32']);
const editors9x = editors(['95', '98', 'me']);
export function fixturePlan({wants, integrationOnly}) {
    const desktops = ['win101-ntdos', 'win203-ntdos'];
    const bootOnly = integrationOnly('dos-shell', ...desktops, 'win16-messages', 'win16-dde', 'win16-controls', 'win16-callbacks', 'win16-media', 'win16-lfn', 'win16-documents', 'win16-idle', 'dos-vdmboot', 'win3-vdmboot-modes', ...editors3x, 'patch-relocation');
    const x86 = [], x64 = [bootOnly ? 'console-startup-observer' : 'observation-tools'];
    if (bootOnly && wants('dos-vdmboot')) x64.push('worker-window-snapshot');
    if (wants('win3-vdmboot-modes')) x86.push('win3-modes');
    else if (wants('win31-vdmboot-windowed-editors')) x86.push('win3-pixel');
    if (wants('win31-vdmboot-windowed-editors')) x86.push('drive-ordered-command');
    if (wants('win95-vdmboot-windowed-editors')) x86.push('win95-lfncmp95');
    const early = wants(...desktops);
    if (early) {
        x86.push('guest-early', 'drive-pe-return');
        x64.push('drive-pe-return');
    }
    if (wants('win16-desktop')) x86.push('wow-desktop');
    if (wants('win16-messages')) {
        const native = ['wow-message-external', 'wow-message-cross', 'wow-message-pending'];
        x86.push(...native, 'wow-reply-payload', ...[6, 70, 134].map(m => 'win16-message-guest-' + m),
            ...[31, 38, 262].map(m => 'win16-message-' + m));
        x64.push(...native);
    }
    if (wants('win16-dde')) x86.push('win16-message-518', 'win16-message-1542');
    if (wants('win16-controls')) x86.push('guest-api');
    if (wants('win16-documents', 'win16-idle')) x86.push('wow-idle-clients');
    if (wants('win16-documents')) x86.push('wow-multi-dialog');
    if (wants('win16-documents', 'win16-callbacks')) x86.push('win16-controls');
    if (wants('win16-lfn')) x86.push('guest-lfn');
    if (wants('win16-dde', 'win16-media', 'win16-documents', 'win16-callbacks')) x86.push('win16-probes');
    if (wants('win16-controls', 'win16-callbacks', 'win16-media')) x86.push('win16-shell-probes');
    if (wants(...editors3x, ...editors9x)) x64.push('win31-probe-paths');
    if (wants('dos-shell', 'win16-media', 'win31-vdmboot-windowed-editors', ...editors9x)) x64.push('audio-output-observer');
    if (wants('dos-shell')) {
        x86.push('native-vt-producer');
        x64.push('native-vt-producer', 'native-host-root-probe');
    }
    if (wants('dos-vdmboot')) x86.push('mixed-batch-cui');
    if (wants('dos-vdmboot', 'win16-desktop')) x64.push('mixed-batch-cui');
    if (early || wants('patch-relocation', 'win3-vdmboot-modes', ...editors3x, ...editors9x))
        x64.push('private-mouse-tools');
    else if (wants('dos-vdmboot')) x64.push('console-live-snapshot');
    return {x86, x64};
}
