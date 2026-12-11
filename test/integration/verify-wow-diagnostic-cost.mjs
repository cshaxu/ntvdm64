import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, buildOwnedPath, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { readObservationCsv, recordInputs } from './observation/performance-evidence.mjs';

const [kind, ...arguments_] = process.argv.slice(2);
const profiles = {
    page: { source: 'mvdm_softpc_wow_page_domain.c', image: 'ntvdm.exe', symbol: '_T447ProfileData', build: 'worker',
        nativeInputs: ['wow_page_cost_instrument.h', 'wow_page_cost_data.h', 'wow_page_cost_probe.h'] },
    graph: { source: 'wow_user_object_bindings.c', image: 'WOW32.DLL', symbol: '_T447ProfileData', build: 'wow32',
        nativeInputs: ['wow_graph_cost_instrument.h', 'wow_graph_cost_fixture.c', 'wow_page_cost_data.h', 'wow_page_cost_probe.h',
            'wow_native_pc_sample.c'] },
    callback: { source: 'wow_window_words_binding.c', image: 'WOW32.DLL', symbol: '_T447CallbackCosts', build: 'wow32',
        nativeInputs: ['wow_callback_cost_fixture.c', 'wow_callback_cost_data.h', 'wow_callback_cost_instrument.h',
            'wow_callback_cost_dispatch.h', 'wow_callback_cost_probe.h', 'wow_observer_cost.h'] }
};
assert(Object.hasOwn(profiles, kind), 'Expected page, graph, or callback');
const profile = profiles[kind];
const page = kind === 'page';
const graph = kind === 'graph';
const callback = kind === 'callback';
const buildOnly = arguments_.some(arg => /^--?build-?only$/i.test(arg));
assert(!callback || !buildOnly, 'Callback comparison requires a real workload');
const cache = path.join(repo, 'build/.ninja/msvc-x86-release');
const release = path.join(repo, 'assets/release');
const { BuildRoot, Observer, WorkerBuildRoot = path.join(cache, 'worker'), ProviderBuildRoot = path.join(cache, 'wow32'),
    CompilerDriver = path.join(ProviderBuildRoot, 'msvc-x86.cmd'), ImageRoot = release, InstalledPackageRoot = 'O:/winnt' } =
    fixtureOptions(['BuildRoot', 'Observer'], ['WorkerBuildRoot', 'ProviderBuildRoot', 'CompilerDriver', 'ImageRoot', 'InstalledPackageRoot'],
        arguments_.filter(arg => !/^--?build-?only$/i.test(arg)));
const here = path.dirname(fileURLToPath(import.meta.url));
const observer = fs.realpathSync(Observer);
const compiler = fs.realpathSync(CompilerDriver);
const worker = fs.realpathSync(WorkerBuildRoot);
const provider = fs.realpathSync(ProviderBuildRoot);
const images = fs.realpathSync(ImageRoot);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const at = name => path.join(out, name);
const obs = name => path.join(repo, 'test/integration/observation', name);
const fixtureRoot = path.join(repo, 'build/.ninja/fixtures-x86');
const latency = path.join(here, 'verify-wow-mine-latency.mjs');
const target = path.join(page ? worker : provider, 'diagnostics', kind + '-cost');
const diagnostic = [];
const baseline = [];
const inputs = [fileURLToPath(import.meta.url), observer, compiler, latency,
    path.join(repo, 'src/compat', profile.source), path.join(repo, 'assets/winnt.zip'),
    path.join(repo, 'tools/build', profile.build, kind + '-cost.cmake'), path.join(worker, 'ntvdm.exe'),
    path.join(worker, 'ntvdm.exe.map'), path.join(worker, 'ntvdm.lib'), path.join(provider, 'wow32.dll'),
    path.join(provider, 'wow32.dll.map'),
    ...['wow_mine_latency_probe.c', 'wow_mine_gameplay_probe.c', ...profile.nativeInputs].map(obs)];

