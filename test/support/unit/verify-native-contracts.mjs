import { runModuleBatch } from './module-batch.mjs';
import { checkedPath } from '../output-path.mjs';
import { verifyHostManifest } from '../pe-image.mjs';
import { assertWowReplyPayload } from '../wow-reply-payload.mjs';
import { fixtureSelected, hostFixture, planCases, runCaseLanes } from './case-plan.mjs';
import { includesOwner, unitLayer, unitPriority } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { fixtureOptions, freshEvidence, hashBytes, hashFile, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { x87Cases } from './ccpu-x87-cases.mjs';
import { cpuExecution, cpuMatrix } from './ccpu-execution.mjs';
import { buildTestInputs, buildUnitGroups, graphTool, rejectionProof } from './unit-targets.mjs';
import { buildUnitTargets, unitCpuProfile, unitProductRoot } from '../build-targets.mjs';

import { verifyCrtCompat } from '../../lib-win32/crt-compat/verify_crt_compat.mjs';
import { verifyDemSourceContracts } from '../../mvdm-host/dos/verify_dem_source_contracts.mjs';
import { verifyModeswGuards } from '../../mvdm-host/dpmi32/verify_modesw_guards.mjs';
import { verifyWowRegistration } from '../verify-wow32-registration-surface.mjs';
import { verifyMenuWitnesses } from '../../integration/observation/verify-wow-menus.mjs';

const observation = 'test/integration/observation/';
function controlUnit(component, binary, ...markers) {
    return {
        component, testKind: 'unit', cache: 'msvc-x86-release/call-boundaries-native',
        cases: [{ image: 'bin/' + binary, name: 'body', markers }]
    };
}

function vectorRun(image, entries, args, names = entries.map(item => item.name)) {
    return { image, args, measurements(witness) {
        const rows = [...witness.matchAll(/^VECTOR (\S+) us=(\d+)\r?$/gm)];
        assert.equal(rows.length, entries.length);
        let cursor = 0;
        return rows.map((row, i) => {
            const item = entries[i], text = witness.slice(cursor, row.index);
            assert.equal(row[1], names[i]);
            for (const marker of item.markers ?? (item.marker ? [item.marker] : [])) assert.match(text, marker);
            if (item.reject) assert.doesNotMatch(text, item.reject);
            if (item.lineCount) assert.equal([...text.matchAll(/^case=/gm)].length, item.lineCount);
            cursor = row.index + row[0].length;
            return {case: item.name, elapsedMs: Number(row[2]) / 1000};
        });
    }};
}

function vectors(cases) {
    const names = cases.map(item => item.args[0]);
    return [vectorRun(cases[0].image, cases, names, names)];
}

const profiles = {
    'original-dde-data-boundary':
        controlUnit('non-mvdm', 'wow_original_dde_free_fixture', /WOW_ORIGINAL_DDE_FREE_OK/),
    'original-user-capture-boundary':
        controlUnit('non-mvdm', 'wow_user_capture_fixture', /WOW_USER_CAPTURE errors=0 native_conversion=1 concurrent=1/),
    'edit-storage-unit':
        controlUnit('compat', 'wow_edit_storage_fixture', /WOW_EDIT_STORAGE failures=0/),
    'dialog-creation-entry-unit':
        controlUnit('compat', 'wow_dialog_creation_entry_fixture', /dialog-creation-entry failures=0/),
    'dialog-keyboard-boundary':
        controlUnit('compat', 'wow_dialog_keyboard_entry_fixture', /dialog-keyboard-entry failures=0/, /^private_desktop=1$/m),
    'native-control-units': {
        component: 'compat', testKind: 'unit', cache: 'msvc-x86-release/call-boundaries-native',
        targets: ['original-getset-boundary', 'native-control-boundary', 'original-string-boundaries',
            'original-mnemonic-drawing-boundaries', 'original-state-drawing-boundaries',
            'dialog-native-owner-research', 'button-focus-research', 'call-boundaries'],
        cases: [
            ...['dialog_getset_fixture', 'native_controls_fixture', 'control_string_fixture',
                'text_measure_failure_fixture', 'mnemonic_drawing_fixture', 'control_draw_state_fixture',
                'dialog_native_owner_probe'].map(name => ({
                image: 'bin/wow_' + name, name, marker: new RegExp('^PASS wow_' + name + '$', 'm')
            })),
            { image: 'bin/wow_edit_call_fixture', name: 'edit-call', marker: /^PASS legacy & reentrant destroy$/m },
            { image: 'bin/wow_button_focus_service_probe', name: 'button-focus', separateProcess: true, unitTarget: 'button-focus-research', env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1' },
                markers: [/^private_desktop=1$/m, /^button_focus_service failures=0$/m] }
        ]
    },
    'control-fnid-boundary':
        controlUnit('wow32-dll', 'wow_control_fnid_fixture', /WOW_CONTROL_CLASS errors=0 native_atoms=1/),
    'crt-runtime-unit': {
        target: 'lib-win32-test-crt-compat-contracts', audit: verifyCrtCompat, inOutput: true,
        component: 'lib-win32', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: ['production', 'standalone'].map(provider => ({
            image: 'tests/crt/' + provider, name: provider === 'production' ? 'format-scan' : 'format-scan-standalone',
            marker: /PASS CRT compatibility formatting, scanning and failure/
        }))
    },
    'dem-source-contracts': {
        component: 'mvdm-host', worker: true, cases: [], target: 'source-manifest.json', audit: verifyDemSourceContracts
    },
    'modesw-guards': {
        component: 'mvdm-host', worker: true, cases: [],
        targets: ['modesw-guard-1', 'modesw-guard-2'], audit: verifyModeswGuards
    },
    'ccpu-abi': {
        component: 'mvdm-host', worker: true, testKind: 'unit',
        targets: ['ccpu-leaf', 'ccpu-neg64', 'native-int-prefix', 'softpc-provider-units'], inOutput: true,
        cases: [{ image: 'native-int-prefix', count: [/^case=\d+ exception=/gm, 5] }],
        audit: () => ({
            'ccpu-leaf-negative': /ccpu_leaf_declarations\.c\(.*C4113.*differs in parameter lists/i,
            'ccpu-neg64-negative': /ccpu_neg64_test\.c\(.*C4113.*differs in parameter lists/i,
            ...Object.fromEntries(['gfi', 'ios', 'keycode', 'niddb', 'nls', 'qevnt', 'umb', 'vdd']
                .map(name => ['softpc-' + name + '-negative', new RegExp(name + '_object_contract_fixture\\.c\\(.*C2118')]))
        })
    },
    'softpc-provider-boundaries': {
        component: 'mvdm-host', worker: true, testKind: 'unit', target: 'softpc-provider-units',
        cases: [
            { name: 'keycode-boundary', image: 'keycode-object-contract', args: ['--boundary'],
                marker: /KEYCODE_BOUNDARY expected_rejected=2 actual_rejected=2/ }
        ]
    },
    'wow-def-window-bits-unit': {
        component: 'wow32-dll', testKind: 'unit',
        cache: 'msvc-x86-release/call-boundaries-native',
        cases: [{ image: 'bin/wow_def_window_bits_fixture', name: 'bounded-message-bitmap',
            marker: /WOW_DEF_WINDOW_BITS_BOUNDARY_OK/ }]
    },
    'original-default-messages-unit': {
        component: 'non-mvdm', testKind: 'unit',
        cache: 'msvc-x86-release/call-boundaries-native',
        cases: [{ image: 'bin/wow_default_messages_fixture', name: 'message-table-initialization',
            marker: /default_messages_failures=0/ }]
    },
    'wow-generic-helper-unit': {
        component: 'mvdm-host', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [{ image: 'wow-generic-helper-unit', name: 'calling-convention',
            marker: /generic helper checks: errors=0 exception=1/ }]
    },
    'wow-task-close-result': {
        component: 'wow32-dll', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [
            { image: 'task-close-result', marker: /^WOW_TASK_CLOSE_RESULT .*success-reopen=0\r?$/m },
            { image: 'task-close-result-failures', args: ['--failures'], marker: /^WOW_TASK_CLOSE_FAILURES .*balanced=1\r?$/m }
        ]
    },
    'wow-generic-thunk-unit': {
        component: 'mvdm-host', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [{ image: 'wow-generic-thunk-unit', name: 'argument-order-and-stack',
            marker: /^errors=0\r?$/m }]
    },
    'vjoy-gameport': {
        component: 'mvdm-host', worker: true, testKind: 'unit', cases: [
            { image: 'vjoy-gameport-test', marker: /^VJOY_GAMEPORT_PASS/m }
        ]
    },
    'softpc-observer-error': {
        component: 'compat', testKind: 'unit',
        architectures: ['x86', 'x64'], evidence: true, inOutput: true, timeout: 20000,
        frozenInputs: ['src/compat/worker/mvdm_softpc_observation.c', 'test/support/unit/trace_sink.h', 'test/compat/worker/softpc_observer_error_test.c'],
        executions(cases) {
            if (cases.length < 2) return cases;
            return [{
                image: cases[0].image, args: cases.flatMap(item => item.args),
                measurements(witness) {
                    const lines = witness.trimEnd().split(/\r?\n/);
                    assert.equal(lines.length, cases.length);
                    return cases.map(({ name, marker }, index) => {
                        const line = lines[index];
                        assert.match(line, marker);
                        const [, mode, micros] = line.match(/ mode=(\S+) us=(\d+)$/) ?? [];
                        assert.equal(mode, name);
                        return { case: name, elapsedMs: Number(micros) / 1000 };
                    });
                }
            }];
        },
        cases: ['disabled', 'long', 'missing', 'enabled'].map(mode => {
            const trace = mode === 'missing' ? 'absent/trace.txt' : mode + '.trace';
            return { image: 'softpc-observer-error', name: mode, args: [trace, mode],
                marker: /OBSERVER_LAST_ERROR result=0/ };
        })
    },
    'redirector-async': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        evidence: true, inOutput: true, timeout: 10000,
        cases: [{ image: 'redirector_async_publication_test', name: 'result',
            markers: [/assertions=28 failures=0/, /PASS ended guest memory cannot publish/,
                /PASS failure does not publish later completion words/] }],
        frozenInputs: ['src/compat/redirector/redirector_async.c', 'test/compat/redirector/async_publication_test.c']
    },
    'wow-module-alias': {
        component: 'mvdm-host', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/mvdm-host/wow32/wole2.c', 'test/mvdm-host/wow32/wow_module_alias_fixture.c'],
        generatedInputs: ['module-alias.exe.map'], map: { file: 'module-alias.exe.map' },
        cases: [{ image: 'module-alias', name: 'run',
            marker: /^WOW_MODULE_ALIAS_BOUNDS_AND_LIFETIME_OK\r\n$/ }]
    },
    'wow-callback-abort-ccpu': {
        component: 'mvdm-host', testKind: 'unit',
        worker: true, evidence: true, inOutput: true, timeout: 180000,
        frozenInputs: ['c_main.c', 'c_xtrn.c', 'ntthread.c'].map(file => 'src/mvdm-host/softpc.new/base/ccpu386/' + file),
        generatedInputs: ['wow-callback-abort-ccpu.exe.map'],
        map: { file: 'wow-callback-abort-ccpu.exe.map', required: [
            /\s_ccpu386SimulatePtr\s+[^\r\n]+wow_abort_tls\.obj/,
            /\s_call_cpu_function\s+[^\r\n]+wow_abort_ccpu\.obj/,
            /\s_c_cpu_simulate\s+[^\r\n]+c_main\.obj/
        ] },
        cases: [{ image: 'wow-callback-abort-ccpu', name: 'frames', args: ['--frames'],
            marker: /CCPU_FRAMES_OK nested=1 consumed=1 reuse=1 last-error=1/ },
            { image: 'wow-callback-abort-ccpu', name: 'verify', args: ['--verify'],
            markers: [/CCPU_INTERFACE_OK/, /CCPU_CONTROL_OK/], count: [/CCPU_ABORT_OK thread=/g, 3] }]
    },
    'wow-dispatch-exception': {
        component: 'mvdm-host', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        generatedInputs: ['dispatch/original-wndproc.inc', 'wow-dispatch-exception.exe.map'],
        map: { file: 'wow-dispatch-exception.exe.map',
            reject: /\s_(W32Init@0|W32DllInitialize@12|LockWowSharedMemory@0|fixture_unused_original_invoke@8|wow_user_borrow_enter@4|wow_user_borrow_leave_required@4|fixture_unreachable_dependency|fixture_unreachable_data)\s/ },
        cases: [{ image: 'wow-dispatch-exception', name: 'fixture', copyAs: 'fixture.exe', args: ['--verify'],
            markers: [/PASS selected W32Dispatch and W32Exception/,
                /^WOW_WNDPROC_ORDINARY cases=4 success=1 false=1 suppressed=1 user16=1\r?$/m,
                /DISPATCH_SEARCH debugger-first-chance=1 child-exit=0/],
            counts: [[/DISPATCH_EXCEPTION phase=/g, 8], [/HARD_ERROR_SCOPE mode=/g, 5]] }]
    },
    'wow-entry-abi': {
        component: 'wow32-dll', testKind: 'unit',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/compat/wow/dispatch.c',
            ...['boolean_fixture', 'loader_provider', 'loader_fixture'].map(suffix => 'test/wow32-dll/wow_dll_' +
                (suffix === 'boolean_fixture' ? 'entry_' : '') + suffix + '.c')],
        generatedInputs: ['wow-entry-abi.c', 'wow-entry-provider.dll'],
        cases: [
            { image: 'wow-entry-boolean', name: 'run',
                marker: /attach=00000001 false_attach=00000000 thread_false=00000000 detach_false=00000000 cleanups=1/ },
            { image: 'wow-entry-loader', name: 'loader', inputs: ['wow-entry-provider.dll'],
                marker: /WOW_BRIDGE_OS_LOADER attach_false=failed attach_true=loaded unload=1 registry=1 rounds=8/ }
        ]
    },
    'native-input-contracts': {
        component: 'compat', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 60000,
        generatedPaths: ['input-membership-object.txt'],
        executions(cases) {
            const lifetime = cases.filter(item => item.image === 'wow_input_lifetime_fixture');
            if (lifetime.length < 2) return cases;
            return [...cases.filter(item => !lifetime.includes(item)),
                {...vectors(lifetime)[0], markerOnStderr: true, separateProcess: true}];
        },
        frozenInputs: ['test/integration/wow-host/wow_input_lifetime_fixture.c',
            'test/integration/wow-host/wow_input_queue_witness.h', 'src/compat/wow/wow_page.c',
            'test/compat/wow/input_membership_fixture.c',
            ...['wow_native_input_group_fixture', 'wow_native_input_focus_fixture']
                .map(stem => 'test/integration/wow-host/' + stem + '.c'),
            'src/compat/wow/handlers.c', 'src/compat/wow/wow_page_domain_interface.h'],
        cases: [
            { image: 'wow_native_input_group_fixture', name: 'group', timeout: 30000,
                marker: /WOW_NATIVE_INPUT_GROUP errors=0 .*naive_join_split=1 maintained_join=1 repeated=1/ },
            { image: 'wow_native_input_focus_fixture', name: 'focus', timeout: 30000,
                marker: /WOW_NATIVE_INPUT_FOCUS errors=0 private_desktop=1 capture=1 callbacks=0/ },
            { image: 'wow_input_membership_fixture', name: 'membership-original', timeout: 30000,
                marker: /WOW_INPUT_MEMBERSHIP errors=0 idempotent=1 rollback=1 rejoin=1/ },
            { image: 'wow_input_lifetime_fixture', separateProcess: true, unitTarget: 'wow-input-lifetime-exe',
                name: 'membership', args: ['--verify'], markerOnStderr: true,
                markers: [/INPUT_NATIVE_CONTROL private_caret=1 before_group=1/,
                    /WOW_INPUT_LIFETIME errors=0 private_native=1 idempotent=1 external_reference=1 origin_exit=1 rejoin=1 middle_exit=1 last_exit=1 live=0/] },
            { image: 'wow_input_lifetime_fixture', separateProcess: true, unitTarget: 'wow-input-lifetime-exe',
                name: 'rollback', args: ['--native-failure'], expectedExit: 0,
                markerOnStderr: true, marker: /INPUT_ATTACH_ROLLBACK error=5 unchanged=1/ }
        ],
        note: 'Supplementary private-desktop caret and attachment fixture with a controlled failure seam.'
    },
    'wow-native-query': {
        component: 'mvdm-host', testKind: 'unit',
        target: 'wow-native-references', cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: [observation + 'wow_native_query_contract.c'],
        generatedInputs: ['native-query-objects.txt'],
        cases: [{ image: 'native-query', copyAs: 'probe.exe', requireX86: true,
            marker: /WOW_NATIVE_QUERY_CONTRACT checks=\d+ errors=0 rows=8/, check: verifyWowQueryBindings }]
    },
    'wow-native-queue-order': {
        component: 'non-mvdm', testKind: 'unit',
        target: 'wow-native-references', cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: [observation + 'wow_native_queue_order_reference.c'],
        cases: [{ image: 'native-queue', name: 'body', copyAs: 'reference.exe', requireX86: true, markers: [
            ...[0, 1].flatMap(wide => [0, 1].map(producer => new RegExp('^NATIVE_QUEUE_REFERENCE wide=' + wide +
                ' post_quit=' + producer + ' ordinary_before_quit=1 sentinel=1 bound=64\\r?$', 'm'))),
            /^NATIVE_QUEUE_REFERENCE errors=0 old_first_call_quit_assumption_rejected=4\r?$/m
        ] }],
        note: 'Native USER32 reference for two encodings and two quit producers.'
    },
    'wow-extension-contracts': {
        component: 'mvdm-host',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        generatedInputs: ['build.ninja', 'extension-original-frame.exe.map'],
        frozenInputs: ['src/mvdm-host/wow32/wow32.h', 'src/mvdm-host/inc/softpc.h', 'src/mvdm-host/wow32/wcall16.c',
            'src/mvdm-host/wow32/wmmedia.c', 'src/compat/wow/callback.c', 'src/compat/wow/dispatch.c',
            'src/compat/xp-abi/wow_callback_frame_lease.h',
            'test/integration/wow-class/wow_native_extension_boundary_fixture.c',
            ...['wow_callback_abort_fixture', 'wow_original_callback_frame_fixture',
                'wow_public_callback_rejection_fixture'].map(stem => 'test/mvdm-host/wow32/' + stem + '.c')],
        cases: [
            { image: 'extension-extension', name: 'extension', testKind: 'unit',
                marker: /WOW_NATIVE_EXTENSION_BOUNDARY errors=0 .*unwind=1 reject=1 result_error=1 native_loader=1 tid32_native_sync=1 mm_private_exports=11/ },
            { image: 'extension-mm-body', name: 'mm-body', testKind: 'unit',
                marker: /WOW_ORIGINAL_MM_EXTENSION errors=0 actual_body=1 five_args=1 directory_order=1 zero_target=1 exception=1 tid32_through_original=1/ },
            { image: 'extension-rejection', name: 'rejection',
                component: 'mvdm-host', testKind: 'unit', unitTarget: 'wow-extension-rejection',
                marker: /WOW_PUBLIC_CALLBACK_REJECTION errors=0 .*invalid_size_untouched=1 no_guest_entry=1/ },
            { image: 'extension-original-frame', name: 'frame-and-abort', args: ['--verify-all'],
                component: 'mvdm-host', testKind: 'unit', unitTarget: 'wow-extension-original-frame',
                marker: /PASS selected CallBack16/,
                counts: [[/ORIGINAL_CALLBACK_FRAME phase=/g, 4], [/CALLBACK_ABORT_OK name=/g, 11]] }
        ]
    },
    'wow-reverse-construction': {
        component: 'mvdm-host', testKind: 'unit',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/compat/xp-abi/wowuserp.h', 'src/mvdm-host/inc/wowcmpat.h',
            'tools/build/fixtures/wow-reverse-construction.cmake', 'src/mvdm-host/inc/wow.h',
            ...['walias.h', 'wstruc.h', 'wstruc.c', 'wmsgem.c', 'wmsglb.c', 'wmsg16.c'].map(file => 'src/mvdm-host/wow32/' + file),
            'test/mvdm-host/wow32/wow_reverse_construction_fixture.c'],
        generatedInputs: ['reverse_types.h', 'reverse_exact.h', 'reverse_xp_contract.h'],
        cases: [{ image: 'wow-reverse-construction', name: 'body-candidate',
            marker: /REVERSE_CONSTRUCTION failures=0 scenarios=21 buffer=\d+ record=\d+/ }],
        note: 'Exact-source thunks plus native USER32 list tab lifecycle.'
    },
    'wow-resource-calls': {
        component: 'mvdm-host',
        evidence: true, inOutput: true, timeout: 30000,
        cases: [
            { image: 'wow-cursor-call', name: 'cursor-run', testKind: 'unit',
                marker: /WOW_CURSOR_CALL_ORDER errors=0 cases=3 output=3 aliases=3 output_errors=0 alias_errors=0 return_errors=0/ },
            { image: 'wow-bitmap-call', name: 'bitmap-run', testKind: 'unit',
                marker: /WOW_BITMAP_CALL_ORDER errors=0 output=2/ },
            { image: 'wow-cursor-resource', name: 'cursor-resource-binding',
                component: 'compat', testKind: 'unit',
                markers: [/WOW_CURSOR_RESOURCE_BOUNDARY_OK/, /stock_shared=1/, /invalid_resource_refused=1/],
                count: [/^icon=.*created=1/gm, 6] }
        ]
    },
    'wow-cursor-resource-route': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        evidence: true, frozenInputs: ['src/compat/wow/handlers.c',
            'src/compat/xp-abi/wowuserp.h', 'test/compat/wow/cursor_resource_route_fixture.c'],
        cases: [{ image: 'wow-cursor-resource-route',
            marker: /WOW_CURSOR_RESOURCE_ROUTE_PASS memory=2 named=2 rejected=2 provider_failure=2/ }]
    },
    'wow-shell-callback': {
        component: 'compat', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/compat/wow/wow_shell_callback.c', 'test/compat/wow/shell_scope_fixture.c',
            observation + 'wow_shell_callback_probe.c'],
        generatedInputs: ['shell-callback-profile.txt'],
        identityInputs: [path.join(process.env.SystemRoot || 'C:/Windows', 'SysWOW64/shell32.dll')],
        executions(cases) {
            return ['adapter', 'native'].flatMap(provider => {
                const selected = cases.filter(item => item.name.startsWith(provider));
                return selected.length ? vectors(selected) : [];
            });
        },
        cases: ['adapter', 'adapter-outer', 'native', 'native-outer'].map(name => ({
            image: 'shell-callback-' + name.split('-')[0], name, args: [name + '-native-fallback.txt'],
            markers: [
                /PASS modern WOWShellExecute/,
                ...(name.startsWith('adapter') ? [/PASS actual adapter/] : []),
                ...(name === 'adapter' ? [/PASS actual adapter exception propagation/] : []),
                ...(name.endsWith('outer') ? [/PASS provider invoked again after outer unwind/] : [])
            ]
        }))
    },
    'wow-lifecycle-task-order': {
        component: 'compat', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [{image: 'lifecycle-host-task', markers: [
            /^WOW_TASK_PAIR sent_only=1 quit=39 survivor=7$/m,
            /^WOW_HOST_TASK checks=[1-9]\d* reports=2 task=7 version=778$/m
        ]}]
    },
    'wow-lifecycle-window-borrow': {
        component: 'compat', testKind: 'unit', cache: 'msvc-x86-release/wow32', inOutput: true, timeout: 60000,
        prerequisites: [{graph: 'worker', target: 'wow-lifecycle-real-inputs'}],
        executions(cases) {
            const entries = cases.filter(item => item.image === 'wow-window-entry-scale');
            if (entries.length < 2) return cases;
            const args = [entries[0].args[0], '--batch', ...entries.map(item => item.name)];
            return [vectorRun(entries[0].image, entries, args), ...cases.filter(item => item.image !== entries[0].image)];
        },
        cases: [
            ...['first', 'next'].flatMap(page => [1, 2, 3, 4].map(step => ({
                image: 'wow-window-entry-scale', name: page + '-' + step,
                args: ['1024', String(step), ...(page === 'next' ? ['next'] : [])],
                marker: /^ENTRY count=1024 .*code_bytes=16384 /m
            }))),
            { image: 'lifecycle-original-hook-cleanup', markerOnStderr: true,
                marker: /^WOW_ORIGINAL_HOOK_CLEANUP errors=0 removed=1 foreign_preserved=1 failed_unhook_cleared=1 reusable=1$/m },
            ...['window-borrow', 'menu-resource', 'menu-cleanup', 'process-retirement', 'retirement-lock'].map(kind => ({
                image: 'lifecycle-' + kind, markerOnStderr: true,
                check: (_, __, text) => verifyMenuWitnesses(kind, pattern => text.split(/\r?\n/).some(line => pattern.test(line))),
                markers: kind === 'window-borrow' ? [
                    /^WOW_USER_THUNK_SCOPE errors=0 calls=4 exception=1$/m,
                    /^WOW_TYPED_CLASS_EXTRA_AND_PREDECESSOR errors=0$/m,
                    /^WOW_TYPED_PROCEDURE_CALLERS errors=0 actual_wu32=4 guest_ffff=1 setters=4 getters=4$/m,
                    ...['PAGE_DOMAIN_LIFECYCLE', 'NATIVE_CLASS', 'CLASS_DISPATCH', 'HWND_REUSE', 'NATIVE_DIALOG',
                        'NATIVE_GRAPH', 'CALLBACK_BORROWS'].map(label => new RegExp('^WOW_' + label + '_OK$', 'm'))
                ] : []
            }))
        ]
    },
    'wow-creation': {
        cache: 'msvc-x86-release/wow32', testKind: 'unit', timeout: 30000,
        cases: [
            { image: 'creation-hook', component: 'mvdm-host', unitTarget: 'wow-creation-hook',
                marker: /^WOW_HOOK_CONTEXT errors=0 nested=1 exception=1$/m },
            ...[true, false].map(native => ({
                image: 'creation-idle', component: 'mvdm-host', unitTarget: 'wow-creation-idle',
                name: native ? 'idle-native' : 'idle-logic', args: native ? [] : ['--logic-only'],
                marker: new RegExp('^WOW_IDLE_REGISTRATION errors=0 task_cleanup=1 async_retire=1 native=' + Number(native) + '$', 'm')
            })),
            { image: 'creation-common-dialog', separateProcess: true, component: 'compat', unitTarget: 'wow-creation-common-dialog',
                marker: /^WOW_COMMDLG_EXIT_GUARD errors=0 nested=1 exception=1 denied=3 fatal_edges=3 destruction_paths=2$/m },
            { image: 'creation-menu', component: 'compat', unitTarget: 'wow-creation-menu',
                marker: /^WOW_CREATION_MENU errors=0 loads=5 unlocks=3 frees=4$/m }
        ]
    },
    'wow-bitmap': {
        component: 'mvdm-host', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 60000,
        cases: [
            { image: 'bitmap-binding', name: 'binding-run', unitTarget: 'bitmap-binding.exe', markers: [/WOW_BITMAP_BINDING_OK/,
                /WOW_BITMAP_PADDED_ROWS_OK width=3 height=2 stride=12 pixels=6/,
                /XP_RESOURCE_COLOR_OK rgb32=0 bitfields=3 explicit=7 minimum=1x1/,
                /WOW_BITMAP_THUNK_NATIVE_CHAIN_OK bytes=98304 pixels=2 rejected=1 leaks=0/] },
            { image: 'bitmap-binding_failure', name: 'binding_failure-run', component: 'compat',
                testKind: 'unit', unitTarget: 'bitmap-binding_failure.exe', marker: /WOW_BITMAP_BINDING_FAILURE_OK/ }
        ],
        report: () => verifyWowRegistration(repo)
    },
    'wow-gdi-alias': {
        component: 'compat', testKind: 'unit',
        architectures: ['x86', 'x64'], inOutput: true, evidence: true, timeout: 30000,
        cases: [{ image: 'wow-gdi-alias', marker: /WOW_GDI_ALIAS errors=0/ }]
    },
    'wow-public-memory-abi': {
        component: 'mvdm-host',
        cache: 'msvc-x86-release/wow32', evidence: true, cases: [],
        generatedPaths: ['public-memory-abi-object.txt'],
        frozenInputs: ['test/mvdm-host/wow32/wow_public_memory_abi_fixture.c'],
        note: 'WOW_PUBLIC_MEMORY_ABI_OK (production /Gz compilation only)'
    },
    'wow-user-declarations': {
        component: 'compat', cache: 'msvc-x86-release/wow32', cases: [], audit: userDeclarations
    },
    'wow-registry-shutdown': {
        component: 'compat', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, timeout: 30000,
        generatedPaths: ['registry-shutdown-provider.txt'],
        frozenInputs: ['test/compat/wow/registry_shutdown_fixture.c', 'test/compat/wow/registry_fixture_support.h'],
        cases: [{ image: 'registry-shutdown', name: 'fixture', copyAs: 'fixture.exe',
            marker: /WOW_REGISTRY_POPULATED_SHUTDOWN_OK/ }]
    },
    'wow-registry-lease': {
        component: 'compat', testKind: 'unit', cache: 'msvc-x86-release/wow32', timeout: 30000,
        cases: [{ image: 'wow-registry-lease', args: ['--unit'], marker: /WOW_REGISTRY_LEASE_UNIT_PASS tokens=4096/ }],
        frozenInputs: ['src/compat/wow/wow_registry.c', 'test/compat/wow/registry_lease_fixture.c',
            'test/compat/wow/registry_fixture_support.h']
    },
    'wow-registry-provider': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'], inOutput: true, timeout: 40000,
        cases: [{ image: 'wow-registry-provider', marker: /PROVIDER concurrent_reads=2000 writes=32 native_and_wow=1 exception_unlock=1 absent_null=1/ },
            { image: 'wow-registry-overlay', separateProcess: true, unitTarget: 'wow-registry-overlay',
                marker: /T461_S3_REGISTRY_PERSISTENCE_OK/ }],
        frozenInputs: ['src/compat/wow/wow_registry.c', 'test/compat/wow/registry_provider_fixture.c',
            'test/compat/wow/t461_registry_overlay_fixture.c', 'test/compat/wow/registry_store.h']
    },
    'wow-registration-trace': {
        component: 'compat', testKind: 'unit', cache: 'msvc-x86-release/wow32', inOutput: true,
        cases: [{ image: 'wow-registration-trace', marker: /WOW_RETIREMENT_TRACE_LAST_ERROR cases=12 failures=0/ }],
        generatedInputs: ['wow-registration-trace.inc'],
        frozenInputs: ['src/compat/wow/wow_user_failure.c', 'test/support/unit/trace_sink.h', 'test/compat/wow/registration_trace_error_fixture.c']
    },
    'wow-callback-cost-unit': {
        component: 'test-support', testKind: 'unit',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['fixture.c', 'data.h', 'instrument.h', 'dispatch.h', 'probe.h']
            .map(suffix => observation + 'wow_callback_cost_' + suffix),
        cases: [{ image: 'wow-callback-cost-unit', name: 'fixture', args: ['--control'],
            marker: /CALLBACK_COST_UNIT errors=0 nested=1 exact_result_error=1 rejection=1 exception=1 untracked=1 readonly=1 overflow=1 negative_states=9 negative_identities=3 handles=([0-9]+)\/\1 phase_tls=1/ }]
    },
    'wow-accelerator': {
        component: 'mvdm-host', testKind: 'unit',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/mvdm-host/wow32/waccel.c'],
        generatedInputs: ['accel-create32.inc', 'accel-alias.inc'],
        cases: [
            { image: 'wow-accelerator-call', name: 'call', marker: /WOW_ACCEL_CREATE32 errors=0 entries=2 partial_tail=1/ },
            { image: 'wow-accelerator-alias', name: 'alias', marker: /WOW_ACCEL_ALIAS_RETIRE errors=0 flags=2 destroys=2/ }
        ]
    },
    'wow-controlled-boundaries': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [
            { image: 'wow-boundary-descriptor', name: 'descriptor', marker: /PASS valid=26 negative=15 guest_free=3/ },
            { image: 'wow-boundary-clipboard', name: 'clipboard', args: ['--expect-fixed'],
                marker: /cases=30 strict=1 failures=0/ },
            { image: 'wow-boundary-keyboard', name: 'keyboard', marker: /cases=7 failures=0/ }
        ],
        frozenInputs: ['src/compat/wow/wow_clipboard_window.c', 'src/mvdm-host/wow32/wuclip.c', 'src/mvdm-host/wow32/wkbman.c'],
        generatedInputs: ['selected-set-clipboard.inc', 'selected-keyboard.inc'],
        evidence: true
    },
    'monitor-printer': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        cases: [{ image: 'monitor-printer', marker: /COMPAT_MONITOR_PRINTER_PASS/ }]
    },
    'native-input-geometry': {
        component: 'ntvwm-exe', testKind: 'unit', architectures: ['x86', 'x64'],
        cases: [{ image: 'native-input-geometry', marker: /native input geometry failures=0 captures=0 viewport-reads=3/ }],
        frozenInputs: ['src/ntvwm-exe/presentation.c', 'test/ntvwm-exe/native_input_geometry_test.c']
    },
    'redir-contracts': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [
            { image: 'dlc-event', marker: /DLC_WORKER_EVENT checks=[1-9]\d* failures=0/ },
            { image: 'redir-queue', marker: /REDIR_ASYNC_RESULT checks=[1-9]\d* failures=0/ },
            { image: 'redir-loader', inputs: ['redir-loader-provider.dll'],
                marker: /REDIR_LOADER_RESULT checks=[1-9]\d* failures=0 missing_exports=9 native_unload=1 no_bop_retry=1/ }
        ]
    },
    'wow-output-contracts': {
        component: 'mvdm-host', testKind: 'unit',
        cases: ['embedding_root', 'fax_failure', 'font_output'].map(name => ({
            image: 'wow-output-' + name, name,
            component: name === 'embedding_root' ? 'compat' : 'mvdm-host'
        })),
        inOutput: true, evidence: true, timeout: 10000
    },
    'wow-dib-contracts': {
        executions: vectors,
        component: 'mvdm-host', testKind: 'unit',
        cases: ['failure_cleanup', 'retirement'].map(name => ({ image: 'wow-dib-contracts', args: [name], name })),
        inOutput: true, timeout: 10000
    },
    'wow-provider-contracts': {
        executions: vectors,
        component: 'mvdm-host', testKind: 'unit',
        cases: ['spool_failure', 'spool_loader_failure', 'winsock_rundown'].map(name => ({
            image: 'wow-provider-contracts', args: [name], name
        })),
        inOutput: true, timeout: 10000
    },
    'wow-font-contracts': {
        component: 'compat', testKind: 'unit',
        cases: ['glyph', 'etm', 'etm-native', 'tracking', 'tracking-search'].map(name => ({
            image: 'wow-font-' + name, name
        }))
    },
    'wow-metafile-host': {
        component: 'mvdm-host', testKind: 'unit', inOutput: true,
        cases: [{ image: 'wow-metafile-host', name: 'result', marker: /WOW_METAFILE_PUBLIC_HOST_OK/i }]
    },
    'wow-start-glass-forwarding': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        cases: [{ image: 'wow-start-glass-forwarding', marker: /WOW_START_GLASS errors=0 forwards=3 missing=2/ }],
        frozenInputs: ['src/compat/wow/wow_start_glass.c', 'test/compat/wow/start_glass_fixture.c']
    },
    'wow-session-contracts': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        evidence: true, frozenInputs: ['src/compat/wow/user_session.c',
            'src/compat/wow/wow_page.c', 'src/compat/worker/host_context.c',
            'test/compat/wow/user_session_binding_fixture.c', 'test/compat/wow/user_runtime_fixture.c'],
        cases: [{ image: 'wow-session-binding',
            marker: /WOW_USER_SESSION_BINDING errors=0 child=1 lifecycle=1 attach_rollback=1 terminal_retry=1/ },
        { image: 'wow-runtime-independent', marker: /WOW_USER_RUNTIME errors=0 peer=1 callout_reacquire=1/ }]
    },
    'wow-file-contracts': {
        executions: vectors,
        component: 'mvdm-host', testKind: 'unit',
        cases: [
            { name: 'wow-file-file_attributes_cleanup', image: 'wow-file-contracts', args: ['file_attributes_cleanup'] },
            { name: 'wow-file-current_directory', image: 'wow-file-contracts', args: ['current_directory'], marker: /WOW_CURRENT_DIRECTORY error=0 exact=259 short=261 stale=0/ },
            { name: 'wow-file-known_dll', image: 'wow-file-contracts', args: ['known_dll'] },
            { name: 'wow-file-profile_selection', image: 'wow-file-contracts', args: ['profile_selection'], marker: /WOW_PROFILE_SELECTION null=1 qualified=1 fallback=1 shadow=1/ },
            { name: 'wow-file-module_filename_boundary', image: 'wow-file-contracts', args: ['module_filename_boundary'], marker: /overlap allocated=2 flushed=2/ }
        ],
        inOutput: true, timeout: 30000
    },
    'common-native-hook-packet': {
        component: 'common', testKind: 'unit',
        cases: [{ image: 'common-native-hook-packet' }],
        architectures: ['x86', 'x64']
    },
    'worker-base-channel': {
        component: 'worker-base', testKind: 'unit',
        cases: [{ image: 'worker-base-channel', marker: /^PASS worker I\/O acquisition/m }],
        architectures: ['x86', 'x64']
    },
    'common-codec-native-launch': {
        component: 'common', testKind: 'unit',
        cases: [{ image: 'common-codec-native-launch', marker: /^PASS native launch typed fields and ownership/m }],
        architectures: ['x86', 'x64']
    },
    'netlib-packstr': {
        component: 'non-mvdm', testKind: 'unit',
        cases: [{ image: 'netlib-packstr', name: 'result', recordExit: true }],
        worker: true, inOutput: true, timeout: 10000
    },
    'ccpu-shared-xp-sas-disk': {
        component: 'mvdm-host', testKind: 'unit', worker: true, target: 'ccpu-memory-suite.exe',
        inOutput: true, evidence: true, timeout: 30000,
        frozenInputs: ['base/ccpu386/ccpusas4.c', 'base/disks/diskbios.c', 'host/src/sim32.c'].map(file => 'src/mvdm-host/softpc.new/' + file),
        cases: [{ name: 'ccpu-bios-access-test', image: 'ccpu-memory-suite', args: ['bios-access'], markerOnStderr: true, marker: /CCPU_BIOS_ACCESS cases=\d+ failures=0/ }]
    },
    'ccpu-shared-xp-video': {
        component: 'mvdm-host', testKind: 'unit', worker: true, target: 'cvidc-vector-binding-fixture.exe',
        inOutput: true, evidence: true, timeout: 60000,
        frozenInputs: ['src/mvdm-host/softpc.new/base/video/egwrtm12.c',
            'src/mvdm-host/softpc.new/base/video/egawrtm0.c', 'src/mvdm-host/softpc.new/base/video/ega_writ.c',
            'src/mvdm-host/softpc.new/base/video/ega_prts.c', 'src/mvdm-host/softpc.new/base/video/v7_ports.c',
            'src/mvdm-host/softpc.new/base/video/vga_prts.c', 'src/mvdm-host/softpc.new/base/video/vga_mode.c',
            'src/mvdm-host/softpc.new/base/video/ega_mode.c', 'src/mvdm-host/softpc.new/base/video/video.c', 'src/mvdm-host/softpc.new/base/video/ega_read.c', 'tools/mvdm-templates/render.cmake',
            ...fs.readdirSync(path.join(repo, 'src/mvdm-templates/new/cvidc'))
                .map(file => 'src/mvdm-templates/new/cvidc/' + file)],
        cases: [{ image: 'cvidc-vector-binding-fixture', markerOnStderr: true, markers: [
            /MOVES cases=768 failed=0/, /CHAIN4_MODE2 cases=5120 sites=fff failures=0 failed_sites=000/,
            /DWORD_RULE_ORACLE cases=24 failures=0/, /LEGACY_PLANE_ENABLE cases=8 failures=0 marks=8/,
            /BIOS_CHAIN2 cases=68 failures=0/, /BIOS_PIXEL cases=128 failures=0/,
            /CURSOR cases=33792 errors=0/, /VGA_SCANOUT errors=0/, /V7_POINTER cases=16 failures=0/,
            /CURSOR_ERASE cells=1 height=1/,
            /VGA_GC8 ports=512 cycles=2 failures=0/ ] }]
    },
    ...cpuExecution,
    ...Object.fromEntries(['page', 'span'].map(kind => {
        const image = 'ccpu-x87-' + kind + '-test';
        return [image, {
            component: 'mvdm-host', testKind: 'unit', worker: true, target: image + '.exe', matrix: true,
            inOutput: true, timeout: 30000,
            map: { file: image + '.exe.map', required: [/original-ccpu386:zfrsrvd\.obj/i,
                new RegExp('ccpu_x87_' + kind + '_fixture\\.obj', 'i')] },
            executions: cpuMatrix,
            cases: Array.from(x87Cases(kind === 'page'), ({ number, expected }) => ({
                image, name: kind + '-' + number, args: [String(number)],
                markerOnStderr: true, marker: new RegExp(expected)
            }))
        }];
    })),
    'ccpu-fist64': {
        component: 'mvdm-host', testKind: 'unit', worker: true, target: 'ccpu-fist64-test.exe',
        inOutput: true, timeout: 30000,
        cases: [{ image: 'ccpu-fist64-test', markerOnStderr: true, markers: [
            /FIST64 cases=16 failures=0/, /X87 flags=2048 stores=4 failures=0/
        ] }]
    },
    'ccpu-dma-transfer': {
        component: 'mvdm-host', testKind: 'unit', worker: true,
        inOutput: true, evidence: true, timeout: 30000,
        frozenInputs: ['src/mvdm-host/softpc.new/base/system/at_dma.c'],
        cases: [{ image: 'ccpu-dma-transfer', markerOnStderr: true, marker: /DMA_TRANSFER checks=\d+ failures=0 controllers=2 widths=2 directions=2 wrap=1/ }]
    },
    'ccpu-option-rom': {
        component: 'mvdm-host', testKind: 'unit', worker: true, target: 'ccpu-option-rom',
        inOutput: true, evidence: true, timeout: 60000,
        frozenInputs: ['src/mvdm-host/softpc.new/base/system/rom.c'],
        cases: [{ image: 'ccpu-option-rom', markerOnStderr: true, marker: /OPTION_ROM_ENTRY cs=c000 caller_restored=1 stack_restored=1/ }]
    },
    'ccpu-conditional-transfer': {
        component: 'mvdm-host', testKind: 'unit', worker: true, target: 'ccpu-callback',
        inOutput: true, timeout: 30000,
        environment: () => ({ ...process.env, CCPU_CALLF_CHECK: '1' }),
        map: { file: 'ccpu-memory-suite.exe.map', required: [/^.*_CALLF\s+[^\r\n]*original-ccpu386:call\.obj/m] },
        cases: [
            { image: 'original-callback-ccpu', markerOnStderr: true, marker: /ORIGINAL_CALLBACK16_ACTIVE_CCPU_BOP_ORDER_OK/ },
            { name: 'ccpu-high-linear-page-test', image: 'ccpu-memory-suite', args: ['high-linear-page'],
                stderrMarker: /CCPU_CALLF_RETF_OK/, markers: [
                    /CCPU_CONDITIONAL_TRANSFER_MATRIX cases=13824 failures=0 legacy_high_ip16_included=1/,
                    /CCPU_HIGH_LINEAR_PAGE_BOUNDARY_OK/
                ] }
        ]
    },
    'ccpu-event-consumers': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [{ image: 'ccpu-event-consumers', name: 'result', recordExit: true }],
        worker: true, inOutput: true, timeout: 10000
    },
    'wow-dde': {
        executions: vectors,
        component: 'mvdm-host', testKind: 'unit',
        cases: Object.entries({
            // The invalid empty-list deletion case was retired in 277ca306a.
            alias: /DDE_ALIAS cases=289 errors=0 nodes=0 guest_proof=0 transport_proof=0/,
            execute: /DDE_EXECUTE cases=76 errors=0 modes=7 guest_proof=0/,
            conversion16: /conversion16_errors=0 guest_proof=0/,
            conversion32: /conversion32_errors=0 guest_proof=0/
        }).map(([name, marker]) => ({ name, image: 'wow-dde', args: [name], marker, reject: /^FAIL /m,
            ...(name.startsWith('conversion') ? { lineCount: name === 'conversion16' ? 56 : 48 } : {}) })),
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-pending-native': {
        component: 'mvdm-host', testKind: 'unit', architectures: ['x86', 'x64'],
        target: 'wow_pending_native_control', timeout: 30000,
        cases: [{ image: 'message-probes/MSGDEATH', name: 'destroy', check(cache, out, text, arch) {
            const bits = arch === 'x86' ? 32 : 64;
            for (const locality of ['same', 'cross'])
                assert.match(text, new RegExp('^case=' + locality + ' bits=' + bits +
                    ' status=1 error=0 result=447A007C destroyed=1\\r?$', 'm'));
        } }]
    },
    'wow-reply-payload': {
        component: 'mvdm-host', testKind: 'unit', inOutput: true, timeout: 30000,
        cases: ['reply', 'timeout', 'bad-reply'].map(name => ({
            image: 'wow-reply-payload', name, expectedExit: name === 'bad-reply' ? 1 : 0,
            args: ['--' + name],
            check(cache, out, witness) {
                const bytes = Buffer.from(/^PAYLOAD ([0-9a-f]+)$/m.exec(witness)?.[1] ?? '', 'hex');
                if (name !== 'bad-reply')
                    return assertWowReplyPayload(bytes, { native: true, timeout: name === 'timeout' });
                assert.equal(bytes.length, 84);
                assert.equal(bytes.toString('ascii', 0, 4), 'RPLY');
                assert(bytes.readUInt32LE(4));
                assert.deepEqual([28, 32, 40].map(o => bytes.readUInt32LE(o)), [0x447a0052, 0, 1]);
                assert.throws(() => assertWowReplyPayload(bytes, { native: true }));
            }
        }))
    },
    'wow-copydata-lifetime': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [{ image: 'wow-copydata-lifetime', name: 'body', markers: [
            /COPYDATA_LIFETIME errors=0 scenarios=90 directions=2 stages=3 nested=1 immutable_release=1 exception=2 thread_status=1 hook_roles=2 filter_nested_different=1 embedded_headers=2 filter_output_rollback=1 guest_proof=0/i,
            /FILTER_SELECTOR cases=14 entry_values=2 modes=7 owner=projected errors=0 guest_proof=0/i,
            /REVERSE_SELECTOR cases=16 families=2 modes=4 errors=0 guest_proof=0/i,
            /QUEUE_SELECTOR cases=24 owners=3 modes=4 errors=0 full_queue_proof=0 guest_proof=0/i
        ] }],
        generatedInputs: ['copydata_exact_body.h', 'queue_selector_intervals.h'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-common-dialog': {
        component: 'compat',
        cases: [
            { image: 'wow-common-dialog-boundary', name: 'body', testKind: 'unit',
                marker: /COMMON_DIALOG_BOUNDARIES errors=0 leaves=7 scenarios=42 guest_proof=0/i },
            { image: 'wow-common-dialog-reference', name: 'native-reference', copyAs: 'native.exe', testKind: 'unit',
                marker: /NATIVE_COMMDLG_REFERENCE_RESULT errors=0 modes=2/i }
        ],
        frozenInputs: ['src/compat/wow/native_return_interface.h', 'src/compat/wow/commdlg.c', 'test/compat/wow/common_dialog_calls_fixture.c',
            'test/integration/observation/wow_native_common_dialog_reference.c'],
        generatedInputs: ['common_dialog_exact_body.h'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-hook-native-binding': {
        component: 'compat', testKind: 'unit',
        cases: [{ image: 'wow-hook-native-binding', name: 'fixture', args: ['--boundary'],
            marker: /WOW_HOOK_NATIVE_BOUNDARY errors=0 calls=24 local=17 global=1 invalid=1 null=1 mismatch=1 callback=1 dead=1 foreign=1 handles=([0-9]+)\/\1/i }],
        frozenInputs: ['test/compat/wow/hook_native_binding_fixture.c', 'src/mvdm-host/wow32/wuhook.c',
            'src/mvdm-host/wow32/wowhooks.c'],
        note: 'Unit argument seam only; real native/USER16 hook execution remains required.',
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-hard-error-decoder': {
        component: 'ntvdm-exe', testKind: 'unit',
        cases: [{ image: 'wow-hard-error-decoder', name: 'fixture',
            marker: /PASS source-slot\/default\/cancel decoder contract/i, count: [/^PASS /gm, 6] }],
        identityInputs: ['src/ntvdm-exe/win32/wow_hard_error_dialog.c', 'src/ntvdm-exe/win32/wow_hard_error_decoder.c',
            'src/ntvdm-exe/win32/wow_hard_error_dialog.h', 'test/ntvdm-exe/win32/wow_hard_error_request_fixture.c',
            'test/ntvdm-exe/win32/wow_hard_error_decoder_fixture.c'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-winsock-provider': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [{ image: 'wow-winsock-provider', name: 'probe', copyAs: 'probe.exe', markerOnStderr: true,
            marker: /WINSOCK_PROVIDER result=0 stage=restore hook calls=[1-9]\d* foreign=0 outside_blocking=0 cancel=0 error=0/i }],
        identityInputs: ['test/integration/observation/wow_winsock_provider_probe.c',
            ...['wsock32.dll', 'ws2_32.dll'].map(file => path.join(process.env.SystemRoot || 'C:/Windows', 'SysWOW64', file))],
        evidence: true, timeout: 20000
    },
    'wow-file-cache': {
        component: 'mvdm-host', testKind: 'unit',
        cache: 'msvc-x86-release/wow32',
        cases: [{ image: 'wow-file-cache', name: 'fixture', requireX86: true,
            marker: /WOW_FILE_CACHE checks=[1-9][0-9]* failures=0/ }],
        generatedPaths: ['file-cache-production-object.txt'],
        frozenInputs: ['tools/build/wow32/file-cache-test.cmake'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-return-unwind': {
        component: 'compat', testKind: 'unit',
        cases: [
            { image: 'wow-unwind-native_wait_publication', name: 'NativeWaitPublication',
                copyAs: 'native-wait-publication.exe', requireX86: true,
                marker: /NATIVE_WAIT_PUBLICATION_BODY errors=0 / }
        ],
        frozenInputs: ['src/compat/wow/wow_page.c', 'src/compat/wow/handlers.c',
            'test/compat/wow/native_wait_publication_fixture.c',
            'tools/build/fixtures/wow-return-unwind.cmake'],
        generatedInputs: ['native_wait_publication_body.h'],
        note: 'Exact source-body controls with lower-service stand-ins.',
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-parameter-map': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [{ image: 'wow-parameter-map', name: 'body',
            marker: /PARAMETER_MAP failures=0 scenarios=67 reverse=148 buffer=84 forward=72/i }],
        frozenInputs: [
            ...['wow.h', 'wowusr.h', 'wowcmpat.h'].map(file => 'src/mvdm-host/inc/' + file),
            ...['walias.h', 'wmdisp32.h', 'wparam.h', 'wcall16.h', 'wparam.c', 'wmsg16.c',
                'wmsgcb.c', 'wmdisp32.c', 'wcntl32.c', 'wuwind.c'].map(file => 'src/mvdm-host/wow32/' + file),
            'src/compat/xp-abi/wowuserp.h',
            'src/compat/xp-abi/wow_message_lifetime.h', 'src/compat/include/wow_message_progress.h',
            'test/mvdm-host/wow32/wow_parameter_map_fixture.c'
        ],
        generatedInputs: ['parameter_types.h', 'parameter_map_records.h', 'parameter_cache.h', 'parameter_exact.h']
            .map(file => 'parameter-map/' + file),
        note: 'Selected original release cache and exact extracted bodies with actual finalizer; lower services doubled.',
        evidence: true, inOutput: true, timeout: 30000
    }
};

