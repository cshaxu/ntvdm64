import { inputProofKey, loadProof, saveProof } from './proof.mjs';
import { runModuleBatch } from './module-batch.mjs';
import { checkedPath } from '../output-path.mjs';
import { serviceScenarioGroups, serviceFixtureCases } from './ntsrv-cases.mjs';
import { fixtureSelected, hostFixture, planCases, runCaseLanes } from './case-plan.mjs';
import { includesOwner, unitLayer, unitPriority } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { scratchDirectory, shortScratch, buildFixture, fixtureOptions, freshEvidence, hashBytes, hashFile, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers, verifiedGuestArchiveMember } from '../guest-archive.mjs';
import { CoffObject } from '../ccpu-link-image.mjs';
import { buildTestInputs, buildUnitGroups, verifyCpuCompileProfile } from './unit-targets.mjs';
import { unitCpuProfile, unitProductRoot } from '../build-targets.mjs';
import { assertWowMessageWitness, wowMessageSources } from '../wow-message-witness.mjs';

const worker = unitProductRoot('x86') + '/worker';
const spc486 = unitCpuProfile() === 'spc486';
const host = 'src/mvdm-host/softpc.new/host/src/';
const runner = fileURLToPath(import.meta.url);
const one = (image, markers = [], extra = {}) => ({ image, markers, ...extra });
const mapOwner = (symbol, owner) => new RegExp('_' + symbol + '\\s+[^\\r\\n]*\\b' + owner.replace('.', '\\.') + '\\s*$', 'm');
const range = (first, last) => Array.from({ length: last - first + 1 }, (_, index) => first + index);
const bindings = [
    ['base-resource', 'resources', 'service', 'test/compat/server/resource_test.c',
        'src/compat/server/server_resources.c', 'src/compat/server/base_resource_scope_interface.h',
        'BASE_RESOURCE errors=0 duplicates=1 closes=1'],
    ['base-classifier-path', 'capture', 'launcher', 'test/compat/base/classifier_path_test.c',
        'src/compat/base/launch_check.c', 'src/compat/base/base_client_interface.h',
        /CLASSIFIER_PATH failures=0 cases=3/],
    ['base-vdm-config', 'config-command', 'service', 'test/compat/server/vdm_config_test.c',
        'src/compat/server/server_config.c', 'src/compat/base/base_config_interface.h',
        'BASE_VDM_CONFIG failures=0']
];
const bindingProfiles = Object.fromEntries(bindings.map(([name, object, role, source, provider, contract, marker]) => [name, {
    productGraph: {x86: 'worker'}, binding: path.basename(provider, '.c'),
    unitComponent: 'compat', arches: ['x86', 'x64'], cases: [one(name, [marker])], before: arch => [
        ...(arch === 'x64' ? ['build/.ninja/msvc-x64-release/' + role + '/obj/base-srv-bindings/' + object + '.obj'] : []),
        source, provider, contract
    ]
}]));
// The maintained fixture asserts correct decoding through the guest page tables.
const mappedCodeMarkers = Object.fromEntries([
    [[93, 94, 96, 97, 99, 100], 'handled=1 eip=00001002'],
    [[95, 98, 101], 'handled=1 eip=00001001'],
    [[104, 105], 'handled=0 eip=00001000'],
    [[106], 'handled=0 eip=00000fff']
].flatMap(([cases, marker]) => cases.map(number => [number, ['DPMI_REMAPPED_CODE ' + marker]])));
// Both architectures read the same immutable image and suffix set.
// These archive bytes never enter the classifier. Establish their format
// once at input preparation and bind the result to the exact compressed inputs.
const archives = ['assets/WINNT.zip', 'assets/DOS.zip', 'assets/WIN31.zip', 'tools/build/guest-media.json'];
function verifyClassifierMedia() {
    const members = ['WINNT/SYSTEM32/MEM.EXE', 'WINNT/SYSTEM32/COMMAND.COM', 'DOS/EDIT.COM', 'WIN31/WRITE.EXE'];
    const key = inputProofKey('classifier-media', members, [...archives, import.meta.filename,
        'test/support/guest-archive.mjs', 'test/support/test-media.mjs', 'test/support/fixture-process.mjs']);
    if (!buildTestInputs) {
        assert.deepEqual(loadProof(key), members, 'Rebuild classifier media inputs');
        return;
    }
    for (const member of members) {
        const {bytes} = verifiedGuestArchiveMember(member);
        assert(bytes.length > 64);
        const ne = bytes.readUInt16LE(0) === 0x5a4d && bytes.readUInt32LE(60) <= bytes.length - 2 &&
            bytes.readUInt16LE(bytes.readUInt32LE(60)) === 0x454e;
        assert.equal(ne, member.endsWith('/WRITE.EXE'));
    }
    saveProof(key, members);
}
function scenarios(items) {
    const modes = [...new Set(items.flatMap(item => item.args()))];
    return {
        ...items[0],
        args: () => modes.length === 1 ? modes : ['--batch', ...modes],
        measurements(output) {
            const rows = [...output.matchAll(/^scenario=--(\S+) ms=(\d+)\r?$/gm)];
            assert.equal(rows.length, items.length);
            let start = 0;
            return items.map(({name, markers}, i) => {
                assert.equal(rows[i][1], name);
                const section = output.slice(start, rows[i].index);
                for (const marker of markers) {
                    if (typeof marker === 'string') assert(section.includes(marker), name);
                    else assert.match(section, marker, name);
                }
                start = rows[i].index + rows[i][0].length;
                return {case: name, elapsedMs: Number(rows[i][2])};
            });
        }
    };
}

