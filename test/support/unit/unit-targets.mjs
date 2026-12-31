import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { readPe } from '../pe-image.mjs';
import assert from 'node:assert/strict';
import path from 'node:path';
import { hashBytes, hashFile, prepareBuildEnvironments, repo } from '../fixture-process.mjs';
import { buildProofKey, publishedProof, saveProof, fingerprint, toolIdentity, sourceInput } from '../proof.mjs';

import { buildUnitTargets, mergeFixtureProducers, unitProductRoot } from '../build-targets.mjs';

export const buildTestInputs = process.env.NTVDM_BUILD_TEST_INPUTS === '1';

// One native runner owns both catalogs. Bind graph text and digest to
// the same bytes. Recheck replacements at each lease and read the full
// graph again after all readers retire, even with unchanged metadata.
export function graphSession(identify, read) {
    const inputs = new Map();
    function view(file) {
        const stamp = JSON.stringify(identify(file));
        const prior = inputs.get(file);
        if (prior?.stamp === stamp) return prior;
        const bytes = read(file);
        const digest = hashBytes(bytes).toLowerCase();
        if (prior) assert.equal(digest, prior.digest, 'Changed build graph: ' + file);
        const entry = {source:bytes.toString('utf8'), digest, stamp};
        inputs.set(file, entry);
        return entry;
    }
    function finish() {
        for (const [file, {digest}] of inputs)
            assert.equal(hashBytes(read(file)).toLowerCase(), digest, 'Changed build graph: ' + file);
        inputs.clear();
    }
    return {view, finish};
}

const graphs = graphSession(toolIdentity, fs.readFileSync);
let rejected = {};

// Resolve the selected rules against the build's catalog. A consumer
// cannot execute an inspection, open a build input or repair a receipt.
export function layoutChecks(build, records, read) {
    const seen = new Map();
    return (owner, files, check) => {
        const id = JSON.stringify([owner, files]);
        if (build) {
            const rows = files.map(file => {
                if (!seen.has(file)) seen.set(file, read(file));
                return seen.get(file);
            });
            records[id] = {digests:rows.map(row => row.digest), result:check(...rows.map(row => row.source))};
        }
        const row = records[id];
        assert(row?.digests?.length === files.length, 'Missing build layout: ' + id);
        return row;
    };
}

export const layoutDomain = cpu => 'native-layout-' + cpu;

export function verifyLayouts(cpu, replay, ...catalogs) {
    const domain = layoutDomain(cpu);
    const proof = buildTestInputs ? {cpu, replay, records:{}, rejected} : publishedProof(domain);
    assert(proof.cpu === cpu && proof.replay === replay, 'Wrong native build selection: ' + cpu);
    rejected = proof.rejected;
    const inspect = layoutChecks(buildTestInputs, proof.records, file => {
        if (path.basename(file) === 'build.ninja') return graphs.view(file);
        const bytes = fs.readFileSync(file);
        return {digest:hashBytes(bytes), source:bytes.toString('utf8')};
    });
    for (const catalog of catalogs) catalog.layout(inspect);
    if (replay) shareCpuUnits(catalogs, inspect);
    if (buildTestInputs) {
        graphs.finish();
        const key = buildProofKey(domain, cpu, [
            import.meta.filename, 'test/support/unit/verify-host-object-fixtures.mjs',
            'test/support/unit/verify-native-contracts.mjs', 'test/support/unit/ccpu-execution.mjs',
            'test/lib-win32/crt-compat/verify_crt_compat.mjs'
        ]);
        saveProof(key, proof);
    }
}

export function generatedDigest(file) {
    assert(buildTestInputs, 'Build input requested during execution: ' + file);
    return path.basename(file) === 'build.ninja' ? graphs.view(file).digest.toUpperCase() : hashFile(file);
}

export function graphTool(cache, name, text = fs.readFileSync(path.join(cache, 'CMakeCache.txt'), 'utf8')) {
    const tool = new RegExp('^' + name + ':[^=]+=(.+)$', 'm').exec(text)?.[1];
    assert(tool && path.isAbsolute(tool), 'Missing ' + name + ' in ' + cache);
    return tool;
}

