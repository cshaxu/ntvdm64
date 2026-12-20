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
