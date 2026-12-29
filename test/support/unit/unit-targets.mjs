import fs from 'node:fs';
import { readPe } from '../pe-image.mjs';
import assert from 'node:assert/strict';
import path from 'node:path';
import { prepareBuildEnvironments, repo } from '../fixture-process.mjs';

import { buildUnitTargets, mergeFixtureProducers, unitProductRoot } from '../build-targets.mjs';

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

export function shareCpuUnits(catalogs) {
    const same = new Map();
    function shared(row) {
        const {workerImage, architecture} = row;
        if (architecture !== 'x86' || !shareable.has([row.suite ?? row.profile, workerImage, row.case].join(':')))
            return false;
        if (!same.has(workerImage)) {
            const read = cpu => comparableWorker(fs.readFileSync(path.join(repo,
                unitProductRoot('x86', cpu), 'worker', workerImage + '.exe')));
            same.set(workerImage, read('spc386').equals(read('spc486')));
        }
        return same.get(workerImage);
    }
    for (const {timings} of catalogs) timings.shared = timings.selectedCases.filter(shared);
}