// Rejected objects have no depfiles. Their successful twins compile the same
// source and include tree, with only the failing ABI declaration switched off.
function rejectionInputs(cache, targets, view) {
    const files = new Set(['build.ninja', 'CMakeFiles/rules.ninja', 'CMakeCache.txt'].map(file => path.join(cache, file)));
    const units = new Set();
    for (const target of targets) {
        if (target.startsWith('modesw-')) {
            files.add(path.join(cache, 'generated', target.replace(/-negative$/, '.c')));
            files.add('src/mvdm-host/dpmi32/modesw.c');
        } else if (target === 'wow-user-capacity-overflow') {
            units.add('user_declarations');
            files.add('src/compat/xp-abi/wowuserp.h');
            files.add('src/compat/wow/handlers.c');
        } else if (target.startsWith('lib-win32-test-crt-compat-')) {
            units.add('lib-win32-test-crt-compat-object');
            units.add('lib-win32-test-crt-compat-provider');
        } else {
            assert(/^(ccpu|softpc)-[\w]+-negative$/.test(target), 'Unknown rejection input: ' + target);
            const stem = target.replace(/^softpc-/, 'object_contract_').replace(/-negative$/, '').replaceAll('-', '_');
            units.add('unit_obj_tests_' + stem + '_obj');
        }
    }
    const objects = [];
    const graph = sourceInput(path.join(cache, 'build.ninja'), view);
    for (const [, object, unit, source] of graph.matchAll(/^build (.+?\.obj): C_COMPILER__(.+?)_unscanned_\S+ (.+?\.c)(?: |$)/gm)) {
        const pch = object.endsWith('cmake_pch.c.obj') && units.has(unit.replace('_negative_obj', '_obj'));
        if (!pch && !units.has(unit)) continue;
        objects.push(object);
        const input = source.replaceAll('$:', ':').replaceAll('$ ', ' ');
        files.add(input);
        if (!pch) {
            const manifest = path.join(cache, unit + '.includes.json');
            const {Data} = JSON.parse(sourceInput(manifest, view).replace(/^\uFEFF/, ''));
            assert.equal(path.resolve(Data.Source).toLowerCase(), path.resolve(cache, input).toLowerCase(), manifest);
            assert(Array.isArray(Data.Includes) && Data.Includes.length, manifest);
            files.add(manifest);
            for (const header of Data.Includes) files.add(path.resolve(cache, header));
        }
        if (pch) files.add(path.join(cache, object.replace(/\.obj$/, '.pch')));
        if (unit.startsWith('lib-win32-')) files.add(path.join(cache, object));
    }
    if (units.size) {
        assert([...units].every(unit => objects.some(obj => obj.includes(unit + '.dir'))), 'Incomplete negative build dependencies');
        const deps = execFileSync(graphTool(cache, 'CMAKE_MAKE_PROGRAM'), ['-C', cache, '-t', 'deps', ...objects],
            {encoding: 'utf8', windowsHide: true, timeout: 30000});
        assert.equal([...deps.matchAll(/\(VALID\)$/gm)].length, objects.length, 'Stale negative build dependencies');
        for (const [, file] of deps.matchAll(/^    (.+)$/gm)) files.add(path.resolve(cache, file));
    }
    return [...files].sort();
}

// Bind the full search tree membership to detect shadowing, and hash the
// contents of all actual includes in the compiler receipts.
const compilerHashes = new Map();
function compilerHash(cache) {
    const text = fs.readFileSync(path.join(cache, 'CMakeCache.txt'), 'utf8');
    const tools = ['CMAKE_C_COMPILER', 'CMAKE_RC_COMPILER', 'CMAKE_LINKER', 'CMAKE_MAKE_PROGRAM',
        'CMAKE_COMMAND', 'NTVDM_CCACHE_EXECUTABLE'].map(key => graphTool(cache, key, text));
    const bin = path.dirname(tools[0]);
    const dlls = ['c1.dll', 'c2.dll', '1033/clui.dll', '1033/linkui.dll'].map(name => path.join(bin, name));
    const vc = path.resolve(bin, '../../..');
    const sdk = path.resolve(tools[1], '../../../..');
    const kit = path.basename(path.resolve(tools[1], '../..'));
    // Only the missing and duplicate CRT contracts reach the linker.
    const libraries = [
        ...['libcmt', 'msvcrt', 'libvcruntime', 'vcruntime'].map(name => path.join(vc, 'lib/x86', name + '.lib')),
        ...['ucrt/x86/libucrt.lib', 'ucrt/x86/ucrt.lib', 'um/x86/kernel32.lib'].map(name => path.join(sdk, 'Lib', kit, name))
    ];
    const key = JSON.stringify([...tools, ...dlls].map(toolIdentity));
    if (!compilerHashes.has(key)) {
        const includes = [path.join(vc, 'include'),
            ...['ucrt', 'shared', 'um'].map(name => path.join(sdk, 'Include', kit, name))];
        const roots = [
            'tools/build', 'test/support/build-targets.mjs', 'test/support/proof.mjs', import.meta.filename,
            'test/support/unit/verify-native-contracts.mjs', 'test/lib-win32/crt-compat/verify_crt_compat.mjs',
            'test/mvdm-host/dpmi32/verify_modesw_guards.mjs'];
        compilerHashes.set(key, fingerprint(roots, includes));
    }
    return [key, compilerHashes.get(key), libraries];
}