const snapshot = files => Object.fromEntries(files.map(file => [file, hashFile(file)]));

async function verifyWowQueryBindings(cache, out, witness, arch, evidence) {
    const objects = fs.readFileSync(path.join(cache, 'native-query-objects.txt'), 'utf8').split(/\r?\n/).filter(Boolean);
    assert(objects.length && objects.every(file => fs.statSync(file).isFile()), 'Selected WOW object references missing');
    const inputs = snapshot(objects);
    if (evidence) evidence.query = {inputs, capture: {}};
    else writeJson(path.join(out, 'query-objects.json'), inputs);
    const tool = path.join(path.dirname(graphTool(cache, 'CMAKE_LINKER')), 'dumpbin.exe');
    const stdout = path.join(out, 'product-symbols.txt');
    const capture = evidence?.query.capture;
    const symbols = await runOwned(tool, ['/symbols', ...objects], { stdout, capture, timeout: 30000,
        onSpawn: evidence && (pid => { evidence.query.pid = pid; }) });
    assert.equal(symbols.exit, 0, 'Current product symbol read failed');
    const text = capture?.stdout ?? fs.readFileSync(stdout, 'utf8');
    for (const name of ['GetClientRect', 'GetWindowRect', 'GetClassNameA', 'GetPropA', 'SetPropA', 'RemovePropA',
        'ExcludeUpdateRgn', 'InvalidateRgn', 'ValidateRgn']) {
        assert.doesNotMatch(text, new RegExp('wow_native_' + name, 'i'));
        assert.match(text, new RegExp('UNDEF[^\\r\\n]*_' + name + '@', 'i'), 'Original native binding missing: ' + name);
    }
    assert.deepEqual(snapshot(objects), inputs, 'WOW query objects changed during inspection');
    if (evidence) delete evidence.query.capture;
}