const profiles = {
    // Issue the real RPC deadline probes while the other slots have work.
    'common-rpc-interface-query': {
        unitComponent: 'common',
        worker: true, target: 'common-rpc-interface-query-test.exe', timeout: 30000,
        cases: [one('common-rpc-interface-query-test', [/RPC-INTERFACE-QUERY checks=\d+ failures=0 allocations=0/], {
            source: 'test/common/rpc/interface_query_test.c'
        })]
    },
    // Start the real shutdown grace period before the short suites.
    'worker-shutdown': {
        worker: true, unitComponent: 'ntvdm-exe', target: 'worker-shutdown-test.exe',
        cases: [one('worker-shutdown-test', [/PASS worker shutdown: \d+ assertions, 0 failures/],
            { source: 'test/ntvdm-exe/win32/worker_shutdown_test.c' })],
        after: ['src/ntvdm-exe/win32/worker_lifecycle.c']
    },
    ...bindingProfiles,
    'wow-message-transaction': {
        unitComponent: 'mvdm-host', target: 'wow-message-transaction-contract', freezeAfterBuild: true,
        before: () => wowMessageSources,
        after: [
            'test/support/wow-message-witness.mjs', 'test/mvdm-host/wow32/message_construction_fixture.c',
            'tools/build/fixtures/wow-construction.cmake', 'tools/build/SourceProjection.cmake',
            ...['exact_body', 'types', 'map_types', 'messages', 'lifetime', 'dialog', 'marker'].map(name =>
                'build/.ninja/fixtures-x86/message-transaction/message_construction_' + name + '.h')
        ],
        cases: [one('wow-message-transaction-contract', [], {
            source: 'test/mvdm-host/wow32/message_construction_fixture.c',
            check: assertWowMessageWitness
        })]
    },
    'mouse-callback-reentry': {
        unitComponent: 'mvdm-host',
        after: [
            'src/mvdm-host/softpc.new/base/keymouse/mouse_io.c',
            'src/mvdm-host/softpc.new/host/src/nt_mouse.c',
            'test/mvdm-host/softpc-new/host/src/mouse_consume_reentry.c'
        ],
        artifacts: ['mouse-callback-enter.inc', 'mouse-callback-return.inc', 'mouse-consume.inc',
            'bop-adjust.inc', 'bop-block.inc', 'bop-jump.inc'],
        cases: [one('mouse-callback-reentry', [
            'PASS: BIOS block move and far jump preserve exact continuation IP',
            'PASS: original callback bodies preserve independent nested guest frames',
            'PASS: suspended callbacks retain input; original resume schedules once; both input routes preserved'
        ], { source: 'test/mvdm-host/softpc-new/base/keymouse/mouse_callback_reentry.c' })]
    },
    'timer-service-order': {
        unitComponent: 'mvdm-host', arches: ['x86', 'x64'],
        after: ['src/mvdm-host/softpc.new/host/src/nt_timer.c'],
        cases: [one('timer-service-order', ['TIMER_SERVICE_ORDER cases=6 original_body=1 same_thread=1'], {
            source: 'test/mvdm-host/softpc-new/host/src/timer_service_order_test.c'
        })]
    },
    'input-milestone-test': {
        unitComponent: 'test-support', arches: ['x86', 'x64'],
        after: ['test/support/input_milestone.h', 'test/support/window_frame_observation.h'],
        cases: [one('input-milestone-test', ['PASS fresh echo, partial input, stale prompt, cursor/tail and Window PID negatives'],
            { source: 'test/support/input_milestone_test.c' })]
    },
    'console-snapshot-test': {
        unitComponent: 'test-support', arches: ['x86', 'x64'], after: ['test/support/console_snapshot.h'],
        cases: [one('console-snapshot-test', ['PASS console snapshot: nine stable, retry, failed and invalid geometry cases'],
            { source: 'test/support/console_snapshot_test.c' })]
    },
    'thread-join-units': {
        arches: ['x86', 'x64'],
        after: ['test/support/thread_join_fixture.h', 'src/ntvwm-exe/main.c',
            'src/ntvwm-exe/console_state.c', 'src/ntvwm-exe/execution.c',
            'src/worker-base/input_watch.c', 'src/compat/console/publication.c'],
        cases: [
            one('native-join', ['NATIVE-JOIN-PASS signal-failure wait-failure readiness thread-exit drain ownership membership'],
                { unitComponent: 'ntvwm-exe', source: 'test/ntvwm-exe/native_join_test.c' }),
            one('worker-base-input-watch-join', ['PASS input-watch join ownership'],
                { unitComponent: 'worker-base', source: 'test/worker-base/input_watch_join_test.c' }),
            one('publication-join', ['PASS publication join ownership'],
                { unitComponent: 'compat', source: 'test/compat/console/publication_join_test.c' })
        ]
    },
    'ntvwm-carrier-order': {
        arches: ['x86', 'x64'], unitComponent: 'ntvwm-exe', after: ['src/ntvwm-exe/main.c'],
        cases: [one('ntvwm-carrier-order', ['PASS 8 final-I/O/hide/release/error cases'],
            { source: 'test/ntvwm-exe/ntvwm_carrier_order_test.c' })]
    },
    'ntvwm-close-events': {
        worker: true, target: 'ntvwm-close-events-test.exe', unitComponent: 'ntvwm-exe',
        after: ['src/ntvwm-exe/console_state.c'],
        cases: [one('ntvwm-close-events-test', ['NTVWM-CLOSE-EVENTS PASS cases=11'],
            { source: 'test/ntvwm-exe/ntvwm_close_events_test.c' })]
    },
    'worker-lifecycle': {
        executions(cases) {
            // Only an observable process exit ends a run of returning scenarios.
            const jobs = [];
            let group = [];
            for (const item of cases) {
                if (!item.exit) group.push(item);
                else {
                    if (group.length) jobs.push(scenarios(group));
                    group = [];
                    jobs.push(item);
                }
            }
            if (group.length) jobs.push(scenarios(group));
            return jobs;
        },
        independentProcesses: true,
        worker: true, target: 'worker-lifecycle-test.exe', unitComponent: 'ntvdm-exe',
        after: ['src/ntvdm-exe/win32/worker_lifecycle.c', 'test/support/worker_lifecycle_fixture.h'],
        cases: [
            ['input-terminal', 0, 'PASS input failure remains ordinary until authenticated service death'],
            ['console-exit-request', 0, 'PASS Console-group request is synchronous'],
            ['command-start-control', 0, 'PASS synchronous COMMAND callbacks stay on each caller thread'],
            ['wow-start-control', 0, 'PASS same-thread WOW callbacks'],
            ['natural-wow', 0, 'PASS whole-WOW authorization'],
            ['natural-wow-loss', 0, 'PASS whole-WOW authorization'],
            ['natural-console-ready', 73, 'PASS authenticated root death dispatches original-shape close callback'],
            ...['natural-exit', 'natural-loss', 'natural-console'].map(name =>
                [name, 0, 'PASS natural pre-cleanup permission waits for instruction/loss']),
            ['lifecycle-console', 73, 'PASS independent lifecycle reception without character resources'],
            ['lifecycle-wow', 74, 'PASS independent lifecycle reception without character resources'],
            ['lifecycle-loss', 74, 'PASS service loss reaches original worker cleanup entry'],
            ['lifecycle-pending', 73, 'PASS independent lifecycle reception without character resources']
        ].map(([name, exit, marker]) => one('worker-lifecycle-test', [marker], {
            name, exit, args: () => ['--' + name], source: 'test/ntvdm-exe/win32/worker_lifecycle_test.c'
        }))
    },
    'console-input-batch': {
        unitComponent: 'compat',
        cases: [one('console-input-batch', ['PASS registration', 'BATCH-PRESSURE', 'BATCH-MOUSE',
            'BATCH-RELATIVE', 'BATCH-SCANLESS-TEXT', 'BATCH-KEY expansion', 'BATCH-KEY identical'],
            {source: 'test/compat/console/console_input_batch_test.c'})]
    },
    'console-graphics-publication': {
        arches: ['x86', 'x64'], unitComponent: 'compat',
        cases: [one('console-graphics-publication', ['PASS graphics source: host flush publishes a valid unselected software-VGA DIB'],
            { source: 'test/compat/console/graphics_publication_test.c' })]
    },
    'console-text-producer': {
        worker: true, target: 'console-text-producer-test.exe', unitComponent: 'compat',
        cases: [one('console-text-producer-test', ['PASS production text packer'],
            { source: 'test/compat/console/text_producer_test.c' })]
    },
    ...Object.fromEntries([
        ['font', 'mvdm-host', 'test/mvdm-host/softpc-new/host/src/presentation_font.c.in',
            host + 'nt_fulsc.c', 'PASS font restoration and same-height downloaded glyph preservation',
            /failed line \d+: mvdm_host_host_test_cell_height==heights\[i\] && mvdm_host_host_test_font_height==heights\[i\]/],
        ['stream', 'mvdm-host', 'test/mvdm-host/softpc-new/host/src/presentation_stream.c.in',
            [host + 'nt_fulsc.c', host + 'nt_det.c', host + 'nt_graph.c', 'src/mvdm-host/softpc.new/base/video/video.c'],
            'PASS stream exit enables windowed updates before route selection',
            /failed line \d+: mvdm_host_host_test_enables == 1 && mvdm_host_host_test_enabled_windowed && !ConsoleNoUpdates/],
        ['startup', 'ntvdm-exe', 'test/ntvdm-exe/softpc/presentation_startup.c.in',
            'src/ntvdm-exe/softpc/mvdm_standalone_worker.c', 'PASS BIOS text on attach and unchanged state on startup failure',
            /failed line \d+: !StreamIoSwitchOn/]
    ].map(([kind, unitComponent, source, owner, pass, control]) => ['presentation-contract-' + kind, {
        unitComponent, after: [owner].flat(), cases: [
            one('presentation-' + kind + '-fixed', [pass], { source }),
            one('presentation-' + kind + '-regression-control', [control], { source, exit: 1 })
        ]
    }])),
    'standalone-cleanup': {
        unitComponent: 'ntvdm-exe', arches: ['x86', 'x64'],
        cases: [one('standalone-cleanup', ['STANDALONE-CLEANUP-PASS unbind-rejection dispose-rejection partial-start retry'],
            { source: 'test/ntvdm-exe/softpc/standalone_cleanup_test.c' })],
        after: ['src/ntvdm-exe/softpc/mvdm_standalone_worker.c']
    },
    'v7-pointer-binding': {
        unitComponent: 'ntvdm-exe', worker: true, target: 'v7-pointer-binding-test.exe',
        cases: [one('v7-pointer-binding-test', ['PASS original V7 pointer ABI, plane boundary and callback binding'],
            { source: 'test/ntvdm-exe/softpc/v7_pointer_binding_test.c' })]
    },
    'package-layout-fixture': {
        arches: ['x86', 'x64'], unitComponent: 'ntvdm-exe',
        cases: [one('package-layout-fixture', [], { source: 'test/ntvdm-exe/package_layout_fixture.c' })]
    },
    'ntvdm-vm-frontend': {
        worker: true, target: 'ntvdm-vm-frontend-test.exe', unitComponent: 'ntvdm-exe',
        cases: [one('ntvdm-vm-frontend-test', [/PASS [1-9]\d* frontend\/active-I\/O assertions/],
            { source: 'test/ntvdm-exe/frontend/vm_frontend_test.c' })]
    },
    'ntvdm-session-lifecycle': {
        worker: true, target: 'session-lifecycle-test.exe', unitComponent: 'ntvdm-exe',
        cases: [one('session-lifecycle-test', [], { source: 'test/ntvdm-exe/session/session_lifecycle_test.c' })]
    },
    'ntsrv-state-units': {
        arches: ['x86', 'x64'], productGraph: { x86: 'worker', x64: 'service' }, unitComponent: 'ntsrv-exe',
        cases: [
            one('basesrv-idle-policy-test', ['PASS idle: exact 5s, no renewal'], { source: 'test/ntsrv-exe/idle_policy_test.c' }),
            one('basesrv-reservation-test', ['PASS: DOS/WOW/native worker reservation'],
                { source: 'test/ntsrv-exe/service/base_reservation_test.c' }),
            one('dos-observation-fixture', ['PASS DOS occurrence/parent/replay/reuse'],
                { source: 'test/ntsrv-exe/service/dos_observation_fixture.c' }),
            one('native-service-layout-test', [/PASS (32|64)-bit native CSR layouts; typed Check\/Get/],
                { source: 'test/ntsrv-exe/service/native_service_layout_test.c' })
        ]
    },
    'ntsrv-scenarios': {
        // Each existing service process owns PID-scoped objects. Keep every
        // in-process scenario batch intact, but lend slots between batches.
        independentProcesses: true,
        arches: ['x64'], productGraph: { x64: 'service' }, unitComponent: 'ntsrv-exe', timeout: 45000,
        after: ['test/ntsrv-exe/service/base_service_fixture.c', 'test/ntsrv-exe/service/join_fixture.h'],
        executions(cases) {
            const selected = new Map(cases.map(item => [item.name, item]));
            return [cases[0], ...serviceScenarioGroups.map(group => {
                if (!Array.isArray(group)) return selected.get(group);
                return scenarios(group.map(name => selected.get(name)));
            })];
        },
        cases: [
            one('worker-wait-test', ['WORKER-WAIT-PASS lifetimes=16 cancellations=16'],
                { source: 'test/ntsrv-exe/service/worker_wait_test.c' }),
            ...serviceFixtureCases.map(name => one('basesrv-service-reservation-test', [/\bPASS\b/], {
                name, source: 'test/ntsrv-exe/service/base_service_reservation_test.c',
                args: () => name === 'default' ? [] :
                    ['--' + (name === 'wow-start-late-query' ? 'frontend-wait' : name)]
            }))
        ]
    },
    'ntsrv-cleanup-units': {
        arches: ['x64'], productGraph: { x64: 'service' }, unitComponent: 'ntsrv-exe',
        cases: [
            one('get-cleanup-test', ['GET-CLEANUP-PASS export-cases=18 service-alias=1 pipe-eof=19'],
                { source: 'test/ntsrv-exe/get_cleanup_test.c' }),
            one('connect-cleanup-test', ['CONNECT-CLEANUP-PASS cases=5 labels=10 owned-events=9'],
                { source: 'test/ntsrv-exe/service/connect_cleanup_test.c' })
        ]
    },
    'ntsrv-abandon-child': {
        integrationComponent: 'ntsrv-exe',
        arches: ['x64'], productGraph: { x64: 'service' }, target: 'basesrv-reservation-test.exe',
        cases: [one('basesrv-reservation-test', ['PASS abandoned child process exited before reservation release'],
            { args: () => ['--abandon-child'], kind: 'host-integration' })]
    },
    'ntsrv-native-replay': {
        integrationComponent: 'ntsrv-exe',
        arches: ['x86', 'x64'], productGraph: {x86: 'worker', x64: 'service'}, target: 'native-observation-fixture.exe',
        cases: [one('native-observation-fixture', ['PASS live native tree'], {
            kind: 'host-integration', source: 'test/integration/ntsrv/native_observation_fixture.c' })]
    },
    'nthook-install': {
        integrationComponent: 'nthook-dll',
        arches: ['x86', 'x64'], productGraph: {x86: 'worker', x64: 'hook'}, target: 'nthook-install-test.exe',
        cases: [one('nthook-install-test', ['NTHOOK-INSTALL-PASS'], { kind: 'host-integration', shortCwd: true,
            timeout: 120000, source: 'test/integration/nthook_install_test.c' })]
    },
    'ntsrv-observe-worker-exit': {
        integrationComponent: 'ntsrv-exe',
        arches: ['x64'], productGraph: { x64: 'service' }, target: 'dos-observation-fixture.exe',
        cases: [one('dos-observation-fixture', ['PASS dead-worker retirement preserves the native observation'],
            { args: () => ['--worker-exit'], kind: 'host-integration' })]
    },
    'wow-environment-clone': {
        unitComponent: 'mvdm-host',
        cases: [one('wow-environment-clone', [/WOW_ENVIRONMENT checks=[1-9]\d* failures=0/],
            { source: 'test/mvdm-host/wow32/environment_clone_fixture.c' })],
        after: ['src/mvdm-host/wow32/wkman.c', 'src/mvdm-host/wow32/wshimdb.c']
    },
    'frontend-scope-lifetime-unit': {
        productGraph: { x86: 'worker', x64: 'launcher' },
        target: 'frontend-scope-lifetime-test.exe', kind: 'host-integration', integrationComponent: 'ntcon-exe', arches: ['x86', 'x64'],
        cases: [one('frontend-scope-lifetime-test', [/PASS completed channels reclaimed; live channel preserved; final join complete/],
            { source: 'test/integration/native-console/frontend_scope_lifetime_test.c' })],
        after: ['src/ntcon-exe/session_service.c', 'src/common/base-srv/launcher.c', 'src/frontend-base/service.c']
    },
    'native-capture-unit': {
        productGraph: { x86: 'worker', x64: 'launcher' },
        target: 'native-capture-test.exe', kind: 'host-integration', integrationComponent: 'compat', arches: ['x86', 'x64'],
        cases: [one('native-capture-test', [/native capture bits=(32|64) checks=[1-9]\d* failures=0/],
            { source: 'test/integration/compat/native_capture_test.c' })],
        after: ['src/compat/base/launch_check.c', 'src/compat/base/launch_dispatch.c', 'src/compat/base/launcher.c']
    },
    'rap-conversion-unit': {
        worker: true, target: 'rap-conversion-test.exe', unitComponent: 'non-mvdm',
        cases: [one('rap-conversion-test', [/RAP product objects: [1-9]\d* checks, 0 failures/],
            { source: 'test/non-mvdm/ds/netapi/rap/conversion.c' })]
    },
    'original-mouse-units': {
        unitComponent: 'mvdm-host',
        cases: [
            one('original-mouse-display_mode', ['PASS 8 mode cases and bidirectional VDD transitions without INT33'],
                { source: 'test/mvdm-host/softpc-new/base/keymouse/original_mouse_display_mode_test.c' }),
            one('original-mouse-ega_restore', ['PASS EGA cursor temporary geometry restored'],
                { source: 'test/mvdm-host/softpc-new/base/keymouse/original_mouse_ega_restore_test.c' }),
            one('original-mouse-cursor-state', ['PASS original software text cursor:', 'PASS saved text owner:'],
                { source: 'test/mvdm-host/softpc-new/base/keymouse/original_mouse_restore_dispatch_test.c' }),
            one('original-mouse-coordinates', ['PASS original-coordinate-contract'],
                { source: 'test/mvdm-host/softpc-new/host/src/original_mouse_coordinates_test.c' }),
            one('relative-mouse-adapter', ['PASS production mouse adapter: copied ingress, original coordinates'],
                { source: 'test/mvdm-host/softpc-new/host/src/relative_mouse_adapter_test.c' })
        ],
        after: ['src/mvdm-host/softpc.new/base/keymouse/mouse_io.c', host + 'nt_mouse.c',
            'test/mvdm-host/softpc-new/base/keymouse/original_mouse_text_cursor_test.c']
    },
    'fm-service-unit': {
        worker: true, target: 'fm_service_fixture', unitComponent: 'mvdm-host',
        cases: [one('fm_service_fixture', ['PASS product FM: unavailable service, absent/failed/open MIDI, timer writes and repeated cleanup'],
            { source: 'test/mvdm-host/softpc-new/host/src/nt_sbfm_test.c' })],
        after: [host + 'nt_sbfm.c']
    },
    'wow-edit-contracts': {
        productGraph: { x86: 'wow32' }, unitComponent: 'mvdm-host', timeout: 15000,
        artifacts: ['edit-production-object.txt'],
        executions(cases) {
            return Array.from(Map.groupBy(cases, item => item.image), ([image, group]) =>
                one(image, [], {
                    source: group[0].source, args: () => group.flatMap(item => item.args()),
                    measurements(output, error) {
                        const rows = [...error.matchAll(/^pass=(\d+) us=(\d+)\r?$/gm)];
                        const lines = output.trimEnd().split(/\r?\n/);
                        assert.equal(lines.length, group.length);
                        assert.equal(rows.length, group.length);
                        return group.map(({name, args, markers}, i) => {
                            assert.equal(Number(rows[i][1]), i);
                            for (const marker of markers) assert(lines[i].includes(marker), name);
                            if (image === 'edit-tabstop') {
                                const [count, heap, result] = args();
                                assert(lines[i].startsWith('count=' + count + ' heap=' + heap + ' result=' + result + ' '), name);
                            }
                            return {case: name, elapsedMs: Number(rows[i][2]) / 1000};
                        });
                    }
                }));
        },
        cases: [
            ...['0', '1', '-1'].flatMap(count => range(0, 7).map(mode => {
                const args = [count, ...[2, 1, 0].map(bit => String((mode >> bit) & 1))];
                return one('edit-tabstop', ['count=' + count + ' '], {
                    name: 'tabstop-' + args.join('-'), args: () => args,
                    source: 'test/mvdm-host/wow32/wow_edit_tabstop_test.c'
                });
            })),
            ...['zero', 'guest-ldt', 'guest-high', 'native-fail', 'native-success', 'native-cached']
                .map(mode => one('edit-wordbreak', [mode + ' ret='], {
                    name: 'wordbreak-' + mode, args: () => [mode],
                    source: 'test/mvdm-host/wow32/wordbreak_object_fixture.c'
                }))
        ],
        after: ['src/mvdm-host/wow32/wmsgem.c', 'test/mvdm-host/wow32/tabstop_release_seams.c',
            'test/mvdm-host/wow32/tabstop_object_types.h']
    },
    'x87-layout-unit': {
        worker: true, target: 'x87-layout-fixture.exe', unitComponent: 'mvdm-host',
        cases: [one('x87-layout-fixture', [], { source: 'test/mvdm-host/softpc-new/base/ccpu386/x87_layout_fixture.c' })]
    },
    'dos-find-layout-unit': {
        target: 'dos_find_layout_fixture', unitComponent: 'mvdm-host',
        cases: [one('dos_find_layout_fixture', [], { source: 'test/mvdm-host/dos/dem/dos_find_layout_test.c' })]
    },
    'command-dos-units': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [
            one('cmd-svc-probe', ['COMMAND_ORIGINAL_OBJECT_17_ROUTES_OK', 'COMMAND_XP_UNIMPLEMENTED_ROUTES_SET_CARRY_OK'],
                { source: 'test/mvdm-host/dos/command/command_service_fixture.c' }),
            one('cmd-tail-fixture', ['CMD_ORIGINAL_TAIL_5_CASES_EMPTY_SPACES_127_GUARDS_OK'],
                { source: 'test/mvdm-host/dos/command/command_tail_fixture.c' }),
            one('cmd-temp-fixture', ['CMD_ORIGINAL_TEMP_CREATOR_INJECTED_DIRECTORY_INHERIT_SHARED_RW_CLEANUP_OK'],
                { source: 'test/mvdm-host/dos/command/temp_file_fixture.c' })
        ]
    },
    'command-initialization': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [one('command-initialization-fixture', ['PASS: original COMMAND initialization composition'],
            { source: 'test/mvdm-host/dos/command/command_initialization_fixture.c' })],
        after: ['src/mvdm-host/dos/command/cmd.c', 'src/mvdm-host/dos/command/cmddata.c']
    },
    'softpc-provider-units': {
        worker: true, unitComponent: 'mvdm-host', freezeAfterBuild: true,
        after: [
            ...['base/ccpu386/in.c', 'base/ccpu386/out.c', 'base/ccpu386/in.h', 'base/ccpu386/out.h',
                'base/system/qevnt.c', 'base/support/ios.c', 'base/disks/gfi.c', 'base/disks/gfi_mpty.c',
                'base/bios/virtual.c', 'obj.vdm/resource.rc'].map(file => 'src/mvdm-host/softpc.new/' + file),
            ...['base_def', 'ios', 'xt', 'bios', 'config', 'gfi', 'keyboard', 'sas', 'umb', 'dma', 'virtual']
                .map(name => 'src/mvdm-host/softpc.new/base/inc/' + name + '.h'),
            ...['host_qev', 'insignia', 'host_rrr', 'nt_uis', 'host_def', 'nt_vddp']
                .map(name => 'src/mvdm-host/softpc.new/host/inc/' + name + '.h'),
            ...['nt_keycd', 'nt_input', 'nt_nls', 'nt_umb', 'nt_vdd'].map(name => host + name + '.c'),
            'src/compat/xp-abi/abi/nt_vdd.h', 'src/compat/xp-abi/sas4gen.h',
            ...['support/ios', 'ccpu/in', 'ccpu/out', 'system/qevnt', 'disks/gfi', 'disks/gfi_mpty', 'host/nt_keycd',
                'host/nt_input', 'host/nt_nls', 'host/nt_umb', 'host/nt_vdd', 'bios/virtual']
                .map(name => worker + '/obj/' + name + '.obj'),
            worker + '/generated/softpc-embedded-roms.rc', worker + '/obj/host/softpc-resource.res',
            worker + '/run-ninja-parallel.cmd', worker + '/build.ninja'
        ],
        cases: [
            ['gfi', 'base/disks'], ['ios', 'base/support'], ['keycode', 'host/src'],
            ['niddb', 'base/bios'], ['nls', 'host/src'], ['qevnt', 'base/system'],
            ['umb', 'host/src'], ['vdd', 'host/src']
        ].map(([name, directory]) => one(name + '-object-contract', [
            new RegExp(name.toUpperCase() + '_OBJECT_CONTRACT checks=[1-9]\\d* failures=0 callbacks=\\d+'),
            ...(name === 'niddb' ? ['NIDDB_THREE_VM_REUSE active=1 reused=1 callbacks=3 cleanup=1'] : [])
        ], { source: 'test/mvdm-host/softpc-new/' + directory + '/' + name + '_object_contract_fixture.c' }))
    },
    'oem-bounded-units': {
        worker: true, unitComponent: 'mvdm-host', freezeAfterBuild: true,
        cases: [
            ['dbcs', 'mvdm-host/oemuni/oemuni_dbcs_fixture.c', 'MAPPED_SEARCH_CP932_OUTPUT_REAL_CORE_CAPACITY_FILEPART_HOST_MASK_PASS'],
            ['expand-failure', 'mvdm-host/oemuni/oemuni_expand_failure_fixture.c', 'S37_ENV_CONVERSION_FAILURE_ORDER_OK'],
            ['font', 'mvdm-host/oemuni/oemuni_font_fixture.c', 'S37_FONT_ORIGINAL_OEM_CONVERSION_RESULT_FAILURE_TEB_REUSE_OK'],
            ['font-retry', 'mvdm-host/dos/dem/oemuni_font_retry_fixture.c', /S37_DEM_FONT_RETRY scenario=\d+ creates=\d+ removes=\d+ posts=\d+ errors=\d+ PASS/],
            ['media', 'mvdm-host/dos/dem/oemuni_media_fixture.c', 'S37_DEM_MEDIA_PADDING_LABEL_CANARY_FAILURE_OK'],
            ['pif-fault', 'mvdm-host/softpc-new/host/src/oemuni_pif_fault_fixture.c', 'PIF_DUPLICATE_WNT_REPLACEMENT_CONSUMPTION_DIRECTORY_FAILURE_OK'],
            ['pif-parser', 'mvdm-host/softpc-new/host/src/oemuni_pif_parser_fixture.c', 'PIF_ORIGINAL_REPEAT_IGNORE_REPLACE_OPEN_FAILURE_OK']
        ].map(([name, source, marker]) => one('oemuni-' + name + '-fixture', [marker],
            { source: 'test/' + source })).concat([
            ['pif-caller', 'S37_ORIGINAL_PIF_CALLER_OEM_PATH_ERRORS_CLEANUP_OK'],
            ['pif-caller-long', 'S37_ORIGINAL_PIF_LONG_STARTDIR_REJECT_OK', true]
        ].map(([name, marker, long]) => one('oemuni-pif-caller-fixture', [marker], {
            name, timeout: 30000,
            source: 'test/mvdm-host/dos/command/oemuni_pif_caller_fixture.c',
            args: () => long ? ['--expect-long-startdir'] : []
        }))),
        after: ['src/mvdm-host/oemuni/file.c', 'src/mvdm-host/oemuni/process.c',
            'src/mvdm-host/dos/dem/demfile.c', 'src/mvdm-host/dos/dem/demgset.c',
            'src/mvdm-host/dos/command/cmdpif.c', host + 'nt_pif.c']
    },
    'serial-provider-units': {
        unitComponent: 'mvdm-host',
        cases: [
            one('serial-medium', ['T420_S30_NT_COM_MOCK_OPEN_WRITE_READ_CLOSE_OK'],
                { source: 'test/mvdm-host/softpc-new/host/src/nt_com_mock_fixture.c' }),
            one('serial-baud', ['PASS baud forwarding, failure ordering and unchanged cached state: 12 cases'],
                { source: 'test/mvdm-host/softpc-new/host/src/serial_baud_test.c' })
        ],
        after: [host + 'nt_com.c']
    },
    'remote-provider-unit': {
        worker: true, unitComponent: 'compat',
        cases: [one('remote-provider-test', ['PASS actual RAP provider objects: expected status and unchanged outputs'],
            { source: 'test/compat/redirector/remote_unavailable_test.c' })],
        after: ['src/compat/redirector/redirector_remote.c']
    },
    'ems-rollback': {
        worker: true, unitComponent: 'mvdm-host', artifacts: ['ems.inc'],
        cases: [one('ems-rollback', ['EMS_ROLLBACK_OK pool=1 pagemap=1 retry=1 repeated_teardown=1'],
            { source: 'test/mvdm-host/softpc-new/host/src/ems_rollback_test.c' })],
        after: [host + 'nt_emm.c']
    },
    'sound-dma-physical': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [one('sound-dma-physical', ['PASS 12 real DSP/CCPU transfers; SIGIO backpressure'],
            { source: 'test/mvdm-host/softpc-new/host/src/sound_dma_physical_fixture.c' })],
        after: [host + 'nt_sbdsp.c', host + 'stubs.c', 'src/compat/worker/pcm.c', 'src/compat/include/sb_pcm.h', 'test/mvdm-host/softpc-new/host/src/sound_dma_boundary.h']
    },
    'pit2-gate': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [one('pit2-gate', ['PIT2_GATE cases=4 failures=0'],
            { source: 'test/mvdm-host/softpc-new/base/system/pit2_gate_fixture.c' })],
        after: ['src/mvdm-host/softpc.new/base/system/timer.c', 'src/mvdm-host/softpc.new/base/keymouse/ppi.c']
    },
    'sound-midi': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [one('sound-midi', ['PASS complete MIDI messages are forwarded without a later command'],
            { source: 'test/mvdm-host/softpc-new/host/src/sound_midi_fixture.c' })],
        after: [host + 'nt_sbmid.c']
    },
    'command-keyboard-shadow': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [one('s45-cmdkeyb-shadow-fixture', [
            ...['UNAVAILABLE_NO_INSTALL', 'CONFIGURED', 'MALFORMED', 'ABSENT', 'DEFAULT_KDF_PACKAGE_AND_CAPACITY']
                .map(name => 'S45_CMDKEYB_' + name + '_OK')
        ], { source: 'test/mvdm-host/dos/command/cmdkeyb_shadow_fixture.c' })],
        after: ['src/mvdm-host/dos/command/cmdkeyb.c', 'test/compat/wow/keyboard_registry.c',
            'test/compat/wow/registry_store.h', 'src/compat/wow/wow_registry.c']
    },
    'oem-support-unit': {
        worker: true, target: 'oem-support-fixture.exe', unitComponent: 'mvdm-host',
        cases: [one('oem-support-fixture', ['PASS: original OEM environment/current-directory helpers'],
            { source: 'test/mvdm-host/oemuni/oem_support_fixture.c' })],
        after: ['src/mvdm-host/oemuni/file.c', 'src/mvdm-host/oemuni/process.c']
    },
    'vdm-control-unit': {
        target: 'vdm_control_fixture', unitComponent: 'compat', arches: ['x86', 'x64'],
        cases: [one('vdm_control_fixture', ['PASS original NtVdmControl ABI, unavailable services and untouched data'],
            { source: 'test/compat/xp-abi/vdm_control_test.c' })],
        after: ['src/compat/worker/monitor.c']
    },
    'suballoc-lifecycle': {
        unitComponent: 'mvdm-host',
        cases: [one('suballoc_lifecycle_fixture', [
            'SUBALLOC_XMS_TAIL_COMMIT_OK', 'SUBALLOC_ROUND_TAIL_GROW_SHRINK_OK', 'SUBALLOC_PRECEDING_OVERLAP_DATA_OK',
            'SUBALLOC_ELSEWHERE_DATA_OK', 'SUBALLOC_FRAGMENT_EXHAUST_FAILGROW_COALESCE_OK',
            'SUBALLOC_FIRST_COMMIT_FAILURE_REUSE_OK'
        ], { source: 'test/mvdm-host/suballoc/suballoc_lifecycle_fixture.c' }),
        one('suballoc_lifecycle_fixture', [
            'LIMITATION_PARTIAL_COMMIT_NO_ROLLBACK: first page committed; bitmap free',
            'LIMITATION_DECOMMIT_FAILURE_BITMAP_NOT_RESTORED: failed free exposes 4096 bytes'
        ], { name: 'suballoc-original-failure-semantics', args: () => ['--failure-audit'] })],
        after: ['src/mvdm-host/suballoc/suballoc.c']
    },
    'raw-disk-boundary': {
        worker: true, unitComponent: 'mvdm-host', target: 'raw-disk-boundary-fixture.exe',
        cases: [one('raw-disk-boundary-fixture', [
            'PASS original fixed/floppy read-write-verify-format: mapped and cached denied; invalid context denied; native traps sensitive; no real volume opened'
        ], { source: 'test/mvdm-host/softpc-new/host/src/raw_disk_boundary_test.c' })],
        after: [host + 'nt_fdisk.c', host + 'nt_rflop.c', 'src/compat/guest-fs/guest_fs.c',
            ...['raw-fixed-handles', 'raw-fixed-io', 'raw-floppy-handles', 'raw-floppy-io']
                .map(name => worker + '/oem-tests/' + name + '.inc')]
    },
    'ccpu-monitor-boundary': {
        integrationComponent: 'mvdm-host',
        worker: true, prebuilt: true,
        kind: 'host-integration',
        after: ['test/integration/ccpu/ccpu_monitor_boundary_fixture.c'],
        executions(cases) {
            // Only adjacent variants with the same reset contract can share a VM.
            const batches = [range(93, 101), range(104, 106), range(109, 112), range(113, 115),
                [148, 149], range(150, 153), [155, 156], range(160, 167), range(168, 172),
                range(173, 176), range(177, 180), range(189, 191)];
            const id = item => Number(item.args()[0]);
            const key = item => batches.find(batch => batch.includes(id(item))) ?? item;
            return Array.from(Map.groupBy(cases, key), ([, group]) => {
                if (group.length === 1) return group[0];
                return one(group[0].image, [], {
                    name: group[0].name + '-through-' + id(group.at(-1)),
                    args: () => group.flatMap(item => item.args()),
                    measurements(output, error) {
                        const rows = error.split(/^pass=(\d+) us=(\d+)\r?\n/gm);
                        assert.equal(rows.length, 3 * group.length + 1, error);
                        return group.map((item, i) => {
                            const n = id(item);
                            assert.equal(Number(rows[3 * i + 1]), n);
                            const witness = rows[3 * i];
                            for (const marker of item.markers) assert(witness.includes(marker), witness);
                            if (n >= 160 && n <= 167) assert(witness.includes(
                                'V86_EXPLICIT_SWINT case=' + n + ' pass=1 vector=' + (3 + n % 2)), witness);
                            return {case: item.name, elapsedMs: Number(rows[3 * i + 2]) / 1000};
                        });
                    }
                });
            });
        },
        cases: [...range(93, 106), ...range(109, 115), 117, ...range(148, 156),
            ...range(160, 183), ...range(185, 191)]
            .map(number => one('ccpu-monitor-boundary-test', mappedCodeMarkers[number] ?? [],
                { name: 'case-' + number, args: () => [String(number)] }))
    },
    'ccpu-sas-pm-read': {
        worker: true, kind: 'host-integration', integrationComponent: 'mvdm-host', target: 'ccpu-monitor-boundary-test.exe',
        cases: [[192, 'width=2 value=00005678 faults=1 ip=30c0'], [193, 'width=4 value=12345678 faults=1 ip=30d0']]
            .map(([id, marker]) => one('ccpu-monitor-boundary-test', ['PM_BIOS ' + marker], {
                name: 'case-' + id, args: () => [String(id)],
                source: 'test/integration/ccpu/ccpu_monitor_boundary_fixture.c',
                map: [mapOwner('virtual_device_trap', 'virtual.obj'), mapOwner('c_SasRegisterVirtualSelectors', 'ccpusas4.obj'),
                    mapOwner('host_simulate', 'nt_cpu.obj'), mapOwner('compat_vm_bridge_bop', 'vm_bridge.obj')]
            }))
    },
    'ccpu-stack-transition': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [one('ccpu-stack-transition-test', ['CCPU_STACK_PROFILE cases=96 failures=0'], {
            source: 'test/mvdm-host/softpc-new/base/ccpu386/ccpu_stack_transition_test.c',
            map: [mapOwner('CALLF', 'call.obj'), mapOwner('RETF', 'ret.obj'), mapOwner('IRET', 'iret.obj'), mapOwner('do_intrupt', 'c_intr.obj')]
        })]
    },
    'ccpu-npx-dispatch': {
        worker: true, unitComponent: 'mvdm-host',
        cases: ['386', '486'].map(profile => one('ccpu-npx-' + profile,
            ['CCPU_NPX_DISPATCH failures=0'], {
                source: 'test/mvdm-host/softpc-new/base/ccpu386/ccpu_npx_dispatch_test.c'
            })),
        artifacts: ['npx-dispatch.inc', 'npx-dispatch.sha256'],
        after: ['src/mvdm-host/softpc.new/base/ccpu386/zfrsrvd.c']
    },
    'ccpu-tlb-test': {
        worker: true, unitComponent: 'mvdm-host', cases: [one('ccpu-tlb-test', [
            'CCPU_TLB_DUPLICATE_MAPPING_PASS', 'CCPU_TLB_MONITOR_CACHE_PASS', 'CCPU_TLB_PAGE_FLAGS_PASS',
            ...(spc486 ? ['CCPU_SPC486_WRITE_PROTECT_PASS', 'CCPU_SPC486_INVLPG_PASS'] : [])
        ], { map: ['lin2phy', 'xtrn2phy', 'flush_tlb'].map(symbol => mapOwner(symbol, 'c_tlb.obj')) })],
        after: ['src/mvdm-host/softpc.new/base/ccpu386/c_tlb.c',
            'test/mvdm-host/softpc-new/base/ccpu386/ccpu_tlb_test.c']
    },
    'ccpu-neg64': {
        worker: true, unitComponent: 'mvdm-host', cases: [one('ccpu-neg64', [
            'PASS CCPU NEG64 cases=631410 pointer_orders=2 unsigned_mod64=1 guards=1 involution=1'
        ], { map: [mapOwner('neg64', 'c_neg64.obj')] }),
        one('ccpu-neg64', [
            'FAIL NEG64 case=0 order=0 input=00000000:00000000 got=00000000:00000000 expected=00000000:00000001'
        ], { name: 'neg64-reject-wrong-oracle', args: () => ['--wrong-oracle'], exit: 1 })],
        after: ['src/mvdm-host/softpc.new/base/ccpu386/c_neg64.c',
            'test/mvdm-host/softpc-new/base/ccpu386/ccpu_neg64_test.c']
    },
    'ccpu-notification': {
        worker: true, unitComponent: 'mvdm-host', cases: [one('ccpu-notification', [
            'CCPU_CONSUMPTION_PASS rounds=4096 one_winner=4096 later_raise=4096',
            'CCPU_NOTIFICATION_PASS rounds=4096 raises=8192'
        ], { timeout: 30000 })],
        artifacts: ['notification_body.inc'],
        after: ['src/mvdm-host/softpc.new/base/ccpu386/c_main.c',
            'test/mvdm-host/softpc-new/base/ccpu386/ccpu_notification_fixture.c']
    },
    'debugger-segment-notice': {
        worker: true, unitComponent: 'mvdm-host', target: 'debugger-segment-notice-test.exe',
        after: ['src/mvdm-host/dbgdll/segment.c', 'test/mvdm-host/dbgdll/segment_notice_test.c'],
        cases: [one('debugger-segment-notice-test',
            ['PASS NTVDMD original debugger segment-notice routing and bounded payload'])]
    },
    'ccpu-debug-context': {
        integrationComponent: 'mvdm-host',
        worker: true, prebuilt: true, cases: [
            one('ccpu-debug-match-test', ['S38_CCPU_DEBUG_MATCH_STATUS_SEPARATION_OK'], {
                source: 'test/mvdm-host/softpc-new/base/ccpu386/ccpu_debug_match_test.c',
                unitComponent: 'mvdm-host'
            }),
            one('debug-register-binding-test', ['NTVDM_DPMI_BINDING_PASS'], {
                source: 'test/ntvdm-exe/softpc/dpmi_binding_test.c', unitComponent: 'ntvdm-exe'
            }),
            one('ccpu-halt-reset-test', ['original-CCPU HALT RESET: AX=beef producer=0',
                'CCPU_VM_BOP_CALLBACK_REGISTERS_OK'], {
                kind: 'host-integration', source: 'test/integration/ccpu/ccpu_halt_reset_test.c'
            }),
            ...['beef', 'beef', '2345', '2345', 'beef', '3445', '3445', '3445'].map((ax, i) =>
                one('ccpu-halt-reset-test', [`CCPU_HALT_IRQ case=${i} AX=${ax} expected=${ax}`], {
                    name: `ccpu-halt-irq-${i}`, args: () => [String(i)],
                    kind: 'host-integration', source: 'test/integration/ccpu/ccpu_halt_reset_test.c'
                }))
        ]
    },
    'blocked-video-tick': {
        unitComponent: 'mvdm-host', arches: ['x86', 'x64'], cases: [one('blocked-video-tick')],
        artifacts: ['blocked_video_tick.inc'],
        before: () => [host + 'nt_graph.c', 'test/mvdm-host/softpc-new/host/src/blocked_video_tick_test.c']
    },
    'vga-mode-contract': {
        unitComponent: 'mvdm-host', arches: ['x86', 'x64'], cases: [one('vga-mode-contract', [/VGA_APPLICATION_PASS/])],
        artifacts: ['vga_apply_exact.h', 'vga_invalidate_exact.h', 'vga_text_exact.h'],
        before: () => ['src/mvdm-host/softpc.new/base/video/vga_mode.c',
            'src/mvdm-host/softpc.new/base/video/gfx_updt.c',
            'test/mvdm-host/softpc-new/base/video/vga_mode_test.c']
    },
    'rtl-native-x86': {
        unitComponent: 'non-mvdm', worker: true, target: 'rtl-x86-fixture.exe',
        cases: [one('rtl-x86-fixture', ['PASS native RTL scalar behavior', 'PASS RTL environment and status'], {
            map: ['RtlExtendedLargeIntegerDivide@16', 'RtlExtendedIntegerMultiply@12',
                'RtlCompareMemory@12', 'RtlFillMemoryUlong@12'].map(symbol => mapOwner(symbol, 'ntdll.dll'))
        })],
        before: () => ['test/non-mvdm/base/ntos/rtl/rtl_x86_fixture.c']
    },
    'rtl-native-x64': {
        unitComponent: 'non-mvdm', arches: ['x64'], productGraph: { x64: 'launcher' }, target: 'rtl-x86-fixture.exe',
        cases: [one('rtl-x86-fixture', ['PASS RTL environment and status'])],
        before: () => ['test/non-mvdm/base/ntos/rtl/rtl_x86_fixture.c']
    },
    'vdm-environment-projection': {
        unitComponent: 'non-mvdm', worker: true, target: 'environment-projection-fixture.exe',
        cases: [one('environment-projection-fixture')],
        before: () => ['test/non-mvdm/base/win32/client/environment_projection_fixture.c',
            'src/compat/base/launch_worker.c']
    },
    'run16-launch-options': {
        unitComponent: 'run16-exe', worker: true, target: 'run16-launch-options-test.exe',
        cases: [one('run16-launch-options-test', [/RUN16-LAUNCH-OPTIONS-PASS/])],
        before: () => ['test/run16-exe/run16_launch_options_test.c', 'src/run16-exe/admission.c']
    },
    'run16-broker-bootstrap': {
        unitComponent: 'run16-exe', worker: true, target: 'run16-broker-bootstrap-test.exe',
        cases: [one('run16-broker-bootstrap-test', [/PASS \d+ launcher bootstrap assertions/])],
        before: () => ['test/run16-exe/broker_bootstrap_test.c', 'src/run16-exe/main.c']
    },
    'thread-lifecycle': {
        integrationComponent: 'compat', integrationTarget: 'thread-lifecycle',
        arches: ['x86', 'x64'],
        cases: [
            one('thread-start-session-fixture', [
                'THREAD_MODULE actual_redirector_entry=1 shared_binding=1 same_owner=1',
                'THREAD_TERMINAL_UNBIND normal=5 once=1 rejected_exit=c0000420',
                'THREAD_TERMINAL_INTENT terminal=5 ordinary=1 rejected_reset=1 exception_reset=1',
                'THREAD_START_ROLLBACK rejected=4 owner_count=1 no_worker_entry=1',
                'THREAD_CPU_EXIT original_exit_body=1 cpu_before_unbind=1 once=1',
                'THREAD_SUSPENDED_OWNER pending_binding=0 retained_until_join=1 child_bound=1 retired=1'
            ], { copy: true, kind: 'host-integration', timeout: 45000, artifacts: ['thread-module.dll'],
                args: out => ['--verify', path.join(out, 'thread-module.dll')] }),
            one('nt-thread-alert-fixture', [], { copy: true, kind: 'host-reference' }),
            one('thread-start-arguments', [
                'THREAD_START_ARGUMENTS invalid_before_after_init=4 uninitialized_rejected=1 repeated_install=1'
            ], { unitComponent: 'compat', source: 'test/compat/runtime/thread_start_test.c' }),
            one('softpc-event-thread-shutdown-fixture', [
                'EVENT_ADMISSION failed_capture_retry=1 duplicate_rejected=1 tail_join=1 repeated_join=1 late_resume_rejected=1'
            ], { unitComponent: 'compat', source: 'test/compat/worker/softpc_event_thread_shutdown_fixture.c' }),
            one('softpc-event-thread-shutdown-fixture', [
                'EVENT_BEFORE_RESUME unstarted=1 repeated_join=1 late_resume_rejected=1 suspend_count_preserved=1'
            ], { name: 'softpc-event-thread-before-resume', args: () => ['--before-resume'],
                unitComponent: 'compat', source: 'test/compat/worker/softpc_event_thread_shutdown_fixture.c' }),
        ],
        after: ['src/compat/guest-memory/lease.c', 'src/ntvdm-exe/session/session.c', 'src/compat/worker/host_context.c',
            'src/compat/guest-memory/arena.c', 'src/compat/worker/event_thread.c',
            'test/compat/worker/softpc_event_thread_shutdown_fixture.c',
            'src/compat/runtime/guest_threads.c', 'src/lib-win32/thread/thread.c', 'test/integration/thread_start_session_fixture.c',
            host + 'nt_thred.c', 'src/vdmredir-dll/mvdm_redirector_dll_entry.c',
            'test/integration/thread_start_module_fixture.c']
    },
    'host-thread-boundaries': {
        unitComponent: 'mvdm-host', worker: true, timeout: 15000,
        cases: [one('softpc-delay-heartbeat'), one('softpc-ica-lock')]
    },
    'dem-directory-reset': {
        integrationComponent: 'mvdm-host',
        worker: true, cases: [one('dem-directory-reset-test', ['assertions=126 failures=0'], {
            kind: 'host-integration',
            copy: true, args: out => [path.join(out, 'files')], map: [
                ...['FileFindOpen', 'FileFindReset', 'FileFindNext', 'FillFCBSrchBuf']
                    .map(symbol => mapOwner(symbol, 'dem_directory_reset_test.obj')),
                mapOwner('apfnSVC', 'demdisp.obj')
            ]
        })], after: ['src/mvdm-host/dos/dem/demsrch.c', 'src/mvdm-host/dos/dem/demdisp.c']
    },
    'dpmi-swint-selected': {
        worker: true, unitComponent: 'mvdm-host', cases: [
            one('dpmi-swint-selected', [
                'DPMI_SWINT_SELECTED_OBJECT_OK absent=1 protected=1 stack_failure=1',
                'DPMI_SWINT_HANDLER_WIDTH_OK app=2 handler=2 stack=2',
                'DPMI_SWINT_STACK_LIMIT_OK normal=2 expand=2 granular=2',
                'DPMI_SWINT_NULL_FLAT_NO_DISPATCH_OK',
                'DPMI_FAULT_IRET32_SELECTED_OBJECT_OK stacks=2 nesting=2 registers=full',
                'DPMI_INT_IRET32_SELECTED_OBJECT_OK stacks=2 nesting=2 frame=full'
            ], { map: [
                ...['DpmiSwIntHandler', 'DpmiHwIntHandler', 'DpmiFaultHandler']
                    .map(symbol => mapOwner(symbol, 'dpmi-swint-owner.obj')),
                mapOwner('BuildStackFrameWithWidth', 'dpmi-stack-owner.obj'),
                mapOwner('VdmTib', 'dpmi-swint-owner.obj')
            ] }),
            ...[
                ['wow-signature-mode', 'DPMI_INT2A_MODE_OWNER_OK v86=declined real=ivt protected=declined'],
                ['pm-fault-failure', 'DPMI_PM_FAULT_FAILURE_ROLLBACK_OK absent=1 first=1 nested=1'],
                ['pm-fault-vector14', 'DPMI_PM_VECTOR14_FRAME_OK'],
                ['hardware-owner', 'DPMI_HARDWARE_OWNER_OK absent_tables=2 changed_tables=2 unchanged_cpu=1 unbound=1'],
                ['monitor-tib-layout', 'DPMI_MONITOR_TIB_LAYOUT_OK']
            ].map(([name, marker]) => one('dpmi-swint-selected', [marker], { name, args: () => ['--' + name] }))
        ], after: ['src/mvdm-host/dpmi32/dpmiint.c', 'src/mvdm-host/dpmi32/stack.c',
            'test/mvdm-host/dpmi32/dpmi_swint_selected_fixture.c',
            'test/mvdm-host/dpmi32/monitor_tib_layout_test.c',
            worker + '/obj/tests/dpmi-swint-owner.obj', worker + '/dpmi-swint-selected.exe.map']
    },
    'pm-entry-contract': {
        unitComponent: 'mvdm-host', worker: true, cases: [one('pm-entry-contract')],
        artifacts: ['pm_entry_body.inc', 'pm_idt.inc'],
        after: ['src/mvdm-host/dpmi32/modesw.c', 'src/mvdm-host/dpmi32/data.c',
            'src/mvdm-host/inc/dpmi.h', 'test/mvdm-host/dpmi32/pm_entry_contract_fixture.c']
    },
    'dpmi-buffer-state': {
        unitComponent: 'mvdm-host',
        cases: [one('dpmi-buffer-state', [/PASS [1-9]\d* controlled original buffer\/state checks; exhaustion sentinel retained/])],
        artifacts: ['dpmi-buffer.inc', 'dpmi-state.inc', 'dpmi-int21.inc', 'dpmi-ioctl.inc'],
        after: ['src/mvdm-host/dpmi32/buffer.c', 'src/mvdm-host/dpmi32/savestat.c',
            'src/mvdm-host/dpmi32/int21map.c', 'test/mvdm-host/dpmi32/dpmi_buffer_state_fixture.c']
    },
    'niddb-no-retry': {
        worker: true, unitComponent: 'mvdm-host',
        cases: [one('niddb-no-retry', [0, 1].flatMap(mode => range(0, 4).map(ordinal =>
            'NIDDB_NO_RETRY mode=' + mode + ' ordinal=' + ordinal +
            ' active_after_failure=1 active_after_exit=0 live=0')), {
            check() {
                const object = new CoffObject(path.join(repo, worker, 'niddb-intercept.obj'));
                const names = new Set([...object.symbols.values()].map(row => row.name));
                for (const name of ['_niddb_test_malloc', '_niddb_test_calloc', '_niddb_test_free'])
                    assert(names.has(name), 'Missing intercepted allocation symbol ' + name);
            },
            map: ['NIDDB_Allocate_Instance_Data', 'virtual_device_trap']
                .map(symbol => mapOwner(symbol, 'niddb-intercept.obj'))
        })],
        after: ['src/mvdm-host/softpc.new/base/bios/virtual.c', 'test/mvdm-host/softpc-new/base/bios/niddb_no_retry_fixture.c',
            worker + '/obj/bios/virtual.obj', worker + '/niddb-intercept.obj']
    },
    'redirector-providers': {
        integrationComponent: 'mvdm-host',
        worker: true, redirector: true,
        cases: [one('redirector-netapi-provider-test', [/assertions=[1-9]\d* failures=0/], {
            copy: true, kind: 'host-integration', source: 'test/integration/redirector/redirector_netapi_provider_test.c', map: [
            ...['VrGetUserName', 'VrGetCDNames', 'VrGetComputerName', 'VrGetDomainName', 'VrGetLogonServer',
                'VrNetGetDCName', 'VrNetWkstaSetInfo', 'VrReturnAssignMode', 'VrSetAssignMode']
                .map(symbol => mapOwner(symbol, 'vrnetapi.obj'))
        ] })]
    },
    'redirector-remote-name': {
        worker: true, unitComponent: 'mvdm-host', cases: [one('remote-computer-name-test', ['cases=6 failures=0'],
            { map: [mapOwner('VrRemoteApi', 'vrremote.obj')] })]
    },
    'redirector-guest-copy': {
        unitComponent: 'compat', arches: ['x86', 'x64'], target: 'redirector-capacity',
        cases: [one('redirector_guest_copy_test', ['COMPAT_REDIRECTOR_GUEST_COPY_PASS'])]
    },
    'redirector-server-enum': {
        worker: true, unitComponent: 'non-mvdm', target: 'server-enum-unit',
        cases: [one('server-enum-test', [/SERVER_ENUM checks=[1-9]\d* failures=0/], { map: [
            mapOwner('XsNetServerEnum2', 'local.obj'), mapOwner('XsNetUseEnum', 'local.obj'),
            mapOwner('fixture_server_enum@36', 'enum-test.obj'), mapOwner('fixture_use_enum@28', 'enum-test.obj')
        ] })]
    },
    'redirector-lifecycle': {
        unitComponent: 'mvdm-host', arches: ['x86', 'x64'],
        cases: [one('redirector-lifecycle-test', ['REDIRECTOR_INIT_FAILURE_PASS', 'REDIRECTOR_DOS_CLEANUP_PASS'])]
    },
    'command-redirection': {
        integrationComponent: 'mvdm-host',
        worker: true, timeout: 15000, workerBuild: true,
        cases: [one('command-redirection-fixture', [], { localTemp: true, copy: true,
            kind: 'host-integration', source: 'test/integration/t290_s3_cmdredir_fixture.c' })]
    },
    'wow-thunk-nls': {
        unitComponent: 'mvdm-host', artifacts: ['wow-thunk-nls.c'],
        after: ['src/mvdm-host/wow32/wow32.c', 'test/mvdm-host/wow32/wow_thunk_nls_fixture.c.in'],
        cases: [one('wow-thunk-nls', ['PASS WOW ThunkNLS: six original-source controls'])]
    },
    'xms-startup': {
        unitComponent: 'mvdm-host',
        cases: [one('xms_startup_test', ['XMS_STARTUP_CALLBACKS_PASS reserved=1 fallback=1'])],
        after: ['src/mvdm-host/xms.486/xms.c', 'src/mvdm-host/xms.486/xmsmemr.c',
            'test/mvdm-host/xms-486/xms_init_fixture.c']
    },
    'xms-mapped': {
        unitComponent: 'mvdm-host',
        cases: [one('xms_mapped_memory_test', ['XMS_MAPPED_CONTENTS_RETAINED', 'XMS_MAPPED_OVERLAP_AND_NOTIFY_PASS'])],
        after: ['src/mvdm-host/xms.486/xmsmemr.c', 'src/mvdm-host/suballoc/suballoc.c',
            'test/mvdm-host/xms-486/xms_mapped_memory_fixture.c']
    },
    ...Object.fromEntries([
        ['allocation', ['xmsAllocBlock', 'xmsReallocBlock', 'xmsFreeBlock']], ['move', ['xmsMoveBlock']]
    ].map(([kind, symbols]) => ['xms-' + kind, {
        worker: true, unitComponent: 'mvdm-host', after: ['src/mvdm-host/xms.486/xmsblock.c'],
        cases: [one('xms-' + kind + '-fixture', [/assertions=\d+ failures=0/], {
            map: symbols.map(symbol => mapOwner(symbol, 'provider.obj'))
        })]
    }])),
    'video7-packed-painter': {
        unitComponent: 'mvdm-host', worker: true, timeout: 60000,
        cases: [one('video7-packed-painter', ['PASS actual packed painter'], {
            map: [mapOwner('nt_v7vga_hi_graph_std', 'nt_vga.obj')]
        })], after: [host + 'nt_vga.c', 'test/mvdm-host/softpc-new/host/src/video7_packed_painter_test.c']
    },
    'planar-painter': {
        unitComponent: 'mvdm-host', worker: true, timeout: 120000, freezeAfterBuild: true, cases: [
            one('planar-object', ['PLANAR_OBJECT_CONTRACT checks=182801 failures=0 callbacks=26114 cases=26114',
                'TEXT_STRIDE cases=14 failures=0'], {
                name: 'normal', map: [
                    mapOwner('nt_text', 'nt_cga.obj'),
                    ...['std', 'big', 'huge'].flatMap(scale => [
                        ...['med', 'hi'].map(family => mapOwner('nt_ega_' + family + '_graph_' + scale, 'nt_ega.obj')),
                        mapOwner('nt_cga_colour_med_graph_' + scale, 'nt_cga.obj')
                    ]),
                    ...['', '_big', '_huge'].map(suffix => mapOwner('ega_colour_hi_munge' + suffix, 'nt_munge.obj'))
                ]
            })
        ], after: ['test/mvdm-host/softpc-new/host/src/planar_painter_object_fixture.c', worker + '/build.ninja',
            ...['nt_cga', 'nt_ega', 'nt_munge'].flatMap(name => [host + name + '.c', worker + '/obj/host/' + name + '.obj'])]
    },
    'wow-control-draw-resources': {
        arches: ['x86', 'x64'], unitComponent: 'compat',
        cases: [one('wow-control-draw-resources', ['WOW_CONTROL_DRAW_NATIVE state_preserved=1 handles_balanced=1'])],
        after: ['src/compat/wow/wow_window.c', 'test/compat/wow/control_draw_state_test.c']
    },
    'clipboard-epoch': {
        arches: ['x86', 'x64'], unitComponent: 'mvdm-host',
        cases: [one('clipboard-epoch', ['assertions=71 failures=0 clears=6'])],
        after: ['src/mvdm-host/wow32/wuclip.c', 'src/compat/wow/wow_clipboard_epoch.c',
            'test/mvdm-host/wow32/clipboard_epoch_test.c']
    },
    'frontend-base': {
        unitComponent: 'frontend-base', arches: ['x86', 'x64'],
        productGraph: {x86: 'worker', x64: 'frontend'}, target: 'frontend-base-unit-fixtures',
        cases: ['channel', 'service'].map(name => one('frontend-base-' + name + '-test',
            ['PASS frontend-base ' + name], {name, source: 'test/frontend-base/' + name + '_test.c'}))
    },
    'nthook-classification': {
        worker: true, unitComponent: 'nthook-dll', target: 'nthook-classification-test.exe',
        cases: [one('nthook-classification-test', [/NTHOOK_CLASSIFICATION_PASS/], {
            source: 'test/nthook-dll/hook_classification_test.c'
        })],
        after: ['src/nthook-dll/hook_classification.c']
    },
    'nthook-entry': {
        worker: true, unitComponent: 'nthook-dll', target: 'nthook-entry-test.exe',
        after: ['src/nthook-dll/entry.c', 'src/lib-win32/process-hook/helper.c',
            'src/lib-win32/process-hook/helper_interface.h', 'test/lib-win32/process-hook/helper_fixture.c',
            'test/lib-win32/process-hook/helper_fixture_interface.h',
            'test/nthook-dll/entry_test.c'],
        cases: [one('nthook-entry-test', ['PASS NTHOOK entry decisions and passive helper admission'])]
    },
    'vdmredir-dll-entry': {
        unitComponent: 'vdmredir-dll',
        cases: [one('vdmredir-dll-entry', [/VDMREDIR_DLL_ENTRY_PASS/], {
            source: 'test/vdmredir-dll/dll_entry_test.c'
        })],
        after: ['src/vdmredir-dll/mvdm_redirector_dll_entry.c']
    },
    'w9xfat-provider-unit': {
        unitComponent: 'addon',
        cases: [one('w9xfat-provider-unit', [/PASS: provider drive enumeration, in-memory boot read\/write, session reset and release/,
            /failed scan rollback, oversize rejection/, /mapped sector write\/readback/], {
            args: () => ['--unit'], source: 'test/addon/win9x-drv/w9xfat/dll/fat-addon-contract.c'
        })],
        after: ['src/addon/win9x-drv/w9xfat/dll/w9xfat.c']
    },
    'softpc-sync': {
        worker: true, unitComponent: 'lib', target: 'softpc-sync-test.exe',
        after: ['src/lib/base/sync.c', 'src/lib/base/win32/sync.c',
            'test/support/shared-kvm/sync-test.c'],
        cases: [one('softpc-sync-test',
            ['PASS SoftPC event reset modes, wait order and task cancellation'])]
    },
    'worker-base-input-watch': {
        worker: true, unitComponent: 'worker-base', target: 'worker-base-input-watch-test.exe',
        cases: [one('worker-base-input-watch-test', [/PASS shared input watcher: \d+ assertions/], {
            source: 'test/worker-base/input_watch_test.c'
        })],
        after: ['src/worker-base/input_watch.c']
    },
    'worker-task-observation': {
        worker: true, unitComponent: 'ntvdm-exe', arches: ['x86', 'x64'],
        target: 'worker-task-observation-test.exe', timeout: 20000,
        cases: [one('worker-task-observation-test', ['PASS copied ordered outbox'], {
            source: 'test/ntvdm-exe/softpc/task_observation_test.c'
        })]
    },
    'ntcon-local-input': {
        unitComponent: 'ntcon-exe', arches: ['x86', 'x64'],
        productGraph: {x86: 'worker', x64: 'frontend'}, target: 'ntcon-local-input-unit-fixtures',
        cases: [
            one('frontend-session-arguments-test', [/session arguments: [1-9]\d* checks, 0 failures/], {
                source: 'test/ntcon-exe/session_arguments_test.c'
            }),
            one('frontend-window-mouse-test', ['PASS DOS mouse converter'], {
                source: 'test/ntcon-exe/frontend_window_mouse_test.c'
            })
        ]
    },
    'ntcon-window-units': {
        unitComponent: 'ntcon-exe', arches: ['x86', 'x64'],
        productGraph: { x86: 'worker', x64: 'frontend' }, target: 'ntcon-window-unit-fixtures',
        cases: [
            one('frontend-window-library-test', ['PASS frontend frames:', 'PASS native 160-column text'],
                { source: 'test/ntcon-exe/frontend_window_library_test.c' }),
            one('frontend-window-keyboard-test', ['PASS input reset:', 'PASS failed sink does not commit press/release',
                'PASS unified text dispatch:'],
                { source: 'test/ntcon-exe/frontend_window_keyboard_test.c' })
        ]
    },
    'ntcon-cursor-projection': {
        kind: 'host-integration', integrationComponent: 'ntcon-exe', arches: ['x64'], productGraph: {x64: 'frontend'},
        target: 'console-frame-failure-test.exe',
        cases: [one('console-frame-failure-test', ['private Console handoff exit=0'], {
            args: cwd => ['--cursor-projection', path.join(cwd, 'cursor.txt')],
            source: 'test/integration/ntcon/console_frame_failure_test.c'
        })]
    },
    'ntcon-dispatch': {
        unitComponent: 'ntcon-exe', arches: ['x86', 'x64'],
        productGraph: {x86: 'worker', x64: 'frontend'}, target: 'ntcon-dispatch-unit-fixtures',
        cases: [
            one('console-video-test', ['PASS production dispatcher: copied frame chunks'], {
                source: 'test/ntcon-exe/console_video_test.c'
            }),
            one('console-pointer-contract-test', ['PASS: retired opcodes rejected and production keyboard layout errors propagated'], {
                source: 'test/ntcon-exe/console_pointer_dispatch_test.c'
            })
        ]
    },
    'ntmon-layout-logic': {
        unitComponent: 'ntmon-exe', arches: ['x86', 'x64'],
        productGraph: {x86: 'worker', x64: 'monitor'}, target: 'monitor-layout-test.exe',
        cases: [one('monitor-layout-test', ['PASS monitor logic','PASS monitor input-mode restoration cases=6 ESC/read-failure/wait-failure'], {
            args: () => ['--logic'], source: 'test/ntmon-exe/monitor_layout_test.c'
        })]
    },
    'ntvwm-execution-lifetime': {
        worker: true, unitComponent: 'ntvwm-exe', arches: ['x64'], target: 'ntvwm-execution-lifetime-test.exe',
        cases: [one('ntvwm-execution-lifetime-test', [/^NTVWM-REQUEST-LIFETIME checks=[1-9]\d* failures=0 /m], {
            source: 'test/ntvwm-exe/execution_lifetime_test.c'
        })]
    },
    'ntvwm-next-command': {
        worker: true, unitComponent: 'ntvwm-exe', arches: ['x86', 'x64'],
        target: 'ntvwm-next-command-test.exe',
        cases: [one('ntvwm-next-command-test', ['PASS ntvwm get-next command ownership'], {
            source: 'test/ntvwm-exe/next_command_test.c'
        })]
    },
    'wow-compat-worker-contracts': {
        worker: true, unitComponent: 'compat', cases: [
            one('wow-shared-clock-test', [/WOW_SHARED_CLOCK_PASS checks=[1-9]\d*/], {
                source: 'test/compat/wow/shared_clock_test.c'
            }),
            one('base-dispatch-test', ['PASS seven same-thread BASE callbacks'], {
                source: 'test/compat/base/dispatch_test.c'
            })
        ],
        after: ['src/compat/wow/wow_shared_clock_interface.h', 'src/compat/base/launch_dispatch.c']
    },
    'softpc-firmware-resource-fixture': {
        unitComponent: 'compat', arches: ['x86', 'x64'],
        cases: [one('softpc-firmware-resource-fixture', ['PASS absent firmware'], {
            source: 'test/compat/worker/softpc_firmware_resource_fixture.c'
        })],
        after: ['src/compat/worker/firmware.c']
    },
    'softpc-wow-boot-environment-fixture': {
        unitComponent: 'compat', arches: ['x86', 'x64'],
        cases: [one('softpc-wow-boot-environment-fixture', ['WOW-BOOT-ENVIRONMENT-PASS'], {
            source: 'test/compat/guest-fs/softpc_wow_boot_environment_fixture.c',
            args: (_, image) => [path.dirname(path.dirname(image))]
        })],
        after: ['src/compat/guest-fs/guest_environment.c', 'src/compat/guest-fs/roots.c']
    },
    'software-video-publisher': {
        unitComponent: 'compat', arches: ['x86', 'x64'], timeout: 30000,
        cases: [one('software-video-publisher', ['PASS production publisher:',
            'PASS dirty epoch: 32 signals, one wake, explicit frame and dirty capture delivered'], {
            source: 'test/compat/console/software_video_publisher_test.c'
        })],
        after: ['src/compat/console/publication.c']
    },
    'physical-mapping-units': {
        unitComponent: 'compat', arches: ['x86', 'x64'], cases: [
            one('physical-mapping-contract', ['NATIVE_EMS aliases=2 owners=2', 'NATIVE_MAPPING_MODEL owners=2',
                'EMS lifecycle: cycles=32 zero_bytes=524288'], { source: 'test/compat/guest-memory/physical_mapping_test.c' }),
            one('physical-mapping-lifetime', ['NATIVE_MAPPING_LIFETIME allocation_failures=2'], {
                source: 'test/compat/guest-memory/physical_mapping_lifetime_test.c'
            })
        ],
        after: ['src/compat/guest-memory/arena.c', 'src/compat/worker/host_context.c', 'test/compat/guest-memory/physical_mapping_fixture.h']
    },
    'rtl-counted-oem': {
        unitComponent: 'compat', arches: ['x86', 'x64'],
        cases: [one('rtl-counted-oem', ['PASS XP NULL/empty/nonempty', 'PASS counted OEM bytes',
            'PASS thread-local TEB and cold/warm last error'], { source: 'test/compat/guest-fs/rtl_counted_oem_test.c' })],
        after: ['src/compat/runtime/guest_threads.c']
    },
    'base-console-handle-contract': {
        unitComponent: 'compat', arches: ['x86', 'x64'],
        cases: [one('base-console-handle-contract', ['PASS: XP console mask'], {
            source: 'test/compat/base/handle_test.c'
        })],
        after: ['src/compat/base/launch_dispatch.c']
    },
    'compat-worker-units': {
        worker: true, unitComponent: 'compat', cases: [
            one('console-bitmap-test', ['PASS local packed bitmap/palette'], {
                source: 'test/compat/console/bitmap_test.c'
            }),
            one('guest-environment-test', ['GUEST-ENVIRONMENT-ROOT-PASS'], {
                source: 'test/compat/guest-fs/guest_environment_test.c'
            }),
            one('keyboard-origin-test', ['PASS serial overflow refusal and empty reset'], {
                source: 'test/compat/console/keyboard_origin_test.c'
            }),
            one('ntioapi-completion-test', [/ntioapi completion: \d+ checks, 0 failures/], {
                source: 'test/compat/xp-abi/ntioapi_completion_test.c', args: (_, image) => [path.dirname(image)]
            }),
            one('common-system-root-test', ['COMMON-SYSTEM-ROOT-PASS'], {
                source: 'test/compat/guest-fs/system_root_test.c', args: (_, image) => [path.dirname(path.dirname(image))]
            }),
            one('v7-pointer-test', ['PASS V7 AND/XOR'], {
                source: 'test/compat/console/v7_pointer_test.c'
            })
        ],
        after: ['src/compat/console/dib.c', 'src/compat/guest-fs/guest_environment.c',
            'src/compat/console/keyboard.c', 'src/compat/xp-abi/ntioapi.h',
            'src/compat/guest-fs/roots.c', 'src/compat/console/console_window.c']
    },
    'ntioapi_native_fixture': {
        unitComponent: 'compat', arches: ['x86', 'x64'],
        cases: [one('ntioapi_native_fixture', [], { source: 'test/compat/xp-abi/ntioapi_native_test.c' })],
        after: ['src/compat/xp-abi/ntioapi.h', 'src/compat/guest-fs/guest_file_nt.c']
    },
    'application-search-test': {
        target: 'lib-win32-test-process-image-application-search',
        unitComponent: 'lib-win32', arches: ['x86', 'x64'],
        cases: [one('lib-win32-test-process-image-application-search', ['APPLICATION-SEARCH-PASS'], {
            name: 'application-search-test',
            source: 'test/lib-win32/process-image/application_search_test.c'
        })],
        after: ['src/lib-win32/process-image/application_search.c', 'src/lib-win32/process-image/application.c']
    },
    'common-base-srv-protocol': {
        worker: true, target: 'common-base-srv-protocol-fixtures', unitComponent: 'common',
        cases: [one('common-base-srv-base-command-test', ['PASS: typed Check fields', 'PASS: typed Get capacities'], {
            source: 'test/common/base-srv/base_command_test.c',
            map: [
                /_common_base_srv_decode_check_command\s+.*common-base-srv-bindings:command\.obj/,
                /_common_base_srv_prepare_get_command\s+.*common-base-srv-bindings:command\.obj/,
                /_common_base_srv_apply_get_command\s+.*common-base-srv-bindings:command\.obj/
            ]
        })]
    },
    'common-rpc-unit-fixtures': {
        worker: true, unitComponent: 'common',
        cases: [
            one('common-base-srv-frontend-client-test', [/PASS common frontend-control RPC \d+ checks 0 failures/], {
                source: 'test/common/base-srv/frontend_client_test.c'
            }),
            one('common-rpc-management-test', [/common-management: \d+ checks, 0 failures/], {
                source: 'test/common/rpc/management_test.c'
            }),
            one('common-base-srv-native-submit-test', ['PASS client-only RPC submission'], {
                source: 'test/common/base-srv/native_submit_test.c', timeout: 45000
            }),
            one('common-base-srv-native-command-test', [/COMMON-NATIVE-RPC checks=\d+ failures=0/], {
                source: 'test/common/base-srv/native_command_test.c'
            }),
            one('common-base-srv-worker-control-test', [/PASS common worker-control RPC \d+ checks 0 failures/], {
                source: 'test/common/base-srv/worker_control_test.c'
            })
        ]
    },
    'host-cpu-endian-default': {
        unitComponent: 'mvdm-host', arches: ['x86', 'x64'],
        cases: [one('host-cpu-endian-default', [], {
            source: 'test/mvdm-host/softpc-new/host/inc/host_cpu_endian_test.c'
        })],
        after: ['src/mvdm-host/softpc.new/host/inc/host_cpu.h']
    },
    'base-client-lifetime': {
        worker: true, kind: 'host-integration', integrationComponent: 'ntsrv-exe', target: 'original-server-lifecycle-test.exe',
        cases: [one('original-server-lifecycle-test', [
            'PASS: GetNextVDMCommand wait failure leaves no handle',
            'PASS: original first-VDM, record/command/directory capacity'], {
            shortCwd: true, source: 'test/integration/ntsrv/original_server_lifecycle.c',
            args: out => {
                copyVerifiedGuestArchiveMembers(out, [
                    ['WINNT/SYSTEM32/MEM.EXE', 'MEM.EXE'],
                    ['WIN31/WRITE.EXE', 'system32/WRITE.EXE'],
                    ['WINNT/SYSTEM32/KRNL386.EXE', 'system32/KRNL386.exe']
                ]);
                return [];
            }
        })],
        after: ['src/compat/base/launch_worker.c', 'src/compat/server/server_vdm.c',
            'src/ntsrv-exe/service/base_dispatch.c']
    },
    'system-classifier': {
        productGraph: { x86: 'worker', x64: 'launcher' }, arches: ['x86', 'x64'],
        unitComponent: 'nthook-dll', target: 'system-classifier-test.exe',
        cases: [one('system-classifier-test', ['PASS: system classifier guest formats'], {
            source: 'test/nthook-dll/system_classifier_test.c',
            args: () => ['dos/A.COM', 'dos/B.COM', 'dos/CHECK.COM', 'win16/CARETPRB.EXE']
                .map(name => path.join(repo, 'assets/test', name))
        })],
        after: ['src/nthook-dll/hook_classification.c', 'assets/test/dos/A.COM', 'assets/test/dos/B.COM',
            'assets/test/dos/CHECK.COM', 'assets/test/win16/CARETPRB.EXE', ...archives]
    },
    'keyboard-contracts': {
        unitComponent: 'mvdm-host', cases: [
            one('keyboard_bios_join', [/PASS matching-release/, /PASS subsequent-empty-hardware/],
                { source: 'test/mvdm-host/softpc-new/host/src/keyboard_bios_join_test.c' }),
            one('keyboard_origin_device', [/PASS actual enqueue/, /PASS original suspend reset/],
                { source: 'test/mvdm-host/softpc-new/base/keymouse/keyboard_origin_device_test.c' }),
            one('keyboard_origin_return', [/PASS ignored release/, /PASS failed Console prepend/],
                { source: 'test/mvdm-host/softpc-new/host/src/keyboard_origin_return_test.c' })
        ], after: ['src/mvdm-host/softpc.new/host/src/nt_event.c',
            'src/mvdm-host/softpc.new/base/keymouse/keyba.c', 'src/compat/console/keyboard.c']
    },
    'softpc-text-video': {
        worker: true, unitComponent: 'mvdm-host', target: 'softpc-text-video-test.exe',
        cases: [one('softpc-text-video-test', ['PASS production copy/fonts/split cursor'], {
            source: 'test/mvdm-host/softpc-new/host/src/softpc_text_video_test.c'
        })], after: [host + 'nt_graph.c']
    },
    'v7-graphics': {
        worker: true, unitComponent: 'compat', target: 'v7-graphics-test.exe',
        cases: [one('v7-graphics-test', ['PASS Video7 surface readiness, restoration and batched publication'],
            { source: 'test/compat/console/v7_graphics_test.c' })],
        after: ['src/compat/console/dib.c', 'src/compat/console/vga.c', 'src/compat/console/console_window.c']
    },
    'wow-callback-frame-abi': {
        unitComponent: 'compat',
        cases: [one('wow_callback_frame_abi_test', [
            'WOW_CALLBACK_CONTROL_ABI stack_delta=0', 'WOW_CALLBACK_CONTROL inactive=0 active=7'
        ], { source: 'test/compat/wow/callback_frame_lease_test.c' })],
        after: ['src/compat/wow/callback.c', 'src/compat/xp-abi/wow_callback_frame_lease.h']
    },
    'wow-callback-frame': {
        arches: ['x86', 'x64'], unitComponent: 'compat',
        cases: [one('wow_callback_frame_test', ['WOW_CALLBACK_CONTROL inactive=0 active=7'])],
        after: ['src/compat/wow/callback.c', 'test/compat/wow/callback_frame_lease_test.c',
            'src/compat/xp-abi/wow_callback_frame_lease.h']
    },
    'guest-memory': {
        arches: ['x86', 'x64'], cases: [
            one('guest_memory_lease_boundary_test', [], { unitComponent: 'compat',
                source: 'test/compat/guest-memory/guest_memory_lease_boundary_test.c' }),
            one('guest_memory_lease_test', [], { unitComponent: 'ntvdm-exe',
                source: 'test/ntvdm-exe/session/guest_memory_lease_test.c' }),
            one('guest_memory_coordination_test', [], { unitComponent: 'mvdm-host',
                source: 'test/mvdm-host/softpc-new/base/ccpu386/guest_memory_coordination_test.c' }),
            one('dem_handle_io_test', ['DEM_HANDLE_IO cases=22 failures=0'], { unitComponent: 'mvdm-host',
                source: 'test/mvdm-host/dos/dem/dem_handle_io_test.c' }),
            one('guest_location_test', [], { unitComponent: 'mvdm-host',
                source: 'test/mvdm-host/softpc-new/base/ccpu386/guest_location_test.c' })
        ], after: ['src/compat/guest-memory/lease.c', 'src/compat/guest-memory/address.c',
            'src/ntvdm-exe/session/session.c', 'src/compat/worker/host_context.c', 'test/support/guest_memory_provider.h']
    }
};
if (spc486) {
    profiles['ccpu-spc486'] = {
        worker: true, unitComponent: 'mvdm-host', timeout: 15000,
        cases: [one('ccpu-spc486', ['CCPU_SPC486_PASS instructions=18 reset=1 cr0=1 bios=1 segment=1 wp_transition=1',
            'CCPU_SPC486_CONTROL_PASS cr3=1 ac_roundtrip=2 segment_registers=3',
            'CCPU_SPC486_BOUNDARY_PASS accessors=7 privileged_denials=3'], {
            source: 'test/mvdm-host/softpc-new/base/ccpu386/ccpu_spc486_test.c',
            map: [mapOwner('c_cpu_simulate', 'c_main.obj'),
                mapOwner('BSWAP', 'bswap.obj'), mapOwner('CMPXCHG32', 'cmpxchg.obj'),
                mapOwner('XADD', 'xadd.obj'), mapOwner('cassette_io', 'tape_io.obj'),
                mapOwner('MOV_CR', 'mov.obj'), mapOwner('lin2phy', 'c_tlb.obj')]
        })]
    };
}
// Private, zero-argument fixtures with no process-wide state or exit contract.
// Keep a single owner level and architecture per lease, in declaration order.
const moduleSuites = new Set([
    'original-mouse-units', 'physical-mapping-units', 'keyboard-contracts',
    'console-snapshot-test', 'ntvwm-carrier-order', 'console-input-batch',
    'vdm-control-unit', 'host-cpu-endian-default', 'timer-service-order',
    'dos-find-layout-unit', 'standalone-cleanup', 'wow-callback-frame-abi',
    'softpc-firmware-resource-fixture', 'guest-memory', 'blocked-video-tick',
    'vga-mode-contract', 'dpmi-buffer-state', 'redirector-guest-copy',
    'xms-startup', 'xms-mapped', 'clipboard-epoch', 'wow-message-transaction',
    'mouse-callback-reentry', 'input-milestone-test', 'thread-join-units',
    'package-layout-fixture', 'serial-provider-units', 'suballoc-lifecycle',
    'thread-lifecycle', 'redirector-lifecycle', 'wow-thunk-nls', 'software-video-publisher',
    'rtl-counted-oem', 'ntioapi_native_fixture', 'wow-callback-frame',
    'wow-environment-clone', 'vdmredir-dll-entry'
]);