export function rejectionProof(cache, checks, build) {
    assert.equal(build, buildTestInputs);
    if (!build) {
        const result = rejected[cache];
        assert(result?.hash, 'Missing negative build proof: ' + cache);
        for (const check of checks) assert.deepEqual(result.checks.find(row => row.input === check.input), check);
        return;
    }
    const env = ['CL', '_CL_', 'LINK', '_LINK_', 'INCLUDE', 'LIB', 'LIBPATH', 'NTVDM_VSDEVCMD', 'VSLANG']
        .map(key => [key, process.env[key]]);
    const [tools, inputs, libraries] = compilerHash(cache);
    const compiler = [tools, inputs];
    const graph = path.join(cache, 'build.ninja');
    return () => {
        const view = new Map([[graph, graphs.view(graph)]]);
        const dependencies = rejectionInputs(cache, checks.map(check => check.input), view);
        // Ninja's validated dependencies cover the source closure of generated PCHs.
        const files = [], generated = [];
        for (const file of dependencies) (/\.pch$/i.test(file) ? generated : files).push(file);
        if (checks.some(row => row.input.startsWith('lib-win32-test-crt-compat-')))
            generated.push(...libraries);
        const digest = fingerprint(files, [], view);
        const hash = hashBytes(JSON.stringify([checks, env, compiler, generated.map(toolIdentity), digest]));
        rejected[cache] = {checks, hash};
    };
}