try {
    if (images.toLowerCase() !== release.toLowerCase()) {
        assert(callback && buildOwnedPath(images).toLowerCase() === images.toLowerCase(), 'Only coherent build-owned callback images are allowed');
    }
    const published = manifest(release);
    const selected = images === release ? published : manifest(images);
    assert.deepEqual(selected.map(row => row.Name.toLowerCase()).sort(), published.map(row => row.Name.toLowerCase()).sort(),
        'Component sets differ from the current release');
    inputs.push(path.join(release, 'release-manifest.json'), path.join(images, 'release-manifest.json'));
    for (const [name, dir] of [['ntvdm.exe', worker], ['wow32.dll', provider]]) {
        const expected = selected.find(row => row.Name.toLowerCase() === name);
        assert(expected && hashFile(path.join(dir, name)) === expected.InputSha256.toUpperCase(),
            'Selected binary and MAP do not match the sealed build input: ' + name);
    }
    for (const row of published) checkImage(release, row);
    if (callback) for (const row of selected) checkImage(images, row);
    if (graph || callback) {
        const installed = path.join(fs.realpathSync(InstalledPackageRoot), 'system32');
        for (const row of published) checkImage(installed, row);
    }
    const libraryRoot = page ? worker : provider;
    baseline.push(path.join(libraryRoot, 'build.ninja'));
    inputs.push(...fs.readdirSync(libraryRoot).filter(file => /\.lib$/i.test(file)).map(file => path.join(libraryRoot, file)));
    if (!page) inputs.push(path.join(provider, 'wow32-x86.def'), path.join(repo, 'tools/build/wow32/CMakeLists.txt'));
    if (callback) baseline.push(path.join(provider, 'CMakeCache.txt'));
    if (callback) inputs.push(obs('verify-native-contracts.mjs'), obs('summarize-wow-callback-cost.mjs'),
        obs('performance-evidence.mjs'), path.join(repo, 'test/support/wow-callback-correlation.mjs'),
        path.join(repo, 'test/support/wow-callback-correlation.test.mjs'));
    recordInputs(at('inputs.csv'), [...new Set(inputs)]);

    await build('build', ['x86', 'wow-' + kind + '-cost', libraryRoot], 300000);
    if (page) collectPage();
    else await collectProvider();
    const rva = mapRva();
    const metadata = page ? { rva, symbol: profile.symbol, originalBodiesChanged: false, productionOutputsChanged: false,
        durations: 'Inclusive nested counters', observer: 'Read-only stable sequence snapshots' }
        : graph ? { rva, kinds: ['capture', 'normalize', 'project', 'refresh', 'commit', 'unused'],
            inclusive: true, sourceReversal: true, productionChanged: false }
            : { symbol: profile.symbol, version: 2, rva, capacity: 64, callbacksPerRun: 30, flagPairs: 12, revealPairs: 3,
                originalStatementsChanged: false, phaseMarkersReversible: true, productionOutputsChanged: false,
                limits: 'Inclusive callback wall time with one QPC tick ordering uncertainty' };
    writeJson(at('diagnostic.json'), metadata);
    recordInputs(at('diagnostic-inputs.csv'), [...diagnostic, latency]);
    if (baseline.length) recordInputs(at('object-inputs.csv'), [...new Set(baseline)]);

    if (graph) {
        await build('unit-build', ['x86', 'wow-graph-cost-unit'], 180000);
        await owned('unit', path.join(fixtureRoot, 'wow-graph-cost-unit.exe'), [], 30000);
    }
    if (callback) {
        await node('unit', obs('verify-native-contracts.mjs'), ['--suite', 'wow-callback-cost-unit', '--output-root', at('unit')], 180000);
        await node('parser', path.join(repo, 'test/support/wow-callback-correlation.test.mjs'), [], 30000);
    }

    if (!buildOnly) {
        await prepare('prepare-baseline', 'media');
        await measure('baseline', 'media', callback ? ['--observer-cost', '--callback-workload'] : []);
        await prepare('prepare-measurement', 'instrumented', at(profile.image));
        if (page) await node('ems', path.join(here, 'verify-cpu-guest-programs.mjs'), [
            '--workload', 'Mapping', '--package-root', at('instrumented/WINNT'),
            '--observer', observer, '--build-root', at('ems')
        ], 180000);
        const value = rva.toString(16).toUpperCase();
        const flags = callback ? ['--observer-cost', '--callback-cost-rva', value] : ['--page-cost-rva', value];
        if (graph) flags.push('--graph-cost');
        await measure('measurement', 'instrumented', flags);
        if (callback) await node('summary', obs('summarize-wow-callback-cost.mjs'), ['--build-root', out], 60000);
    }

    for (const file of ['inputs.csv', 'diagnostic-inputs.csv', ...(baseline.length ? ['object-inputs.csv'] : [])]) {
        for (const row of readObservationCsv(at(file))) {
            assert.equal(hashFile(row.Path), row.Hash, 'Frozen diagnostic input changed: ' + row.Path);
        }
    }
    const result = buildOnly ? { nativeBuildPassed: true, guestRuntimeExecuted: false, productionChanged: false, published: false, rva }
        : { namedGroupPassed: true, productionChanged: false, published: false, interpretationPending: true,
            ...(callback ? { sourceStatementsUnchanged: true, phaseMarkersReversible: true, guestChanged: false, callbackPairs: 45 } : {}) };
    writeJson(at('result.json'), result);
    fs.writeFileSync(at('exit.txt'), '0\n');
    console.log('PASS WOW ' + kind + ' cost ' + (buildOnly ? 'build controls' : 'diagnostic workload'));
} catch (error) {
    fs.writeFileSync(at('failure.txt'), error.stack + '\n');
    fs.writeFileSync(at('exit.txt'), '1\n');
    throw error;
}