const workerModules = new Set(fs.readFileSync(path.join(repo, 'test/support/unit/worker-modules.txt'), 'utf8').trim().split(/\r?\n/));

function hostBatches(jobs) {
    const batches = [], open = new Map();
    for (const job of jobs) {
        const {profile,arch} = job;
        const rank = Math.min(...profile.cases.map(item => unitLayer(component(profile,item))));
        const key = [arch, rank, productGraph(profile, arch), profile.timeout].join(':');
        let batch = profile.modules && open.get(key);
        if (!batch) {
            batch = {rank, count:0, members:[], resource:profile.batch ?? job.name};
            batches.push(batch);
            if (profile.modules) open.set(key,batch);
        }
        batch.members.push(job);
        batch.count += profile.batch ? 1 : profile.cases.length;
    }
    return batches;
}

const family = ['redirector-lifecycle', 'command-redirection', 'redirector-guest-copy', 'redirector-providers'];
const component = (profile, item) => item.unitComponent ?? profile.unitComponent ?? profile.integrationComponent;
const productGraph = (profile, arch) => profile.productGraph?.[arch] ?? (profile.worker ? 'worker' : undefined);
const duration = tick => Math.round(performance.now() - tick);

function digest(file, cache) {
    if (!cache) return hashFile(file);
    if (!cache.has(file)) cache.set(file, hashFile(file));
    return cache.get(file);
}
function hashes(files, cache) {
    return [...new Set(files.map(file => path.resolve(repo, file)))].map(file =>
        ({path: file, sha256: digest(file, cache)}));
}
function checkFrozen(files) {
    for (const file of files) assert.equal(hashFile(file.path), file.sha256, 'Input drift: ' + file.path);
}
async function runSuite({name, profile, arch, separate, frozen, group}, root, WorkerBuild, timings) {
    const out = separate ? timings.unit ? root + '-' + arch : path.join(root, arch) : root;
    const shared = new Set(timings.shared?.filter(row => row.suite === name).map(row => row.case));
    const artifacts = new Set([...(profile.artifacts ?? []), ...profile.cases.flatMap(item => item.artifacts ?? [])]);
    if (!timings.unit && out !== root) fs.mkdirSync(out);
    const product = productGraph(profile, arch);
    const cache = (profile.prebuilt || profile.workerBuild) && WorkerBuild ? fs.realpathSync(WorkerBuild)
        : product ? unitProductRoot(arch) + '/' + product : 'build/.ninja/fixtures-' + arch;
    if (WorkerBuild && profile.workerBuild) {
        const begin = performance.now();
        const logs = { stdout: path.join(out, 'build.log'), stderr: path.join(out, 'build.err') };
        const build = await buildFixture([arch, name, cache], logs);
        timings.builds.push({ architecture: arch, targets: [name], elapsedMs: duration(begin), ...build });
        assert.equal(build.exit, 0, 'Build failed: ' + name + '/' + arch);
    }
    // Generated headers and source fragments are inputs to hash, not runtime dependencies.
    if (!timings.unit) for (const artifact of artifacts)
        fs.copyFileSync(path.resolve(repo, cache, artifact), path.join(out, artifact));
    const inputs = [...(profile.after ?? []), ...Array.from(artifacts, file => path.resolve(repo, cache, file))];
    if (profile.binding && arch === 'x86') inputs.push(cache + '/obj/compat/' + profile.binding + '.obj');
    if (name === 'oem-bounded-units') inputs.push(worker + (profile.modules
        ? '/ctest-oemuni-pif-caller-fixture.dll' : '/oemuni-pif-caller-fixture.exe'));
    if (name === 'command-redirection') inputs.push(path.resolve(repo, cache, 'obj/command/cmdredir.obj'));
    if (name === 'guest-memory') inputs.push(cache + '/guest-memory-coordination.c', cache + '/dem-handle-io.inc', 'src/mvdm-host/dos/dem/demhndl.c');
    if (profile.redirector) {
        const source = JSON.parse(fs.readFileSync(path.join(repo, cache, 'source-manifest.json'), 'utf8').replace(/^\uFEFF/, ''));
        inputs.push(...source.sources.filter(({ object }) =>
            object.startsWith('obj/tests/redirector/')).map(({ path }) => path));
    }
    const after = hashes([runner, ...inputs], timings.built);
    if (!timings.unit) writeJson(path.join(out, 'inputs.json'), [...frozen, ...after]);
    const runs = [];
    const env = profile.env ? {...timings.env, ...profile.env} : timings.env;
    const logical = profile.executions && new Map(profile.cases.map(item => [item.name ?? item.image, item]));
    function contract(item, args) {
        const expected = item.markers.map(String);
        if (item.check) expected.push(item.check.name || 'custom check');
        return {
            input: [item.image, ...args, item.source].filter(value => value != null).join(' '),
            fault: [name + '/' + (item.name ?? item.image), 'exit != ' + (item.exit ?? 0),
                ...expected.map(marker => 'missing ' + marker)].join(' | ')
        };
    }
    // Only reuse a pre-run identity if the suite checks it again after execution.
    const identities = timings.unit ? group?.identities ?? new Map() : undefined;
    if (identities) {
        for (const file of frozen) identities.set(file.path, file.sha256);
        if (profile.freezeAfterBuild) for (const file of after) identities.set(file.path, file.sha256);
    }
    for (const item of profile.batch ?? profile.executions?.(profile.cases) ?? profile.cases) {
        const label = item.name ?? item.image;
        const origin = path.resolve(repo, cache, profile.modules?.has(item) ? 'ctest-' + item.image + '.dll' : item.image + '.exe');
        if (timings.unit) assert(!item.copy && !item.localTemp && !item.shortCwd, 'Unit workspace: ' + name);
        const image = item.copy ? path.join(out, path.basename(origin)) : origin;
        if (item.copy && !shared.has(label)) {
            checkedPath(out, { buildOnly: true, mkdir: true });
            fs.copyFileSync(origin, image);
        }
        if (item.map || item.copyMap) {
            if (item.copy && !timings.unit) fs.copyFileSync(origin + '.map', image + '.map');
            const map = fs.readFileSync(origin + '.map', 'utf8');
            for (const owner of item.map ?? []) assert.match(map, owner, 'Link owner missing: ' + item.image);
        }
        if (shared.has(label)) continue;
        const capture = timings.unit ? {} : undefined;
        const stdout = capture ? undefined : path.join(out, label + '.stdout.txt');
        const stderr = capture ? undefined : path.join(out, label + '.stderr.txt');
        // BaseCheckVDM accepts a DOS cwd of at most 64 bytes. Keep logs in out.
        const work = item.shortCwd ? scratchDirectory('bc', shortScratch) : timings.unit ? timings.cwd : out;
        let result, args;
        const begin = performance.now();
        try {
            args = item.args?.(work, image) ?? [];
            const pending = timings.pending;
            if (pending) Object.assign(pending, {name, arch, image, args, work, capture, frozen, after});
            if (profile.modules?.has(item)) {
                result = timings.results.get(item);
                Object.assign(capture, {stdout:result.stdout, stderr:result.stderr.replace(/\r?\n$/, '')});
            } else result = await runOwned(image, args, { cwd: work, stdout, stderr, capture,
                onSpawn: pending && (pid => { pending.pid = pid; }),
                timeout: item.timeout ?? profile.timeout ?? 10000,
                env: item.localTemp ? {...env, TEMP: out, TMP: out} : env });
        } finally {
            if (item.shortCwd) fs.rmSync(work, { recursive: true });
        }
        const timing = { suite: name, case: label, architecture: arch, component: component(profile, item),
            ...contract(item, args),
            pid: result.pid, elapsedMs: result.elapsedMs ?? duration(begin), exit: result.exit, expectedExit: item.exit ?? 0, passed: false };
        timings.cases.push(timing);
        const output = capture?.stdout ?? fs.readFileSync(stdout, 'utf8');
        const error = capture?.stderr ?? fs.readFileSync(stderr, 'utf8');
        const witness = output + error;
        if (result.exit !== timing.expectedExit)
            assert.fail(`${name} unexpected exit: ${label} (${result.exit}, expected ${timing.expectedExit})\n${witness.slice(-4096)}`);
        let folded;
        for (const marker of item.markers) {
            if (typeof marker === 'string') assert((folded ??= witness.toLowerCase()).includes(marker.toLowerCase()), 'Missing witness: ' + marker);
            else assert.match(witness, marker);
        }
        item.check?.(witness);
        const source = item.source && path.resolve(repo, item.source);
        const sources = source ? [{path: source, sha256: digest(source, identities)}] : [];
        runs.push({ ...result, name: label, image, sha256: item.copy ? hashFile(image) : digest(image, identities), sources });
        if (item.measurements) {
            const measurements = item.measurements(output, error);
            timings.cases.pop();
            for (const row of measurements) {
                const selected = logical.get(row.case);
                timings.cases.push({...timing, ...row, ...contract(selected, selected.args()), passed: true});
            }
        } else timing.passed = true;
        if (output && !timings.unit) process.stdout.write(output);
    }
    // Grouped readers share identities until their final lease completes.
    if (!group) {
        checkFrozen(frozen);
        if (profile.freezeAfterBuild) checkFrozen(after);
    }
    const row = { suite: name, architecture: arch, exit: 0, runs };
    if (timings.unit) row.inputs = [...frozen, ...after];
    else writeJson(path.join(out, 'result.json'), row);
    if (!timings.unit) console.log('PASS ' + name + ' ' + arch);
    return row;
}