export async function buildUnitGroups(selections, output, receipts, workerReady) {
    const groups = new Map();
    for (const {architecture, graph, target} of selections) {
        const key = architecture + '-' + graph;
        if (!groups.has(key)) groups.set(key, {architecture, graph, targets: new Set()});
        groups.get(key).targets.add(target);
    }
    mergeFixtureProducers(groups);
    let started = performance.now();
    await prepareBuildEnvironments([...groups.values()].map(group => group.architecture));
    // The other CPU reads only the primary worker manifest and its x86 images.
    // Publish them as one dependency before unrelated frontend and WOW graphs.
    async function build(key, slots) {
        const {architecture, graph, targets, producers} = groups.get(key);
        const result = await buildUnitTargets(architecture, graph, [...targets], path.join(output, key + '-build'), false, slots, producers);
        receipts.push({architecture, graph, targets: [...targets], producers,
            elapsedMs: Math.round(performance.now() - started), ...result});
        assert.equal(result.exit, 0, 'Fixture build failed: ' + key);
        started = performance.now();
    }
    if (groups.has('x86-worker')) {
        await build('x86-worker');
        groups.delete('x86-worker');
    }
    const granted = workerReady?.();
    for (const key of groups.keys()) await build(key, granted?.());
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
export function workerCpuPlan(selected, manifest, primaryCpu, include486) {
    const images = new Map(manifest.trim().split(/\r?\n/).map(row => row.split('=')));
    const plan = {};
    // Both runners reconcile the exact registration order before returning.
    const profiles = selected.map(item => {
        if (!item.workerImage || item.architecture !== 'x86') return 'shared';
        const flag = images.get(item.workerImage + '.exe');
        assert(flag === '0' || flag === '1', 'Unclassified worker image: ' + item.workerImage);
        if (flag === '0') return 'shared';
        if (item.workerImage !== 'ccpu-spc486')
            (plan[item.suite ?? item.profile] ??= []).push(item.case);
        return primaryCpu;
    });
    if (include486 && primaryCpu === 'spc386') plan['ccpu-spc486'] = ['ccpu-spc486'];
    return {plan, profiles};
}

// Only reviewed x86 unit invocations with profile-independent inputs and
// assertions. New cases in an existing suite remain dual by default.
const shareable = new Set([
    'ccpu-bit-matrix:ccpu-bit-native-oracle:ccpu-bit-native-oracle',
    'ccpu-debug-context:ccpu-debug-match-test:ccpu-debug-match-test',
    'ccpu-neg64:ccpu-neg64:ccpu-neg64',
    'ccpu-neg64:ccpu-neg64:neg64-reject-wrong-oracle',
    'command-dos-units:cmd-svc-probe:cmd-svc-probe',
    'command-initialization:command-initialization-fixture:command-initialization-fixture',
    'command-keyboard-shadow:s45-cmdkeyb-shadow-fixture:s45-cmdkeyb-shadow-fixture',
    'cpu40-descriptor-domain:cpu40-descriptor-domain-fixture:cpu40-descriptor-domain-fixture',
    'debugger-segment-notice:debugger-segment-notice-test:debugger-segment-notice-test',
    'dpmi-swint-selected:dpmi-swint-selected:dpmi-swint-selected',
    'dpmi-swint-selected:dpmi-swint-selected:hardware-owner',
    'dpmi-swint-selected:dpmi-swint-selected:monitor-tib-layout',
    'dpmi-swint-selected:dpmi-swint-selected:pm-fault-failure',
    'dpmi-swint-selected:dpmi-swint-selected:pm-fault-vector14',
    'dpmi-swint-selected:dpmi-swint-selected:wow-signature-mode',
    'fm-service-unit:fm_service_fixture:fm_service_fixture',
    'host-thread-boundaries:softpc-delay-heartbeat:softpc-delay-heartbeat',
    'host-thread-boundaries:softpc-ica-lock:softpc-ica-lock',
    'netlib-packstr:netlib-packstr:result',
    'niddb-no-retry:niddb-no-retry:niddb-no-retry',
    'ntsrv-state-units:basesrv-reservation-test:basesrv-reservation-test',
    'ntsrv-state-units:dos-observation-fixture:dos-observation-fixture',
    'ntsrv-state-units:native-service-layout-test:native-service-layout-test',
    'oem-bounded-units:oemuni-pif-caller-fixture:pif-caller',
    'oem-bounded-units:oemuni-pif-caller-fixture:pif-caller-long',
    'oem-bounded-units:oemuni-pif-fault-fixture:oemuni-pif-fault-fixture',
    'oem-bounded-units:oemuni-pif-parser-fixture:oemuni-pif-parser-fixture',
    'oem-support-unit:oem-support-fixture:oem-support-fixture',
    'pit2-gate:pit2-gate:pit2-gate',
    'planar-painter:planar-object:normal',
    'rap-conversion-unit:rap-conversion-test:rap-conversion-test',
    'redirector-remote-name:remote-computer-name-test:remote-computer-name-test',
    'redirector-server-enum:server-enum-test:server-enum-test',
    'rtl-native-x86:rtl-x86-fixture:rtl-x86-fixture',
    'run16-broker-bootstrap:run16-broker-bootstrap-test:run16-broker-bootstrap-test',
    'softpc-provider-boundaries:keycode-object-contract:keycode-boundary',
    'softpc-provider-units:gfi-object-contract:gfi-object-contract',
    'softpc-provider-units:ios-object-contract:ios-object-contract',
    'softpc-provider-units:keycode-object-contract:keycode-object-contract',
    'softpc-provider-units:niddb-object-contract:niddb-object-contract',
    'softpc-provider-units:nls-object-contract:nls-object-contract',
    'softpc-provider-units:qevnt-object-contract:qevnt-object-contract',
    'softpc-provider-units:umb-object-contract:umb-object-contract',
    'softpc-provider-units:vdd-object-contract:vdd-object-contract',
    'softpc-text-video:softpc-text-video-test:softpc-text-video-test',
    'sound-midi:sound-midi:sound-midi',
    'vdm-environment-projection:environment-projection-fixture:environment-projection-fixture',
    'video7-packed-painter:video7-packed-painter:video7-packed-painter',
    'x87-layout-unit:x87-layout-fixture:x87-layout-fixture',
    'xms-allocation:xms-allocation-fixture:xms-allocation-fixture',
    'xms-move:xms-move-fixture:xms-move-fixture'
]);

// Compare the linked programs after both Ninja builds. Only the PE linker
// timestamp and the debug directory's copy of it can differ.
export function comparableWorker(bytes) {
    const pe = readPe(Buffer.from(bytes));
    assert(pe.pe32 && pe.machine === 0x14c);
    const stamp = bytes.readUInt32LE(0x3c) + 8;
    const {rva, size} = pe.directory(6);
    if (size !== 28) return bytes;
    const debug = pe.locate(rva, size).offset + 4;
    if (bytes.readUInt32LE(stamp) !== bytes.readUInt32LE(debug)) return bytes;
    pe.bytes.writeUInt32LE(0, stamp);
    pe.bytes.writeUInt32LE(0, debug);
    return pe.bytes;
}

function shareCpuUnits(catalogs, inspect) {
    const same = new Map();
    function shared(row) {
        const {workerImage, architecture} = row;
        if (architecture !== 'x86' || !shareable.has([row.suite ?? row.profile, workerImage, row.case].join(':')))
            return false;
        const image = row.workerModule ? 'ctest-' + workerImage + '.dll' : workerImage + '.exe';
        if (!same.has(image)) {
            const read = cpu => comparableWorker(fs.readFileSync(path.join(repo,
                unitProductRoot('x86', cpu), 'worker', image)));
            const {result} = inspect(['cpu-pair', image], [], () => read('spc386').equals(read('spc486')));
            assert.equal(typeof result, 'boolean', 'Incomplete CPU comparison: ' + image);
            same.set(image, result);
        }
        return same.get(image);
    }
    for (const {timings} of catalogs) timings.shared = timings.selectedCases.filter(shared);
}