function manifest(root) {
    const rows = JSON.parse(fs.readFileSync(path.join(root, 'release-manifest.json'), 'utf8').replace(/^\uFEFF/, ''));
    assert(rows.length && new Set(rows.map(row => row.Name.toLowerCase())).size === rows.length,
        'Coherent manifest required: ' + root);
    return rows;
}

function checkImage(directory, row) {
    assert.equal(path.basename(row.Name), row.Name, 'Expected a manifest image name');
    const file = path.join(directory, row.Name);
    assert.equal(hashFile(file), row.Sha256.toUpperCase(), 'Manifest image mismatch: ' + file);
    inputs.push(file);
}

function lines(file) {
    return fs.readFileSync(file, 'utf8').split(/\r?\n/).filter(Boolean);
}

function copied(name, from = path.join(target, name)) {
    const file = at(name);
    fs.copyFileSync(from, file, fs.constants.COPYFILE_EXCL);
    diagnostic.push(file);
    return file;
}

function collectPage() {
    for (const name of ['page-domain-profile.c', 'page-domain-profile.obj', 'ntvdm.exe', 'ntvdm.exe.map',
        'ntvdm.lib', 'members.txt', 'inputs.txt']) copied(name);
    const members = lines(at('members.txt'));
    assert(!members.includes('obj/compat/mvdm_softpc_wow_page_domain.obj') &&
        members.filter(name => name === 'diagnostics/page-cost/page-domain-profile.obj').length === 1,
        'Page diagnostic member substitution mismatch');
    baseline.push(...lines(at('inputs.txt')).filter(name => /\.(obj|res)$/i.test(name)).map(name => path.resolve(worker, name)));
    baseline.push(path.join(worker, 'generated/ntvdm-wow32-provider.def'), path.join(worker, 'obj/dpmi/dpmiint.obj'),
        path.join(repo, 'tools/build/native/verify-vdm-tib.cmake'));
}

