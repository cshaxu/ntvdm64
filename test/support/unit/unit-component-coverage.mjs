const packageProviders = new Map([
    ['mvdm-templates', {lane: 'native-contracts', profile: 'ccpu-shared-xp-video',
        case: 'cvidc-vector-binding-fixture'}],
    ['ntvdmd-dll', {lane: 'host-objects', suite: 'debugger-segment-notice',
        case: 'debugger-segment-notice-test'}],
    ['vjoy-dll', {lane: 'native-contracts', profile: 'vjoy-gameport', case: 'vjoy-gameport-test'}]
]);

export function unitComponentCoverage(trackedPaths, cases, include = () => true) {
    const owners = new Set(trackedPaths.map(file => file.split('/'))
        .filter(parts => parts[0] === 'src' && parts.length > 2).map(parts => parts[1]));
    const coverage = [...owners].filter(name => include(name) &&
        (!packageProviders.has(name) || include('mvdm-host'))).sort().map(name => {
        if (name === 'mvdm-guest') {
            return {name, kind: 'external-guest', runs: 0};
        }
        const provider = packageProviders.get(name);
        if (provider) {
            const runs = cases.filter(item => item.passed === true &&
                item.component === 'mvdm-host' && item.architecture === 'x86' &&
                Object.entries(provider).every(([key, value]) => item[key] === value)).length;
            return {name, kind: 'provider', owner: 'mvdm-host', witness: provider, runs};
        }
        const runs = cases.filter(item => item.passed === true && item.component === name &&
            (item.architecture === 'x86' || item.architecture === 'x64')).length;
        return {name, kind: 'direct', runs};
    });
    return {
        coverage,
        uncovered: coverage.filter(row => row.kind !== 'external-guest' && !row.runs).map(row => row.name),
        unknown: [...new Set(cases
            .filter(item => !(item.component === 'tools' && item.architecture === 'host' && item.lane === 'test-support'))
            .map(item => item.component)
            .filter(name => name !== 'test-support' && !owners.has(name)))].sort()
    };
}