const buildGraph = profile => profile.cache === 'msvc-x86-release/call-boundaries-native' ? 'controls'
    : profile.cache === 'msvc-x86-release/wow32' ? 'wow32' : profile.worker ? 'worker' : 'fixtures';
const duration = tick => Math.round(performance.now() - tick);

async function runProfile(name, profile, destination, frozen, timings, ObjectPath) {
    // L0 inspects its own receipts. Named probes and integrations retain their file contract.
    function record(file, data) {
        if (timings.evidence) timings.evidence[path.relative(destination, file)] = data;
        else writeJson(file, data);
    }
    if (profile.testKind) record(path.join(destination, 'classification.json'), {
        suite: name, cases: profile.cases.map(item => ({
            name: item.name ?? item.image, kind: item.testKind ?? profile.testKind
        }))
    });
    const architectures = profile.architectures ?? ['x86'];
    const shared = new Set(timings.shared?.filter(row => row.profile === name).map(row => row.case));
    for (const arch of architectures) {
        const separate = architectures.length > 1 && profile.cases.length > 1;
        const out = separate ? path.join(destination, arch) : destination;
        const workspace = !timings.memory || timings.buildOnly;
        if (timings.evidence && workspace) checkedPath(out, { buildOnly: true, mkdir: true });
        else if (!timings.evidence && separate) fs.mkdirSync(out);
        const dual = architectures.length > 1 && !separate;
        const graph = buildGraph(profile);
        const cache = path.join(repo, graph === 'worker' || graph === 'wow32'
            ? unitProductRoot(arch) + '/' + graph
            : 'build/.ninja/' + (profile.cache ?? 'fixtures-' + arch));

        const rejected = profile.audit?.(cache, out, timings.memory && timings.evidence);
        if (rejected) {
            // One Ninja pass. Every rejected target must own a distinct expected diagnostic.
            const targets = Object.keys(rejected);
            const prefix = path.join(out, 'rejected');
            const started = performance.now();
            const checks = targets.map(target => ({input: target, fault: 'missing ' + rejected[target]}));
            const reused = timings.unit && !timings.buildOnly;
            let pid;
            if (reused) await rejectionProof(cache, checks, false);
            else {
                const save = timings.buildOnly && await rejectionProof(cache, checks, true);
                const result = await buildUnitTargets(arch, graph, targets, prefix, true);
                pid = result.pid;
                if (timings.memory) timings.evidence.rejected = {arch, targets, ...result};
                assert(result.capture && result.exit !== 0, name + ' expected a negative target build');
                const output = result.capture.stdout + result.capture.stderr;
                const failures = output.split(/^FAILED: /m).slice(1);
                assert.equal(failures.length, targets.length, 'Unexpected failure count: ' + name);
                for (const target of targets) {
                    const index = failures.findIndex(failure => rejected[target].test(failure));
                    assert(index >= 0, target + ' missing rejection: ' + rejected[target]);
                    failures.splice(index, 1);
                }
                if (save) save();
                if (timings.memory) delete timings.evidence.rejected;
            }
            timings.rejections.push({name, arch, targets, checks, pid, reused, elapsedMs: duration(started)});
        }
        if (timings.buildOnly) continue;
        if (profile.map) {
            const file = path.join(cache, profile.map.file);
            const bytes = fs.readFileSync(file);
            const map = bytes.toString('utf8');
            for (const marker of profile.map.required ?? []) assert.match(map, marker);
            if (profile.map.reject) assert.doesNotMatch(map, profile.map.reject);
            if (timings.evidence) record(path.join(out, 'fixture.map'), {file, sha256: hashBytes(bytes)});
            else fs.copyFileSync(file, path.join(out, 'fixture.map'), fs.constants.COPYFILE_EXCL);
        }
        const locators = (profile.generatedPaths ?? []).map(file => path.join(cache, file));
        const selected = locators.map(file => fs.realpathSync(fs.readFileSync(file, 'utf8').trim()));
        if (ObjectPath) assert.equal(selected[0], fs.realpathSync(path.resolve(repo, ObjectPath)),
            'Object must be the selected current production wkfileio object');
        const frozenGenerated = snapshot([...(profile.generatedInputs ?? []).map(file => path.join(cache, file)), ...locators, ...selected]);
        if (profile.evidence) {
            record(path.join(out, timings.evidence && dual ? arch + '-inputs.json' : 'inputs.json'), {
                ...frozen, ...frozenGenerated,
                ...snapshot((profile.identityInputs ?? []).map(file => path.resolve(repo, file)))
            });
        }
        const logical = profile.executions && new Map(profile.cases.map(item => [item.name ?? item.image, item]));
        function contract(item, args) {
            const faults = [name + '/' + (item.name ?? item.image), 'exit != ' + (item.expectedExit ?? 0)];
            for (const marker of [...(item.markers ?? []), item.marker, item.stderrMarker].filter(Boolean))
                faults.push('missing ' + marker);
            if (item.reject) faults.push('unexpected ' + item.reject);
            for (const [pattern, count] of item.counts ?? (item.count ? [item.count] : []))
                faults.push(pattern + ' count != ' + count);
            if (item.lineCount) faults.push('case lines != ' + item.lineCount);
            if (item.check) faults.push(item.check.name);
            return {input: [item.image, ...args].join(' '), fault: faults.join(' | ')};
        }
        const batch = timings.batch?.get(arch);
        if (batch && !batch.results) {
            const runner = path.join(cache, 'ctest-batch.exe');
            if (arch === 'x86') verifyHostManifest(fs.readFileSync(runner), runner);
            const inputs = [...batch.generated].map(file => path.join(cache, file));
            for (const file of batch.locators) inputs.push(fs.realpathSync(fs.readFileSync(path.join(cache, file), 'utf8').trim()));
            const before = snapshot(inputs);
            const items = batch.items.filter(item => !timings.shared?.some(row =>
                row.profile === item.profile && row.case === (item.name ?? item.image))).map(item => ({
                name: moduleKey(item), module: 'ctest-' + path.basename(item.image) + '.dll',
                command: [path.join(cache, item.image + '.exe'), ...(item.args ?? [])]
            }));
            const results = items.length ? await runModuleBatch(cache, items, {
                cwd: profile.inOutput ? timings.cwd : repo, env: timings.env, timeout: batch.timeout
            }) : [];
            for (const [file, hash] of Object.entries(before))
                assert.equal(hashFile(file), hash, 'Fixture input changed: ' + file);
            batch.results = new Map(items.map((item, index) => [item.name, results[index]]));
            assert.equal(batch.results.size, items.length, 'Duplicate module in ' + name);
            if (items.length) ++timings.processes;
        }
        for (const verify of profile.executions?.(profile.cases) ?? profile.cases) {
            const label = dual ? arch : verify.name ?? verify.image;
            const stdout = path.join(out, label + '.txt');
            const stderr = profile.inOutput || verify.markerOnStderr ? path.join(out, label + '.err') : undefined;
            const moduleResult = batch && !verify.separateProcess && batch.results.get(moduleKey(verify));
            if (batch && !verify.separateProcess && !shared.has(label)) assert(moduleResult, 'Missing module result: ' + verify.image);
            const builtImage = path.join(cache, batch && !verify.separateProcess ? 'ctest-' + path.basename(verify.image) + '.dll' : verify.image + '.exe');
            const image = !timings.unit && verify.copyAs ? path.join(out, verify.copyAs) : builtImage;
            if (image !== builtImage) fs.copyFileSync(builtImage, image, fs.constants.COPYFILE_EXCL);
            if (!profile.matrix || !Object.hasOwn(frozenGenerated, image)) {
                const bytes = (arch === 'x86' || verify.requireX86 || profile.evidence) && fs.readFileSync(image);
                if (arch === 'x86' && !(batch && !verify.separateProcess)) verifyHostManifest(bytes, image);
                if (verify.requireX86) {
                    assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60) + 4), 0x14c, 'Expected a Win32 x86 fixture');
                }
                const digest = (profile.matrix || profile.evidence) && hashBytes(bytes);
                if (profile.matrix) frozenGenerated[image] = digest;
                if (profile.evidence) record(path.join(out, label + '.identity.json'), { [image]: digest });
            }
            if (shared.has(label)) continue;
            const args = [
                ...(verify.args ?? []),
                ...(verify.inputs ?? []).map(file => path.join(cache, file))
            ];
            const start = performance.now();
            const capture = timings.evidence ? {} : undefined;
            if (profile.evidence && capture) record(path.join(out, label + '.streams'), capture);
            if (timings.memory) timings.evidence.pending = {image, args, arch, capture};
            const result = moduleResult || await runOwned(image, args, {
                onSpawn: timings.memory && (pid => { timings.evidence.pending.pid = pid; }),
                cwd: profile.inOutput ? (workspace ? out : timings.cwd) : repo,
                env: verify.env ?? profile.environment?.(out, verify) ?? timings.env,
                stdout, stderr, capture,
                timeout: verify.timeout ?? profile.timeout
            });
            const expectedExit = verify.expectedExit ?? 0;
            // Remove the batch runner's single record delimiter, not the module's trailing newline.
            if (moduleResult) {
                capture.stdout = result.stdout.replace(/\r?\n$/, '');
                capture.stderr = result.stderr.replace(/\r?\n$/, '');
                if (!verify.markerOnStderr && !verify.stderrMarker) assert.equal(capture.stderr, '', verify.image);
            }
            else ++timings.processes;
            const receipt = { profile: name, case: verify.name ?? verify.image, architecture: arch,
                ...contract(verify, args),
                component: verify.component ?? profile.component,
                pid: result.pid, elapsedMs: moduleResult ? result.elapsedMs : duration(start), exit: result.exit, expectedExit, passed: false };
            timings.cases.push(receipt);
            if (profile.evidence) record(path.join(out, label + '.process.json'), { image, args, timeout: verify.timeout ?? profile.timeout, ...result });
            if (!timings.memory && (verify.recordExit || (profile.evidence && !timings.evidence))) fs.writeFileSync(path.join(out, label + '.exit'), String(result.exit) + '\n');
            const text = capture ? capture.stdout + (stderr ? '' : capture.stderr) : fs.readFileSync(stdout, 'utf8');
            if (!timings.evidence) process.stdout.write(text);
            if (result.exit !== expectedExit) {
                const error = capture?.stderr ?? (stderr ? fs.readFileSync(stderr, 'utf8') : '');
                assert.fail(verify.image + ' exit ' + result.exit + ', expected ' + expectedExit +
                    '\n' + (text + error).slice(-2048));
            }
            const witness = verify.markerOnStderr ? capture?.stderr ?? fs.readFileSync(stderr, 'utf8') : text;
            if (verify.stderrMarker) assert.match(capture?.stderr ?? fs.readFileSync(stderr, 'utf8'), verify.stderrMarker);
            for (const marker of verify.markers ?? (verify.marker ? [verify.marker] : [])) {
                assert.match(witness, marker, 'Expected witness missing: ' + verify.image);
            }
            if (verify.reject) assert.doesNotMatch(witness, verify.reject, 'Unexpected failure: ' + verify.image);
            for (const [pattern, count] of verify.counts ?? (verify.count ? [verify.count] : [])) {
                assert.equal([...witness.matchAll(pattern)].length, count, 'Incomplete results: ' + verify.image);
            }
            if (verify.lineCount) assert.equal([...text.matchAll(/^case=/gm)].length, verify.lineCount, 'Incomplete converter results');
            if (verify.check) {
                const checkStart = performance.now();
                await verify.check(cache, out, witness, arch, timings.memory ? timings.evidence : undefined);
                receipt.checkMs = duration(checkStart);
            }
            if (verify.measurements) {
                const rows = verify.measurements(witness);
                timings.cases.pop();
                for (const row of rows) {
                    const selected = logical.get(row.case);
                    const inputs = selected.number == null ? selected.args : ['CCPU_BIT_CASE=' + selected.number];
                    timings.cases.push({...receipt, ...row, ...contract(selected, inputs), passed: true});
                }
            } else receipt.passed = true;
            if (timings.memory) delete timings.evidence.pending;
        }
        // Shared unit sources are rechecked once after every reader has exited.
        for (const [file, hash] of Object.entries(timings.evidence ? frozenGenerated : { ...frozen, ...frozenGenerated })) {
            assert.equal(hashFile(file), hash, 'Fixture input changed: ' + file);
        }
    }
    if (profile.report) record(path.join(destination, 'registration.json'), profile.report());
    if (profile.evidence) record(path.join(destination, 'result.json'), { passed: true, scope: profile.note ?? name });
    if (!timings.evidence) {
        if (profile.note) console.log(profile.note);
        console.log('PASS ' + name);
    }
}