async function collectProvider() {
    for (const name of [kind + '-profile.c', 'WOW32.DLL', 'WOW32.DLL.map']) copied(name);
    if (graph) copied('wow_page_cost_probe.h');
    const object = fs.readFileSync(path.join(target, kind + '-object.txt'), 'utf8').trim();
    copied(kind + '-profile.obj', object);
    const members = lines(path.join(target, 'objects.txt'));
    assert(!members.some(name => name.includes('obj_compat_' + profile.source.replace('.c', '_obj'))) &&
        members.filter(name => name === object).length === 1, 'Provider diagnostic object substitution mismatch');
    baseline.push(...members.filter(name => name !== object).map(name => path.resolve(provider, name)));
    if (!graph) return;
    await owned('dependencies', 'ninja.exe',
        ['-C', provider, '-t', 'deps', path.relative(provider, object).replaceAll('\\', '/')], 30000);
    fs.copyFileSync(at('dependencies.stdout.txt'), at('original-deps.txt'));
    for (const line of lines(at('original-deps.txt'))) {
        const file = /^\s+([a-z]:[/\\].*)$/i.exec(line)?.[1];
        if (file && fs.existsSync(file)) baseline.push(file);
    }
}

function mapRva() {
    const map = fs.readFileSync(at(profile.image + '.map'), 'utf8');
    const excluded = page ? 'softpc-bindings:mvdm_softpc_wow_page_domain.obj' : profile.source.replace('.c', '.obj');
    assert(!map.toLowerCase().includes(excluded.toLowerCase()), 'Original object linked alongside diagnostic');
    const image = /Preferred load address is ([0-9a-f]+)/i.exec(map)?.[1];
    const addresses = [...map.matchAll(new RegExp('^\\s+[0-9a-f]{4}:[0-9a-f]{8}\\s+' + profile.symbol +
        '\\s+([0-9a-f]{8})\\s', 'gim'))];
    assert(image && addresses.length === 1, 'Expected one diagnostic data symbol');
    const rva = parseInt(addresses[0][1], 16) - parseInt(image, 16);
    assert(rva > 0 && rva <= 0xffffffff, 'Invalid diagnostic data RVA');
    return rva;
}

async function prepare(name, folder, replacement) {
    const args = [at(folder), images, worker, provider, ...(replacement ? [replacement] : [])];
    await owned(name, process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c',
        cmdLine(path.join(repo, 'test/integration/setup/prepare-wow-diagnostic.cmd'), args)], 120000, true);
}

async function measure(name, folder, flags) {
    const pkg = at(folder + '/WINNT');
    await node(name, latency, ['--package-root', pkg, '--observer', observer, '--compiler-driver', compiler,
        '--build-root', at(name), '--worker-map', path.join(pkg, 'system32/ntvdm.exe.map'),
        '--wow-map', path.join(pkg, 'system32/WOW32.DLL.map'), ...flags], page ? 300000 : 360000);
}

function node(name, script, args, timeout) {
    return owned(name, process.execPath, [script, ...args], timeout);
}

async function build(name, args, timeout) {
    const result = await buildFixture(args, { stdout: at(name + '.stdout.txt'), stderr: at(name + '.stderr.txt'), timeout });
    writeJson(at(name + '.process.json'), { args, ...result });
    status(name, result.exit);
}

async function owned(name, image, args, timeout, windowsVerbatimArguments = false) {
    const result = await runOwned(image, args, { cwd: repo, stdout: at(name + '.stdout.txt'),
        stderr: at(name + '.stderr.txt'), timeout, windowsVerbatimArguments,
        onSpawn: pid => writeJson(at(name + '.process.json'), { pid, start: new Date().toISOString(), image, args, deadlineSeconds: timeout / 1000 })
    });
    status(name, result.exit);
}

function status(name, exit) {
    fs.writeFileSync(at(name + '.exit.txt'), String(exit) + '\n');
    assert.equal(exit, 0, 'Diagnostic step failed: ' + name);
}
