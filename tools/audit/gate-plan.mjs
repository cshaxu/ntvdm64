import assert from 'node:assert/strict';

export function gatePlan({ gates, suites }, suite, only, skipUnits, library) {
    const names = Object.keys(gates);
    const canonical = new Map(names.map(name => [name.toLowerCase(), name]));
    assert.equal(canonical.size, names.length, 'Duplicate gate registration');
    const available = new Set(suite === 'Full' ? names : suites.shared.concat(suites[suite]));
    if (!library) available.delete('library-boundary');
    if (skipUnits) available.delete('unit-tests');
    const requested = only?.split(',').map(name => canonical.get(name.toLowerCase())) ?? [];
    assert(new Set(requested).size === requested.length && requested.every(name => available.has(name)),
        'Unknown or repeated test gate or outside the selected suite');
    const planned = requested.length ? new Set(requested) : available;
    if (!requested.length && suite === 'Full')
        for (const name of suites.targetedOnly) planned.delete(name);
    if (!skipUnits) planned.add('unit-tests');
    return { requested, planned };
}

export function dispatch(planned, retained) {
    const pending = new Set(planned);
    for (const name of retained.keys()) assert(pending.delete(name), 'Unplanned retained gate: ' + name);
    return {
        wants: (...names) => names.some(name => pending.has(name)),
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

// Only fixed delivery inputs. Parameterized graphs retain their own builds.
export function fixturePlan(wants, guestCommand) {
    const x86 = [], x64 = ['observation-tools'];
    if (wants('keyb-tsr-exit')) x86.push('guest-video-int10');
    if (guestCommand) x86.push('guest-command');
    if (wants('guest-audio', 'wow-ole-descriptors')) x86.push('win16-shell-probes');
    if (wants('wow-guest-controls')) x86.push('guest-api');
    if (wants('guest-audio', 'guest-lfn', 'modern-edit-return', 'ntvdmd-live',
        'wow-ole-descriptors', 'wow-native-launch', 'keyb-tsr-exit')) x64.push('logon-environment');
    if (wants('guest-audio', 'win95-startup-audio', 'win98-startup-audio', 'winme-startup-audio', ...['31', '95'].flatMap(v => ['desktop-audio', 'audio', 'wav', 'midi']
        .map(kind => 'win' + v + '-' + kind)))) x64.push('audio-output-observer');
    if (wants('mixed-batch-hooks')) {
        x86.push('mixed-batch-cui');
        x64.push('mixed-batch-cui');
    }
    return {x86, x64};
}