function userDeclarations(cache, out, evidence) {
    const sources = ['src/compat/wow/handlers.c', 'test/compat/wow/user_declarations_test.c',
        'src/compat/xp-abi/wowuserp.h'];
    const rows = ['"Algorithm","Hash","Path"'];
    for (const source of sources) {
        const file = path.join(repo, source);
        rows.push(['SHA256', hashFile(file), file].map(value => '"' + value.replaceAll('"', '""') + '"').join(','));
    }
    if (evidence) evidence.declarations = rows;
    else fs.writeFileSync(path.join(out, 'inputs.csv'), rows.join('\r\n') + '\r\n');
    return { 'wow-user-capacity-overflow': /error C2118:/i };
}

// Isolated, synchronous fixture entry points only. Each DLL gets a fresh load.
const moduleKey = item => item.image + '/' + (item.name ?? '');
const moduleProfiles = new Set([
    'ccpu-abi', 'softpc-provider-boundaries', 'vjoy-gameport', 'netlib-packstr',
    'cpu40-descriptor-domain', 'slave-bios-eoi', 'keyboard-controller-pic', 'pic-reset-eoi',
    'ccpu-event-consumers', 'ccpu-bit-fault', 'ccpu-far-exception', 'ccpu-port-privilege',
    'ccpu-x87-page-test', 'ccpu-x87-span-test', 'ccpu-fist64', 'ccpu-dma-transfer',
    'native-input-contracts', 'wow-native-query', 'wow-native-queue-order', 'wow-module-alias',
    'wow-registry-shutdown', 'wow-registry-lease', 'wow-registration-trace', 'wow-lifecycle-task-order',
    'wow-common-dialog', 'wow-registry-provider',
    'wow-generic-helper-unit', 'wow-generic-thunk-unit', 'wow-creation', 'wow-extension-contracts',
    'original-dde-data-boundary', 'original-user-capture-boundary', 'edit-storage-unit',
    'dialog-creation-entry-unit', 'native-control-units', 'control-fnid-boundary',
    'wow-def-window-bits-unit', 'original-default-messages-unit',
    'redirector-async', 'wow-session-contracts', 'wow-reverse-construction',
    'wow-resource-calls', 'wow-cursor-resource-route', 'wow-gdi-alias', 'wow-accelerator',
    'wow-controlled-boundaries', 'native-input-geometry', 'wow-output-contracts',
    'wow-dib-contracts', 'wow-provider-contracts', 'wow-font-contracts', 'wow-metafile-host',
    'wow-start-glass-forwarding', 'wow-file-contracts', 'common-native-hook-packet',
    'worker-base-channel', 'common-codec-native-launch', 'wow-dde', 'wow-copydata-lifetime',
    'wow-hard-error-decoder', 'wow-return-unwind', 'wow-parameter-map'
]);

