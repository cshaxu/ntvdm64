import fs from 'node:fs';
import assert from 'node:assert/strict';
import path from 'node:path';
import { buildEnvironment, prepareBuildEnvironments, repo, runOwned, writeJson } from '../fixture-process.mjs';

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

// Re-read mutable graph state for every request. Ninja still owns dependency
// checking and regeneration, including when the preset is already configured.
export function currentUnitGraph(cache, product, cpu) {
    const settings = new Map();
    for (const match of cache.matchAll(/^(CMAKE_CACHE_(?:MAJOR|MINOR|PATCH)_VERSION|NTVDM_USE_CCACHE):[^=\r\n]+=([^\r\n]*)/gm))
        settings.set(match[1], match[2]);
    return ['MAJOR', 'MINOR', 'PATCH'].map(part => settings.get('CMAKE_CACHE_' + part + '_VERSION')).join('.') === '4.4.1'
        && settings.get('NTVDM_USE_CCACHE') === 'ON'
        && (!cpu || /^SPC486:BOOL=(ON|OFF)$/m.exec(product)?.[1] === (cpu === 'spc486' ? 'ON' : 'OFF'));
}

function cacheText(directory) {
    const file = path.join(repo, directory, 'CMakeCache.txt');
    return fs.existsSync(file) ? fs.readFileSync(file, 'utf8') : '';
}

export async function buildUnitTargets(architecture, graph, targets, prefix) {
    assert(['x86', 'x64'].includes(architecture));
    assert(targets.length && targets.every(target => /^[a-zA-Z0-9_.-]+$/.test(target)));
    targets = [...new Set(targets)];
    const env = await buildEnvironment(architecture);
    const executable = path.join(env.NTVDM_CMAKE_BIN, 'cmake.exe');
    const invoke = (args, log = prefix) => runOwned(executable, args, {
        env, stdout: log + '.stdout', stderr: log + '.stderr', timeout: 600000,
        onSpawn: pid => writeJson(log + '.owner.json', {pid, executable, args, cwd: repo})
    });
    if (graph === 'fixtures') return invoke([
        '-DFIXTURE_BUILD=' + path.join(repo, 'build/.ninja/fixtures-' + architecture),
        '-DFIXTURE_TARGET=' + targets.join(';'), '-DNTVDM_ARCH=' + architecture,
        '-P', 'tools/build/BuildFixtureGraph.cmake'
    ]);
    const product = unitProductRoot(architecture);
    const graphs = architecture === 'x86' ? ['worker', 'wow32', 'controls'] :
        ['worker', 'frontend', 'monitor', 'launcher', 'service', 'hook'];
    assert(graph === 'ctest' || graphs.includes(graph), 'Invalid unit graph');
    const directory = graph === 'controls' ? 'build/.ninja/msvc-x86-release/call-boundaries-native' :
        graph === 'ctest' ? product : path.join(product, graph);
    const cpu = architecture === 'x86' && graph !== 'controls' && unitCpuProfile();
    const cache = cacheText(directory);
    const parent = cpu && directory !== product ? cacheText(product) : cache;
    if (!fs.existsSync(path.join(repo, directory, 'build.ninja')) || !currentUnitGraph(cache, parent, cpu)) {
        const preset = path.basename(product) + '-ccache';
        const configure = graph === 'controls' ? ['-S', 'tools/build/wow-controls', '-B', directory,
            '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DNTVDM_USE_CCACHE=ON'] : ['--preset', preset];
        const result = await invoke(configure, prefix + '-configure');
        if (result.exit) return result;
        if (graph === 'wow32') {
            const producer = await invoke(['--build', '--preset', preset, '--target', 'wow32'], prefix + '-producer');
            if (producer.exit) return producer;
        }
    }
    return invoke(['--build', directory, '--target', ...targets]);
}

export async function buildUnitGroups(selections, output, receipts) {
    const groups = new Map();
    for (const {architecture, graph, target} of selections) {
        const key = architecture + '-' + graph;
        if (!groups.has(key)) groups.set(key, {architecture, graph, targets: new Set()});
        groups.get(key).targets.add(target);
    }
    let started = performance.now();
    await prepareBuildEnvironments([...groups.values()].map(group => group.architecture));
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