export function prepareHost({ Suite, OutputRoot, Architecture, BuildRoot, WorkerBuild, plan, memory = false, cwd }) {
    const requested = [...new Set(Suite.split(',').map(name =>
        name === 'redirector-capacity' ? 'redirector-guest-copy' : name))];
    const integration = Suite === 'L1' || Suite === 'L2';
    const cpuUnits = Suite === 'cpu-units' || (integration && Boolean(plan));
    const managed = Suite === 'audited-units' || cpuUnits || integration;
    assert(managed || Suite === 'all' || Suite === 'redirector-family' || requested.every(name => Object.hasOwn(profiles, name)),
        'Unknown fixture suite: ' + Suite);
    assert(!Architecture || (requested.every(name => ['guest-memory', 'blocked-video-tick', 'thread-lifecycle'].includes(name)) &&
        ['x86', 'x64'].includes(Architecture)), 'Architecture applies to guest-memory, blocked-video-tick or thread-lifecycle');
    assert(!WorkerBuild || requested.every(name => profiles[name]?.prebuilt || profiles[name]?.workerBuild),
        'WorkerBuild applies to CCPU and command-redirection fixtures');
    const defaultRoot = Suite === 'pm-entry-contract' ? path.join(process.env.NTVDM_TEMP,'current/M0-T422/S2/pm-entry-contract')
        : Suite === 'guest-memory' ? path.join(process.env.NTVDM_TEMP,'current/M0-T430/S6/lease') : undefined;
    assert(!(OutputRoot && BuildRoot) && (OutputRoot || BuildRoot || defaultRoot), 'Expected a fresh output root');
    assert.equal(cpuUnits, Boolean(plan), 'CPU replay requires the primary selection');
    const names = Suite === 'L2' ? [] : managed ? plan ? Object.keys(plan).filter(name => Object.hasOwn(profiles, name)) : Object.keys(profiles)
        : Suite === 'all' ? Object.keys(profiles) : Suite === 'redirector-family' ? family : requested;
    const destination = cwd ? OutputRoot : freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot ?? BuildRoot ?? defaultRoot)]);
    const rows = [];
    const timings = { cpuProfile: unitCpuProfile(), builds: [], cases: [] };
    const start = performance.now();
    const unit = managed && !integration;
    const beforeBuild = unit ? new Map() : undefined;
    const selections = names.flatMap(name => {
        const entireProfile = profiles[name];
        const cases = managed ? entireProfile.cases.filter(item =>
            fixtureSelected(integration, item.kind ?? entireProfile.kind,
                item.unitComponent ?? entireProfile.unitComponent, includesOwner) &&
            (!plan || plan[name].includes(item.name ?? item.image))) : entireProfile.cases;
        if (managed && !cases.length) return [];
        const arches = plan ? ['x86'] : Architecture ? [Architecture] : entireProfile.arches ?? ['x86'];
        return arches.map(arch => {
            const graph = productGraph(entireProfile, arch);
            // A resource lookup through GetModuleHandle(NULL) needs its own EXE,
            // even alongside otherwise batchable members of the same suite.
            const modules = new Set(unit && memory ? cases.filter(item => graph === 'worker' && arch === 'x86'
                ? workerModules.has(item.image) : moduleSuites.has(name)) : []);
            const profile = {...entireProfile, cases, modules: modules.size ? modules : null};
            const targets = modules.size ? cases.map(item => modules.has(item) ? 'unit-' + item.image : item.image + '.exe')
                : profile.binding && arch === 'x86' ? [name + '.exe']
                : integration && profile.integrationTarget ? [profile.integrationTarget]
                : cases.length === entireProfile.cases.length ? [profile.target ?? name]
                : cases.map(item => item.image + (plan || profile.worker ? '.exe' : ''));
            return {name, profile, targets, arch, separate: arches.length > 1,
                frozen: hashes(profile.before?.(arch) ?? [], beforeBuild)};
        });
    });
    if (managed) {
        timings.selectedCases = selections.flatMap(({name, profile, arch}) => profile.cases.map(item => ({
            suite: name, case: item.name ?? item.image, component: component(profile, item), architecture: arch,
            workerImage: productGraph(profile, arch) === 'worker' ? item.image : undefined,
            workerModule: profile.modules?.has(item) && productGraph(profile, arch) === 'worker'
        })));
        assert(integration || timings.selectedCases.length, 'No audited host units were selected');
    }
    if (Suite === 'audited-units') {
        timings.outsideSelection = [];
        for (const [suite, profile] of Object.entries(profiles)) {
            for (const item of profile.cases) {
                const unit = item.unitComponent ?? profile.unitComponent;
                const kind = item.kind ?? profile.kind;
                assert(Boolean(unit) !== hostFixture(kind), 'Expected one execution class: ' + suite + '/' + item.image);
                if (!unit) timings.outsideSelection.push({suite, case: item.name ?? item.image, kind});
                else assert(!item.source?.startsWith('test/integration/'), 'Integration fixture in unit selection: ' + item.source);
            }
        }
    }

    timings.preparationMs = duration(start);

    const targets = selections.flatMap(({targets, profile, arch}) =>
        targets.map(target => ({architecture: arch, graph: productGraph(profile, arch) ?? 'fixtures', target})));
    if (selections.some(row => row.name === 'system-classifier')) verifyClassifierMedia();
    return {targets, timings, execute};

    async function execute(build, schedule) {
        try {
            if (!WorkerBuild && build && (!unit || buildTestInputs)) await build(targets, destination, timings.builds);
            if (unit && buildTestInputs) return;
            if (managed && selections.length) {
                const ninja = fs.readFileSync(path.join(repo, worker, 'build.ninja'));
                // A linked worker can still use the process console instead of NTCON.
                const text = ninja.toString();
                const rules = text.split(/^build /m);
                for (const [name, define] of [['nt_hosts', 'MVDM_OPEN_CONSOLE'],
                    ['nt_graph', 'MVDM_GRAPHICS_CONSOLE'], ['nt_mem', 'CCPU_HOST_ALLOCATOR']]) {
                    const rule = rules.find(text => text.startsWith('CMakeFiles\\unit_obj_host_' + name + '_obj.dir\\'));
                    const flags = /^  FLAGS = (.*)$/m.exec(rule ?? '')?.[1];
                    assert(flags?.split(' ').includes('/D' + define), name + ' missing /D' + define);
                }
                timings.cpuInputs = {worker, flags: verifyCpuCompileProfile(text, unitCpuProfile()),
                    ninjaSha256: hashBytes(ninja)};
            }
            // Share the completed build's inputs across both architectures for this job only.
            const built = unit ? new Map() : undefined;
            const runnerInputs = unit ? hashes([runner], built) : undefined;
            const env = {...process.env};
            const jobs = selections.flatMap(run => {
                const {profile} = run;
                if (profile.modules && (profile.cases.some(item => item.timeout) ||
                    new Set(profile.cases.map(item => unitLayer(component(profile, item)))).size > 1)) {
                    assert(!profile.executions);
                    return profile.cases.map(item => ({...run, profile: {...profile, cases: [item], timeout:item.timeout ?? profile.timeout}}));
                }
                if (!unit || !schedule || !profile.independentProcesses) return [run];
                // Only process-local fixtures with no files in the working
                // directory opt in. Each row keeps its own result and lease.
                assert(!profile.artifacts && !profile.cases.some(item =>
                    item.copy || item.artifacts || item.localTemp || item.shortCwd));
                run.group = {identities: new Map()};
                return (profile.executions?.(profile.cases) ?? profile.cases).map(item =>
                    ({...run, profile: {...profile, batch: [item]}}));
            });
            const collected = jobs.map(() => []);
            const position = new Map(jobs.map((job,index) => [job,index]));
            let saved = 0;
            await runCaseLanes(hostBatches(jobs), batch => schedule && batch.resource, [], async ({members}) => {
                let results;
                if (members[0].profile.modules) {
                    const {profile, arch} = members[0];
                    const dir = path.join(repo, productGraph(profile, arch) === 'worker'
                        ? unitProductRoot(arch) + '/worker' : 'build/.ninja/fixtures-' + arch);
                    const items = members.flatMap(({name, profile}) => profile.cases.filter(item =>
                        profile.modules.has(item) && !timings.shared?.some(row => row.suite === name && row.case === (item.name ?? item.image))));
                    const commands = items.map(item => {
                        assert(!item.exit && !item.localTemp && !item.copy);
                        return {name:item.image, module:'ctest-' + item.image + '.dll',
                            command:[path.join(dir,item.image + '.exe'), ...(item.args?.() ?? [])]};
                    });
                    const output = commands.length ? await runModuleBatch(dir, commands,
                        {env,cwd,timeout:profile.timeout ?? 10000}) : [];
                    results = new Map(items.map((item,index) => [item,output[index]]));
                    saved += Math.max(0, items.length - 1);
                }
                for (const run of members) {
                    const i = position.get(run);
                    const root = jobs.length > 1 ? path.join(destination, run.name) : destination;
                    if (!unit && root !== destination && !fs.existsSync(root)) fs.mkdirSync(root);
                    const pending = memory ? rows[i] = {} : undefined;
                    rows[i] = await runSuite(run, root, WorkerBuild, {
                        builds: timings.builds, cases:collected[i], shared:timings.shared,
                        unit, built, env, pending, results, cwd:cwd ?? destination
                    });
                }
            }, schedule, batch => unitPriority(batch.rank, batch.count));
            timings.cases.push(...collected.flat());
            for (const { group } of selections) {
                if (group) checkFrozen(Array.from(group.identities, ([path, sha256]) => ({path, sha256})));
            }
            if (unit) checkFrozen(runnerInputs);
            timings.processes = rows.reduce((sum, row) => sum + row.runs.length, 0) - saved;
            if (managed) planCases(timings.selectedCases.filter(row => !timings.shared?.includes(row)))(timings.cases);
        } finally {
            if (managed && !integration) timings.evidence = rows;
            if (!memory) writeJson(path.join(destination, 'timings.json'), {...timings, elapsedMs: duration(start)});
        }
        if (!memory) writeJson(path.join(destination, 'suite.json'), { passed: rows.map(({ suite, architecture, runs }) =>
            ({ suite, architecture, nativeRuns: runs.length })) });
    }
}

if (import.meta.main) {
    const options = fixtureOptions(['Suite'],
    ['OutputRoot', 'BuildRoot', 'Architecture', 'WorkerBuild', 'CpuPlan']);
    const plan = options.CpuPlan && JSON.parse(fs.readFileSync(options.CpuPlan, 'utf8'));
    if (plan) assert(Object.keys(plan).every(name => Object.hasOwn(profiles, name)), 'Unknown CPU replay suite');
    const job = prepareHost({...options, plan});
    await job.execute(buildUnitGroups);
}