const names = Object.keys(profiles);
export function prepareNative({ Suite, OutputRoot, Architecture, Only, plan, memory = false, cwd, Object: ObjectPath }) {
    assert(!ObjectPath || Suite === 'wow-file-cache', '--object applies only to wow-file-cache');
    const caseKind = (profile, item) => item.testKind ?? profile.testKind;
    const integration = Suite === 'L1' || Suite === 'L2';
    const cpuUnits = Suite === 'cpu-units' || (integration && Boolean(plan));
    assert.equal(cpuUnits, Boolean(plan), 'CPU replay requires the primary selection');
    const managed = Suite === 'audited-units' || cpuUnits || integration;
    assert(!managed || !Architecture && !Only, 'Audited units require the complete selected architecture matrix');
    const selected = Suite === 'L1' ? [] : Suite === 'all' ? names : managed
        ? plan ? Object.keys(plan).filter(name => Object.hasOwn(profiles, name)) : Object.keys(profiles)
        : Suite.split(',');
    assert(selected.every(name => names.includes(name)) && new Set(selected).size === selected.length, 'Choose suites from: ' + names.join(', '));
    assert(!Architecture || (selected.every(name => profiles[name]?.architectures?.includes(Architecture))), 'Architecture unsupported by suite');
    const frozenInputs = new Map();
    function prebuildInputs(profile) {
        if (!profile.evidence) return {};
        const files = [fileURLToPath(import.meta.url), ...(profile.frozenInputs ?? []).map(file => path.join(repo, file))];
        for (const file of files)
            if (!frozenInputs.has(file)) frozenInputs.set(file, hashFile(file));
        return Object.fromEntries(files.map(file => [file, frozenInputs.get(file)]));
    }
    const only = Only?.split(',');
    if (only) {
        const cases = selected.length === 1 && profiles[selected[0]]?.cases;
        assert(cases && only.every(label => cases.some(item => (item.name ?? item.image) === label))
            && new Set(only).size === only.length, 'Select unique case names from a single suite');
    }
    const output = cwd ? OutputRoot : freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
    const start = performance.now();
    const timings = { cpuProfile: unitCpuProfile(), builds: [], rejections: [], cases: [], processes: 0 };
    if (Suite === 'audited-units') {
        timings.outsideSelection = Object.entries(profiles).flatMap(([profile, definition]) => definition.cases
            .filter(item => caseKind(definition, item) !== 'unit')
            .map(item => ({profile, case: item.name ?? item.image, kind: caseKind(definition, item)})));
        assert(timings.outsideSelection.every(item => hostFixture(item.kind)),
            'Classify every non-unit case: ' + timings.outsideSelection
                .filter(item => !item.kind).map(item => item.profile + '/' + item.case).join(', '));
        timings.compileOnly = names.filter(name => !profiles[name].cases.length && includesOwner(profiles[name].component));
    }
    const batches = new Map();
    const runs = new Map();
    const targets = [];
    const selectedCases = [];
    for (const name of selected) {
        const profile = { ...profiles[name] };
        if (managed) {
            profile.cases = profile.cases.filter(item =>
                (!integration || !item.separateGate) &&
                fixtureSelected(integration, caseKind(profile, item), item.component ?? profile.component, includesOwner) &&
                (!plan || plan[name].includes(item.name ?? item.image)));
            if (!profile.cases.length && !timings.compileOnly?.includes(name)) continue;
            if (plan) profile.architectures = ['x86'];
            assert(profile.cases.every(item => item.component ?? profile.component), 'Unit has no component: ' + name);
        }
        if (Architecture) profile.architectures = [Architecture];
        if (only) profile.cases = profile.cases.filter(item => only.includes(item.name ?? item.image));
        const layer = profile.cases.length
            ? Math.min(...profile.cases.map(item => unitLayer(item.component ?? profile.component)))
            : unitLayer(profile.component);
        let batch;
        if ((Suite === 'audited-units' || Suite === 'cpu-units') && memory && moduleProfiles.has(name)) {
            if (profile.worker && profile.map) {
                const moduleFile = file => file.replace(/^([\w-]+)\.exe(?=\.map$|$)/, 'ctest-$1.dll');
                profile.map = {...profile.map, file: moduleFile(profile.map.file)};
                profile.generatedInputs = profile.generatedInputs?.map(moduleFile);
            }
            if (name === 'wow-module-alias') {
                profile.map = {file: 'ctest-module-alias.dll.map'};
                profile.generatedInputs = [profile.map.file];
            }
            if (name === 'wow-extension-contracts') profile.generatedInputs = ['build.ninja', 'ctest-extension-original-frame.dll.map'];
            const key = [buildGraph(profile), layer, !!profile.inOutput].join(':');
            if (!batches.has(key)) batches.set(key, new Map());
            batch = batches.get(key);
            // A private desktop or process-lifetime assertion needs a separate process.
            const items = (profile.executions?.(profile.cases) ?? profile.cases).filter(item => !item.separateProcess);
            for (const arch of profile.architectures ?? ['x86']) {
                if (!batch.has(arch)) batch.set(arch, {items: [], generated: new Set(), locators: new Set(), timeout: 30000});
                const group = batch.get(arch);
                for (const file of profile.generatedInputs ?? []) group.generated.add(file);
                for (const file of profile.generatedPaths ?? []) {
                    group.generated.add(file);
                    group.locators.add(file);
                }
                group.items.push(...items.map(item => ({...item, profile:name})));
                group.timeout = Math.min(group.timeout, profile.timeout ?? 30000);
            }
        }
        runs.set(name, {profile, frozen: prebuildInputs(profile), layer, batch});
        const buildTargets = batch ? [...new Set(profile.cases.map(item => item.separateProcess ? item.unitTarget : 'unit-' + path.basename(item.image)))]
            : managed && !integration && profile.cases.length < profiles[name].cases.length
            ? profile.cases.map(item => item.unitTarget ?? item.image)
            : profile.targets ?? [profile.target ?? name];
        if (batch && name === 'ccpu-abi') buildTargets.push('ccpu-leaf', 'ccpu-neg64');
        for (const architecture of profile.architectures ?? ['x86']) {
            for (const prerequisite of profile.prerequisites ?? [])
                targets.unshift({architecture, ...prerequisite});
            for (const target of buildTargets)
                targets.push({architecture, graph: buildGraph(profile), target});
            if (managed) {
                selectedCases.push(...profile.cases.map(item => ({profile: name, case: item.name ?? item.image,
                    architecture, workerModule: Boolean(batch && profile.worker), workerImage: buildGraph(profile) === 'worker' ? item.image : undefined,
                    component: item.component ?? profile.component})));
            }
        }
    }
    if (managed) {
        assert(integration || cpuUnits || selectedCases.length, 'No audited native units were selected');
        timings.selectedCases = selectedCases;
        // One x86 worker graph, one keep-going build. Each negative target
        // must still match its own compiler failure exactly once.
        if (runs.has('modesw-guards') && runs.has('ccpu-abi')) {
            const abi = runs.get('ccpu-abi').profile;
            const guards = runs.get('modesw-guards').profile;
            const checks = [guards.audit, abi.audit];
            abi.audit = () => Object.assign({}, ...checks.map(check => check()));
            delete guards.audit;
        }
        // CRT link failures and WOW capacity rejection share the x86 WOW graph.
        // Keep the compile-only profile's input receipt in its own directory.
        const wow = 'wow-user-declarations';
        if (runs.has('crt-runtime-unit') && runs.has(wow)) {
            const crt = runs.get('crt-runtime-unit').profile;
            const declarations = runs.get(wow).profile;
            const checkCrt = crt.audit;
            crt.audit = (cache, out, evidence) => {
                const inputs = path.join(output, wow);
                if (!evidence) fs.mkdirSync(inputs);
                return { ...checkCrt(cache, out), ...declarations.audit(cache, inputs, evidence) };
            };
            runs.delete(wow);
        }
    }

    timings.preparationMs = duration(start);
    const unit = managed && !integration;
    return {targets, timings, execute, verifyBuild};

    async function verifyBuild() {
        assert(unit && buildTestInputs);
        for (const [name, {profile, frozen}] of runs) {
            if (!profile.audit) continue;
            const destination = path.join(output, name);
            fs.mkdirSync(destination);
            timings.evidence ??= {};
            const evidence = timings.evidence[name] = {};
            await runProfile(name, profile, destination, frozen, {
                memory, unit, buildOnly: true, rejections: timings.rejections, evidence
            }, ObjectPath);
        }
    }

    async function execute(build, schedule) {
        try {
            if (build && (!unit || buildTestInputs)) await build(targets, output, timings.builds);
            if (unit && buildTestInputs) return await verifyBuild();
            const names = managed ? [...runs.keys()] : selected;
            const separate = name => schedule ? runs.get(name).batch ?? name : null;
            const env = managed && !integration ? {...process.env} : undefined;
            await runCaseLanes(names, separate, timings.cases, async (name, cases) => {
                const destination = names.length > 1 ? path.join(output, name) : output;
                if ((!managed || integration) && destination !== output) fs.mkdirSync(destination);
                const {profile, frozen, batch} = runs.get(name);
                const local = {batch, cases, memory, unit, cwd: cwd ?? output, processes: 0, shared: timings.shared, rejections: timings.rejections, env};
                if (managed && !integration) {
                    timings.evidence ??= {};
                    local.evidence = timings.evidence[name] = {};
                }
                await runProfile(name, profile, destination, frozen, local, ObjectPath);
                timings.processes += local.processes;
            }, schedule, name => {
                const {profile, layer} = runs.get(name);
                return unitPriority(layer, profile.cases.length);
            });
            if (managed && !integration) for (const [file, hash] of frozenInputs)
                assert.equal(hashFile(file), hash, 'Fixture input changed: ' + file);
            if (managed) planCases(timings.selectedCases.filter(row => !timings.shared?.includes(row)))(timings.cases);
        } finally {
            if (!memory) writeJson(path.join(output, 'timings.json'), { ...timings, elapsedMs: duration(start) });
        }
        if (managed && !memory) console.log('PASS ' + timings.cases.length + ' audited native runs; ' +
            (timings.outsideSelection?.length ?? 0) + ' other cases listed in timings.json');
    }
}

if (import.meta.main) {
    const options = fixtureOptions(['Suite', 'OutputRoot'], ['Architecture', 'Only', 'CpuPlan', 'Object']);
    const plan = options.CpuPlan && JSON.parse(fs.readFileSync(options.CpuPlan, 'utf8'));
    if (plan) assert(Object.keys(plan).every(name => Object.hasOwn(profiles, name)), 'Unknown CPU replay suite');
    const job = prepareNative({...options, plan});
    await job.execute(buildUnitGroups);
}
