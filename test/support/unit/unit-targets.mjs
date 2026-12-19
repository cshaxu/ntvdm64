import assert from 'node:assert/strict';
import path from 'node:path';
import { buildEnvironment, cmdLine, repo, runOwned, writeJson } from '../fixture-process.mjs';

export function unitCpuProfile() {
    const profile = process.env.NTVDM_UNIT_CPU_PROFILE ?? 'spc486';
    assert(['spc386', 'spc486'].includes(profile), 'Expected unit CPU profile spc386 or spc486');
    return profile;
}

export function unitProductRoot(architecture) {
    return architecture === 'x86' && unitCpuProfile() === 'spc386'
        ? 'build/.ninja/msvc-x86-spc386-release'
        : 'build/.ninja/msvc-' + architecture + '-release';
}

export async function buildUnitTargets(architecture, graph, targets, prefix) {
    assert(['x86', 'x64'].includes(architecture));
    assert(['ctest', 'fixtures', 'worker', 'frontend', 'monitor', 'launcher', 'service', 'wow32', 'controls'].includes(graph));
    assert(targets.length && targets.every(target => /^[a-zA-Z0-9_.-]+$/.test(target)));
    const script = path.join(repo, 'test/support/unit/build-unit-targets.cmd');
    const executable = process.env.ComSpec ?? 'cmd.exe';
    const args = ['/d', '/v:off', '/s', '/c', cmdLine(script, [architecture, graph, ...new Set(targets)])];
    return runOwned(executable, args, {
        env: await buildEnvironment(architecture),
        stdout: prefix + '.stdout', stderr: prefix + '.stderr', timeout: 600000, windowsVerbatimArguments: true,
        onSpawn: pid => writeJson(prefix + '.owner.json', {pid, executable, args, cwd: repo})
    });
}

// A developer environment is process-local. Prepare the two independent
// environments together without running two writers on any Ninja tree.
export async function prepareUnitBuilds(architectures) {
    const results = await Promise.allSettled([...new Set(architectures)].map(buildEnvironment));
    const errors = results.filter(result => result.status === 'rejected').map(result => result.reason);
    if (errors.length) throw new AggregateError(errors, 'MSVC setup failed');
}

export async function buildUnitGroups(selections, output, receipts) {
    const groups = new Map();
    for (const {architecture, graph, target} of selections) {
        const key = architecture + '-' + graph;
        if (!groups.has(key)) groups.set(key, {architecture, graph, targets: new Set()});
        groups.get(key).targets.add(target);
    }
    let started = performance.now();
    await prepareUnitBuilds([...groups.values()].map(group => group.architecture));
    for (const [key, {architecture, graph, targets}] of groups) {
        const result = await buildUnitTargets(architecture, graph, [...targets], path.join(output, key + '-build'));
        receipts.push({architecture, graph, targets: [...targets],
            elapsedMs: Math.round(performance.now() - started), ...result});
        assert.equal(result.exit, 0, 'Fixture build failed: ' + key);
        started = performance.now();
    }
}

export function verifyCpuCompileProfile(ninja, profile) {
    assert(['spc386', 'spc486'].includes(profile), 'Unknown CPU profile');
    const owner = /^build [^\r\n]*c_main\.c\.obj:[^\r\n]*\r?\n(?:  [^\r\n]*\r?\n)*?  FLAGS = ([^\r\n]+)/m.exec(ninja);
    assert(owner, 'Missing original CCPU compile rule');
    assert.match(owner[1], /(?:^| )\/DSPC386(?: |$)/, 'Missing base CCPU profile');
    assert.equal(/(?:^| )\/DSPC486(?: |$)/.test(owner[1]), profile === 'spc486', 'Wrong actual CPU compile profile');
    return owner[1];
}

// Only x86 worker images can change when the checkpoint switches CPU.
// Consume the primary selection, including its layer and case filters.
export function otherCpuCases(selected, manifest, otherCpu, include486) {
    const images = new Map(manifest.trim().split(/\r?\n/).map(row => row.split('=')));
    const plan = {};
    for (const item of selected) {
        if (!item.workerImage || item.architecture !== 'x86') continue;
        const flag = images.get(item.workerImage + '.exe');
        assert(flag === '0' || flag === '1', 'Unclassified worker image: ' + item.workerImage);
        if (flag === '1' && item.workerImage !== 'ccpu-spc486')
            (plan[item.suite ?? item.profile] ??= []).push(item.case);
    }
    if (include486 && otherCpu === 'spc486') plan['ccpu-spc486'] = ['ccpu-spc486'];
    return plan;
}
