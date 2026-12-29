import fs from 'node:fs';
import assert from 'node:assert/strict';
import path from 'node:path';
import { buildEnvironment, repo, runOwned, writeJson } from './fixture-process.mjs';

export function unitCpuProfile() {
    const profile = process.env.NTVDM_UNIT_CPU_PROFILE ?? 'spc486';
    assert(['spc386', 'spc486'].includes(profile), 'Expected unit CPU profile spc386 or spc486');
    return profile;
}

export function unitProductRoot(architecture, cpu = unitCpuProfile()) {
    return architecture === 'x86' && cpu === 'spc386'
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

export async function buildUnitTargets(architecture, graph, targets, prefix, expectedFailures = false, slots) {
    assert(['x86', 'x64'].includes(architecture));
    assert(targets.length && targets.every(target => /^[a-zA-Z0-9_.-]+$/.test(target)));
    targets = [...new Set(targets)];
    const env = { ...await buildEnvironment(architecture) };
    if (slots) env.CMAKE_BUILD_PARALLEL_LEVEL = String(slots);
    const executable = path.join(env.NTVDM_CMAKE_BIN, 'cmake.exe');
    const invoke = async (args, log = prefix, tool = executable) => {
        const capture = {};
        const result = await runOwned(tool, args, {
            env, capture, timeout: 600000,
            onSpawn: pid => writeJson(log + '.owner.json', {pid, executable: tool, args, cwd: repo})
        });
        if (result.exit && !expectedFailures)
            process.stderr.write(capture.stdout + capture.stderr);
        if (result.exit || expectedFailures) {
            for (const stream of ['stdout', 'stderr'])
                fs.writeFileSync(log + '.' + stream, capture[stream], {flag: 'wx'});
        }
        return result;
    };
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
    let cache = cacheText(directory);
    const parent = cpu && directory !== product ? cacheText(product) : cache;
    if (!fs.existsSync(path.join(repo, directory, 'build.ninja')) || !currentUnitGraph(cache, parent, cpu)) {
        const preset = path.basename(product) + '-ccache';
        const configure = graph === 'controls' ? ['-S', 'tools/build/wow-controls', '-B', directory,
            '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DNTVDM_USE_CCACHE=ON'] : ['--preset', preset];
        const result = await invoke(configure, prefix + '-configure');
        if (result.exit) return result;
        cache = cacheText(directory);
        if (graph === 'wow32') {
            const producer = await invoke(['--build', '--preset', preset, '--target', 'wow32'], prefix + '-producer');
            if (producer.exit) return producer;
        }
    }
    // Run the configured generator directly. Ninja still checks every input
    // and reruns the pinned CMake on graph changes.
    const ninja = /^CMAKE_MAKE_PROGRAM:[^=]+=(.+)$/m.exec(cache)?.[1];
    assert(ninja && path.isAbsolute(ninja) && path.basename(ninja).toLowerCase() === 'ninja.exe');
    const jobs = env.CMAKE_BUILD_PARALLEL_LEVEL || '1';
    assert(/^[1-4]$/.test(jobs));
    return invoke(['-C', directory, '-j', jobs, ...(expectedFailures ? ['-k', '0'] : []), ...targets],
        prefix, ninja);
}
