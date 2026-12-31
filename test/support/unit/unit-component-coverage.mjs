import { execFile } from '../integration-process.mjs';

export async function productionPaths(cwd, run = execFile) {
    const {stdout} = await run('git', ['ls-files', '-z', '--cached', '--others', '--exclude-standard', '--', 'src/'],
        {cwd, encoding: 'utf8'});
    return stdout.split('\0');
}

const packageProviders = new Map([
    ['mvdm-templates', {lane: 'native-contracts', profile: 'ccpu-shared-xp-video',
        case: 'cvidc-vector-binding-fixture'}],
    ['ntvdmd-dll', {lane: 'host-objects', suite: 'debugger-segment-notice',
        case: 'debugger-segment-notice-test'}],
    ['vjoy-dll', {lane: 'native-contracts', profile: 'vjoy-gameport', case: 'vjoy-gameport-test'}]
]);

export function infrastructureCase({component, architecture, lane}) {
    if (component === 'tools') return architecture === 'host' && lane === 'test-tools';
    if (component !== 'test-support') return false;
    if (architecture === 'host') return lane === 'test-support';
    return (architecture === 'x86' || architecture === 'x64') &&
        (lane === 'native-contracts' || lane === 'host-objects');
}

export function productionOwners(paths) {
    return new Set(paths.map(file => file.split('/'))
        .filter(parts => parts[0] === 'src' && parts.length > 2).map(parts => parts[1]));
}

export function unitComponentCoverage(paths, cases, include = () => true) {
    const owners = paths instanceof Set ? paths : productionOwners(paths);
    const direct = new Map(), witnesses = new Map(), unknown = new Set();
    for (const item of cases) {
        const {component, architecture, lane} = item;
        if (infrastructureCase(item)) continue;
        if (!owners.has(component)) unknown.add(component);
        if (item.passed !== true || (architecture !== 'x86' && architecture !== 'x64')) continue;
        direct.set(component, (direct.get(component) ?? 0) + 1);
        if (component !== 'mvdm-host' || architecture !== 'x86') continue;
        for (const [name, provider] of packageProviders) {
            if (item.case === provider.case && lane === provider.lane &&
                (provider.profile ? item.profile === provider.profile : item.suite === provider.suite))
                witnesses.set(name, (witnesses.get(name) ?? 0) + 1);
        }
    }
    const coverage = [...owners].filter(name => include(name) &&
        (!packageProviders.has(name) || include('mvdm-host'))).sort().map(name => {
        if (name === 'mvdm-guest') {
            return {name, kind: 'external-guest', runs: 0};
        }
        const provider = packageProviders.get(name);
        if (provider) return {name, kind: 'provider', owner: 'mvdm-host', witness: provider, runs: witnesses.get(name) ?? 0};
        return {name, kind: 'direct', runs: direct.get(name) ?? 0};
    });
    return {
        coverage,
        uncovered: coverage.filter(row => row.kind !== 'external-guest' && !row.runs).map(row => row.name),
        unknown: [...unknown].sort()
    };
}
