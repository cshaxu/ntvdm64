import { planCases } from './case-plan.mjs';
import { includesOwner } from './layers.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, hashBytes, hashFile, repo, runOwned, writeJson } from '../fixture-process.mjs';
import { x87Cases } from './ccpu-x87-cases.mjs';
import { buildUnitGroups, unitCpuProfile, unitProductRoot } from './unit-targets.mjs';

import { verifyWowRegistration } from '../../integration/observation/verify-wow32-registration-surface.mjs';

const observation = 'test/integration/observation/';
function controlUnit(component, binary, marker) {
    return {
        component, testKind: 'unit', cache: 'msvc-x86-release/call-boundaries-native',
        cases: [{ image: 'bin/' + binary, name: 'body', copyAs: binary + '.exe', marker }]
    };
}

const profiles = {
    'original-dde-data-boundary':
        controlUnit('non-mvdm', 'wow_original_dde_free_fixture', /WOW_ORIGINAL_DDE_FREE_OK/),
    'window-access-boundary':
        controlUnit('compat', 'wow_window_client_message_fixture', /WOW_CONTROL_MESSAGE_BINDING failures=0/),
    'original-user-capture-boundary':
        controlUnit('non-mvdm', 'wow_user_capture_fixture', /WOW_USER_CAPTURE errors=0 real_tls=1 real_conversion=1/),
    'edit-conversion-unit':
        controlUnit('compat', 'wow_edit_conversion_fixture', /conversion_transport_failures=0/),
    'edit-drawing-resource-boundary':
        controlUnit('compat', 'wow_edit_drawing_resources_fixture', /edit-drawing-resources failures=0/),
    'original-edit-memory-unit':
        controlUnit('non-mvdm', 'wow_edit_memory_callbacks_fixture', /WOW_EDIT_ORIGINAL_MEMORY_MACROS failures=0/),
    'dialog-template-boundary':
        controlUnit('non-mvdm', 'wow_dialog_template_fixture', /dialog_template_failures=0/),
    'dialog-creation-entry-unit':
        controlUnit('compat', 'wow_dialog_creation_entry_fixture', /dialog-creation-entry failures=0/),
    'dialog-keyboard-boundary':
        controlUnit('compat', 'wow_dialog_keyboard_entry_fixture', /dialog-keyboard-entry failures=0/),
    'wow-default-original-fixture-unit':
        controlUnit('non-mvdm', 'wow_default_original_fixture', /original-default failures=0/),
    'wow-default-window-binding-fixture-unit':
        controlUnit('compat', 'wow_default_window_binding_fixture', /default_window_binding_failures=0/),
    'wow-dialog-call-fixture-unit':
        controlUnit('compat', 'wow_dialog_call_fixture', /dialog-call failures=0/),
    'wow-dialog-context-fixture-unit':
        controlUnit('compat', 'wow_dialog_context_fixture', /dialog_context_failures=0/),
    'control-fnid-boundary':
        controlUnit('wow32-dll', 'wow_control_fnid_fixture', /WOW_CONTROL_FNID errors=0/),
    'crt-runtime-unit': {
        component: 'lib-win32', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [{ image: 'tests/crt/production', name: 'format-scan',
            marker: /PASS CRT compatibility formatting, scanning and failure/ }]
    },
    'wow-def-window-bits-unit': {
        component: 'wow32-dll', testKind: 'unit',
        cache: 'msvc-x86-release/call-boundaries-native',
        cases: [{ image: 'bin/wow_def_window_bits_fixture', name: 'bounded-message-bitmap',
            copyAs: 'window-bits.exe', marker: /WOW_DEF_WINDOW_BITS_BOUNDARY_OK/ }]
    },
    'original-default-messages-unit': {
        component: 'non-mvdm', testKind: 'unit',
        cache: 'msvc-x86-release/call-boundaries-native',
        cases: [{ image: 'bin/wow_default_messages_fixture', name: 'message-table-initialization',
            copyAs: 'default-messages.exe', marker: /default_messages_failures=0/ }]
    },
    'wow-generic-helper-unit': {
        component: 'mvdm-host', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [{ image: 'wow-generic-helper-unit', name: 'calling-convention',
            marker: /generic helper checks: errors=0 exception=1/ }]
    },
    'wow-task-close-result': {
        component: 'wow32-dll', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [
            { image: 'task-close-result', marker: /WOW_TASK_CLOSE_RESULT/ },
            { image: 'task-close-result-failures', args: ['--failures'], marker: /WOW_TASK_CLOSE_FAILURES .*balanced=1/ }
        ]
    },
    'wow-generic-thunk-unit': {
        component: 'mvdm-host', testKind: 'unit', cache: 'msvc-x86-release/wow32',
        cases: [{ image: 'wow-generic-thunk-unit', name: 'argument-order-and-stack',
            marker: /^errors=0\r?$/m }]
    },
    'original-large-string-unit': {
        component: 'non-mvdm', testKind: 'unit',
        cache: 'msvc-x86-release/call-boundaries-native',
        cases: [{ image: 'bin/wow_original_large_string_test', name: 'bounded-string',
            copyAs: 'large-string.exe', marker: /WOW_ORIGINAL_LARGE_STRING_OK/ }]
    },
    'vjoy-gameport': {
        component: 'mvdm-host', worker: true, testKind: 'unit', cases: [
            { image: 'vjoy-gameport-test', marker: /^VJOY_GAMEPORT_PASS/m }
        ]
    },
    'softpc-observer-error': {
        component: 'compat', testKind: 'unit',
        architectures: ['x86', 'x64'], evidence: true, inOutput: true, timeout: 20000,
        frozenInputs: ['src/compat/mvdm_softpc_observation.c', 'test/compat/softpc_observer_error_test.c'],
        cases: ['disabled', 'long', 'missing', 'enabled'].map(mode => {
            const trace = mode === 'missing' ? 'absent/trace.txt' : mode + '.trace';
            return { image: 'softpc-observer-error', name: mode, args: [trace, mode],
                marker: /OBSERVER_LAST_ERROR result=0/,
                artifacts: { [trace]: mode === 'enabled'
                    ? [/fixture cr0=00000001 cr3=00000002 csip=0003:0004 dsbase=00000005 dslimit=00000006/]
                    : null } };
        })
    },
    'redirector-async': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        evidence: true, inOutput: true, timeout: 10000,
        cases: [{ image: 'redirector_async_publication_test', name: 'result',
            markers: [/assertions=28 failures=0/, /PASS ended guest memory cannot publish/,
                /PASS failure does not publish later completion words/] }],
        frozenInputs: ['src/compat/mvdm_redirector_async.c', 'test/compat/redirector_async_publication_test.c']
    },
    'wow-module-alias': {
        component: 'mvdm-host', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/mvdm-host/wow32/wole2.c', 'test/mvdm-host/wow32/wow_module_alias_fixture.c'],
        generatedInputs: ['module-alias.exe.map'], map: { file: 'module-alias.exe.map' },
        cases: [{ image: 'module-alias', name: 'run', copyAs: 'fixture.exe',
            marker: /^WOW_MODULE_ALIAS_BOUNDS_AND_LIFETIME_OK\r\n$/ }]
    },
    'wow-capture-contracts': {
        component: 'compat', testKind: 'host-integration',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/compat/wow_user_object_bindings.c', 'src/compat/wow_window_capture.c',
            observation + 'wow_native_capture_reacquire_fixture.c', observation + 'wow_native_chain_capture_fixture.c'],
        generatedInputs: ['chain_exact_body.h', 'capture_exact_body.h'],
        cases: [
            { image: 'wow-capture-chain', name: 'chain', markers: [
                ...[0, 1, 2].map(edge => new RegExp('^edge=' + edge +
                    ' same-pid=1 valid-native-interleave=1 mixed-rejected=1 error=13 live-accepted=1\\r?$', 'm')),
                /NATIVE_CHAIN_CONTROL errors=0 production-cause-proven=0/
            ] },
            { image: 'wow-capture-reacquire', name: 'reacquire',
                marker: /CAPTURE_REACQUIRE cases=15 errors=0 production-cause-proven=0/ }
        ],
        note: 'Native capture controls on an isolated desktop.'
    },
    'wow-callback-abort-ccpu': {
        testKind: 'host-integration',
        worker: true, evidence: true, inOutput: true, timeout: 180000,
        frozenInputs: ['c_main.c', 'c_xtrn.c', 'ntthread.c'].map(file => 'src/mvdm-host/softpc.new/base/ccpu386/' + file),
        generatedInputs: ['wow-callback-abort-ccpu.exe.map'],
        map: { file: 'wow-callback-abort-ccpu.exe.map', required: [
            /\s_ccpu386SimulatePtr\s+[^\r\n]+wow_abort_tls\.obj/,
            /\s_call_cpu_function\s+[^\r\n]+wow_abort_ccpu\.obj/,
            /\s_c_cpu_simulate\s+[^\r\n]+c_main\.obj/
        ] },
        cases: [{ image: 'wow-callback-abort-ccpu', name: 'frames', args: ['--frames'],
            testKind: 'unit', component: 'mvdm-host', unitTarget: 'wow-callback-abort-ccpu.exe',
            marker: /CCPU_FRAMES_OK nested=1 consumed=1 reuse=1 last-error=1/ },
            { image: 'wow-callback-abort-ccpu', name: 'verify', args: ['--verify'],
            markers: [/CCPU_INTERFACE_OK/, /CCPU_CONTROL_OK/], count: [/CCPU_ABORT_OK thread=/g, 3] }]
    },
    'wow-dispatch-exception': {
        component: 'mvdm-host', testKind: 'host-integration',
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
        frozenInputs: ['tools/build/wow32/templates/wow32-dll-entry-bridge.c',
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
        testKind: 'host-integration',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 60000,
        generatedPaths: ['input-membership-object.txt'],
        frozenInputs: ['test/integration/wow-host/wow_input_lifetime_fixture.c',
            'test/integration/wow-host/wow_input_queue_witness.h', 'src/compat/wow_input_membership.c',
            'test/compat/wow_input_membership_fixture.c',
            ...['wow_native_input_group_fixture', 'wow_native_input_focus_fixture']
                .map(stem => 'test/integration/wow-host/' + stem + '.c'),
            'src/compat/wow_input_group_lifetime.c', ...['wow_input_group_lifetime.h', 'wow_input_group_bindings.h',
                'wow_task_order_bindings.h'].map(file => 'src/compat/include/' + file)],
        cases: [
            { image: 'wow_native_input_group_fixture', name: 'group', args: ['--verify'], timeout: 30000,
                marker: /WOW_NATIVE_INPUT_GROUP errors=0 .*naive_join_split=1 maintained_join=1 repeated=1/ },
            { image: 'wow_native_input_focus_fixture', name: 'focus', args: ['--verify'], timeout: 30000,
                marker: /WOW_NATIVE_INPUT_FOCUS errors=0 private_desktop=1 capture=1 callbacks=0/ },
            { image: 'wow_input_membership_fixture', name: 'membership-original', args: ['--verify'], timeout: 30000,
                component: 'compat', testKind: 'unit', unitTarget: 'wow_input_membership_fixture.exe',
                marker: /WOW_INPUT_MEMBERSHIP errors=0 .*original_fixed_point=1 pre_tdb=1 explicit_edge=1 release=1 rejoin=1/ },
            { image: 'wow_input_lifetime_fixture', name: 'membership', args: ['--verify'], markerOnStderr: true,
                markers: [/INPUT_NATIVE_CONTROL private_caret=1 before_group=1/,
                    /WOW_INPUT_LIFETIME errors=0 original_components=1 private_native=1 allocation_failures=3 idempotent=1 external_reference=1 origin_exit=1 rejoin=1 middle_exit=1 last_exit=1 scratch_escape=0 live=0/] },
            { image: 'wow_input_lifetime_fixture', name: 'terminal', args: ['--native-failure'], expectedExit: 91,
                markerOnStderr: true, marker: /INPUT_TERMINAL stage=input-native-attach error=5 attaches=3/ }
        ],
        note: 'Supplementary private-desktop caret and attachment fixture with a controlled failure seam.'
    },
    'wow-native-queue-order': {
        component: 'non-mvdm', testKind: 'host-reference',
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
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        generatedInputs: ['build.ninja', 'extension-original-frame.exe.map'],
        frozenInputs: ['src/mvdm-host/wow32/wow32.h', 'src/mvdm-host/inc/softpc.h', 'src/mvdm-host/wow32/wcall16.c',
            'src/mvdm-host/wow32/wmmedia.c', 'src/compat/wow_callback_frame_lease.c', 'src/compat/wow_user_native_extension.c',
            ...['wow_callback_frame_lease.h', 'wow_user_native_extension.h', 'wow_native_extension_provider.h']
                .map(file => 'src/compat/include/' + file), 'test/support/wow_native_extension_provider.h',
            'test/integration/wow-class/wow_native_extension_boundary_fixture.c',
            ...['wow_callback_abort_fixture', 'wow_original_callback_frame_fixture',
                'wow_public_callback_rejection_fixture'].map(stem => 'test/mvdm-host/wow32/' + stem + '.c')],
        cases: [
            { image: 'extension-extension', name: 'extension', args: ['--verify'], testKind: 'host-integration',
                marker: /WOW_NATIVE_EXTENSION_BOUNDARY errors=0 .*unwind=1 reject=1 result_error=1 native_loader=1 tid32_native_sync=1 mm_private_exports=11/ },
            { image: 'extension-mm-body', name: 'mm-body', args: ['--verify'], testKind: 'host-integration',
                marker: /WOW_ORIGINAL_MM_EXTENSION errors=0 actual_body=1 five_args=1 directory_order=1 zero_target=1 exception=1 tid32_through_original=1/ },
            { image: 'extension-rejection', name: 'rejection', args: ['--verify'],
                component: 'mvdm-host', testKind: 'unit', unitTarget: 'wow-extension-rejection',
                marker: /WOW_PUBLIC_CALLBACK_REJECTION errors=0 .*invalid_size_untouched=1 no_guest_entry=1/ },
            { image: 'extension-original-frame', name: 'frame-and-abort', args: ['--verify-all'],
                component: 'mvdm-host', testKind: 'unit', unitTarget: 'wow-extension-original-frame',
                marker: /PASS selected CallBack16/,
                counts: [[/ORIGINAL_CALLBACK_FRAME phase=/g, 4], [/CALLBACK_ABORT_OK name=/g, 11]] }
        ]
    },
    'wow-capture-required-root': {
        component: 'compat', testKind: 'unit',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/compat/wow_user_object_bindings.c', 'src/compat/wow_window_capture.c',
            'test/compat/wow_required_root_capture_fixture.c'],
        generatedInputs: ['required_root_capture_body.h'],
        cases: [{ image: 'wow-capture-required-root', name: 'body', copyAs: 'unit.exe', requireX86: true,
            marker: /REQUIRED_ROOT_CAPTURE errors=0 / }]
    },
    'wow-reverse-construction': {
        component: 'mvdm-host', testKind: 'unit',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/non-mvdm/public/internal/windows/inc/wowuserp.h', 'src/mvdm-host/inc/wowcmpat.h',
            'tools/build/fixtures/wow-reverse-construction.cmake', 'src/mvdm-host/inc/wow.h',
            ...['walias.h', 'wstruc.h', 'wstruc.c', 'wmsgem.c', 'wmsglb.c', 'wmsg16.c'].map(file => 'src/mvdm-host/wow32/' + file),
            'test/mvdm-host/wow32/wow_reverse_construction_fixture.c'],
        generatedInputs: ['reverse_types.h', 'reverse_exact.h', 'reverse_xp_contract.h'],
        cases: [{ image: 'wow-reverse-construction', name: 'body-candidate', copyAs: 'unit.exe',
            marker: /REVERSE_CONSTRUCTION failures=0 scenarios=21 buffer=\d+ record=\d+/ }],
        note: 'Exact-source thunks plus native USER32 list tab lifecycle.'
    },
    'wow-resource-calls': {
        component: 'mvdm-host',
        evidence: true, inOutput: true, timeout: 30000,
        cases: [
            { image: 'wow-cursor-call', name: 'cursor-run', copyAs: 'cursor.exe', testKind: 'unit',
                marker: /WOW_CURSOR_CALL_ORDER errors=0 cases=3 output=3 aliases=3 output_errors=0 alias_errors=0 return_errors=0/ },
            { image: 'wow-bitmap-call', name: 'bitmap-run', copyAs: 'bitmap.exe', testKind: 'unit',
                marker: /WOW_BITMAP_CALL_ORDER errors=0 output=2/ },
            { image: 'wow-cursor-resource', name: 'cursor-resource-binding',
                component: 'compat', testKind: 'host-integration',
                markers: [/WOW_CURSOR_RESOURCE_BOUNDARY_OK/, /stock_shared=1/, /invalid_resource_refused=1/],
                count: [/^icon=.*created=1/gm, 6] }
        ]
    },
    'wow-cursor-resource-route': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        evidence: true, frozenInputs: ['src/compat/wow_private_user_compat.c',
            'src/compat/include/wow_private_user_compat.h', 'test/compat/wow_cursor_resource_route_fixture.c'],
        cases: [{ image: 'wow-cursor-resource-route',
            marker: /WOW_CURSOR_RESOURCE_ROUTE_PASS memory=2 named=2 rejected=2 provider_failure=2/ }]
    },
    'wow-shell-callback': {
        component: 'compat', testKind: 'host-integration',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['src/compat/wow_shell_callback.c', 'test/compat/wow_shell_scope_fixture.c',
            observation + 'wow_shell_callback_probe.c'],
        generatedInputs: ['shell-callback-profile.txt'],
        identityInputs: [path.join(process.env.SystemRoot || 'C:/Windows', 'SysWOW64/shell32.dll')],
        cases: ['adapter', 'adapter-outer', 'native', 'native-outer'].map(name => ({
            image: 'shell-callback-' + name, name, outputs: [name + '-native-fallback.txt'],
            markers: [
                /PASS modern WOWShellExecute/,
                ...(name.startsWith('adapter') ? [/PASS actual adapter/] : []),
                ...(name === 'adapter' ? [/PASS actual adapter exception propagation/] : []),
                ...(name.endsWith('outer') ? [/PASS provider invoked again after outer unwind/] : [])
            ]
        }))
    },
    'wow-bitmap': {
        component: 'mvdm-host', testKind: 'host-integration',
        cache: 'msvc-x86-release/wow32', evidence: true, inOutput: true, timeout: 60000,
        cases: [
            { image: 'bitmap-binding', name: 'binding-run', markers: [/WOW_BITMAP_BINDING_OK/,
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
        cache: 'msvc-x86-release/wow32', evidence: true, cases: [],
        generatedPaths: ['public-memory-abi-object.txt'],
        frozenInputs: ['test/mvdm-host/wow32/wow_public_memory_abi_fixture.c'],
        note: 'WOW_PUBLIC_MEMORY_ABI_OK (production /Gz compilation only)'
    },
    'wow-registry-shutdown': {
        component: 'compat', testKind: 'unit',
        cache: 'msvc-x86-release/wow32', evidence: true, timeout: 30000,
        generatedPaths: ['registry-shutdown-provider.txt'],
        frozenInputs: ['test/compat/wow_registry_shutdown_fixture.c', 'test/compat/wow_registry_fixture_support.h'],
        cases: [{ image: 'registry-shutdown', name: 'fixture', copyAs: 'fixture.exe',
            marker: /WOW_REGISTRY_POPULATED_SHUTDOWN_OK/ }]
    },
    'wow-registry-lease': {
        component: 'compat', testKind: 'unit', cache: 'msvc-x86-release/wow32', timeout: 30000,
        cases: [{ image: 'wow-registry-lease', args: ['--unit'], marker: /WOW_REGISTRY_LEASE_UNIT_PASS tokens=4096/ }],
        frozenInputs: ['src/compat/wow_registry_binding.c', 'test/compat/wow_registry_lease_fixture.c',
            'test/compat/wow_registry_fixture_support.h']
    },
    'wow-registry-provider': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'], inOutput: true, timeout: 40000,
        cases: [{ image: 'wow-registry-provider', args: ['fixture.reg'], marker: /PROVIDER concurrent_reads=2000 writes=32 native_and_wow=1 exception_unlock=1 absent_null=1/ }],
        frozenInputs: ['src/compat/mvdm_shadow_registry.c', 'src/compat/wow_registry_binding.c', 'test/compat/wow_registry_provider_fixture.c']
    },
    'wow-registration-trace': {
        component: 'compat', testKind: 'unit', cache: 'msvc-x86-release/wow32', inOutput: true,
        cases: [{ image: 'wow-registration-trace', args: ['registration.trace'], marker: /WOW_REGISTRATION_TRACE_LAST_ERROR cases=12 failures=0/ }],
        generatedInputs: ['wow-registration-trace.inc'],
        frozenInputs: ['src/compat/wow_user_registration_state.c', 'test/compat/wow_registration_trace_error_fixture.c']
    },
    'wow-callback-cost-unit': {
        testKind: 'diagnostic-control',
        evidence: true, inOutput: true, timeout: 30000,
        frozenInputs: ['fixture.c', 'data.h', 'instrument.h', 'dispatch.h', 'probe.h']
            .map(suffix => observation + 'wow_callback_cost_' + suffix),
        cases: [{ image: 'wow-callback-cost-unit', name: 'fixture', copyAs: 'fixture.exe', args: ['--control'],
            marker: /CALLBACK_COST_UNIT errors=0 nested=1 exact_result_error=1 rejection=1 exception=1 untracked=1 readonly=1 overflow=1 negative_states=9 negative_identities=3 handles=([0-9]+)\/\1 phase_tls=1/ }]
    },
    'wow-page-cost-unit': {
        testKind: 'diagnostic-control',
        evidence: true, inOutput: true, timeout: 15000,
        frozenInputs: ['fixture.c', 'data.h', 'probe.h', 'instrument.h'].map(suffix => observation + 'wow_page_cost_' + suffix),
        cases: [{ image: 'wow-page-cost-unit', name: 'fixture', copyAs: 'ntvdm.exe', args: ['--control'],
            marker: /PASS nested inclusive counters, LastError, real read-only snapshot and five rejected diagnostic identities\/states/ }]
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
            { image: 'wow-boundary-keyboard', name: 'keyboard', args: ['--controlled'], marker: /cases=7 failures=0/ }
        ],
        frozenInputs: ['src/compat/wow_ole_descriptor.c', 'src/mvdm-host/wow32/wuclip.c', 'src/mvdm-host/wow32/wkbman.c'],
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
        component: 'mvdm-host',
        cases: ['embedding_root', 'fax_failure', 'font_output'].map(name => ({
            image: 'wow-output-' + name, name, artifacts: { 'NTVDM.REG': null },
            testKind: name === 'fax_failure' ? 'unit' : 'host-integration'
        })),
        inOutput: true, evidence: true, timeout: 10000,
        environment: out => ({ ...process.env, T478_EMBEDDING_ROOT: out })
    },
    'wow-dib-contracts': {
        component: 'mvdm-host', testKind: 'unit',
        cases: ['failure_cleanup', 'retirement'].map(name => ({ image: 'wow-dib-' + name, name })),
        inOutput: true, timeout: 10000
    },
    'wow-provider-contracts': {
        component: 'mvdm-host', testKind: 'unit',
        cases: ['spool_failure', 'spool_loader_failure', 'winsock_rundown'].map(name => ({
            image: 'wow-provider-' + name, name
        })),
        inOutput: true, timeout: 10000
    },
    'wow-font-contracts': {
        component: 'compat',
        testKind: 'host-integration',
        cases: ['glyph', 'etm', 'etm-native', 'tracking', 'tracking-search'].map(name => ({
            image: 'wow-font-' + name, name,
            testKind: ['etm', 'tracking'].includes(name) ? 'unit' : 'host-integration'
        }))
    },
    'wow-metafile-host': {
        testKind: 'host-integration',
        cases: [{ image: 'wow-metafile-host', name: 'result', outputs: ['roundtrip.wmf'], marker: /WOW_METAFILE_PUBLIC_HOST_OK/i }]
    },
    'wow-start-glass-forwarding': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        cases: [{ image: 'wow-start-glass-forwarding', marker: /WOW_START_GLASS errors=0 forwards=3 missing=2/ }],
        frozenInputs: ['src/compat/wow_start_glass.c', 'test/compat/wow_start_glass_fixture.c']
    },
    'wow-session-contracts': {
        component: 'compat', testKind: 'unit', architectures: ['x86', 'x64'],
        evidence: true, frozenInputs: ['src/compat/wow_user_session_binding.c',
            'src/compat/wow_user_runtime.c', 'src/compat/host_context.c',
            'test/compat/wow_user_session_binding_fixture.c', 'test/compat/wow_user_runtime_fixture.c'],
        cases: [{ image: 'wow-session-binding',
            marker: /WOW_USER_SESSION_BINDING errors=0 child=1 lifecycle=1 attach_rollback=1 terminal_retry=1/ },
        { image: 'wow-runtime-independent', marker: /WOW_USER_RUNTIME errors=0 peer=1 callout_reacquire=1/ }]
    },
    'wow-file-contracts': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [
            { image: 'wow-file-file_attributes_cleanup' },
            { image: 'wow-file-current_directory', marker: /WOW_CURRENT_DIRECTORY error=0 exact=259 short=261 stale=0/ },
            { image: 'wow-file-known_dll' },
            { image: 'wow-file-profile_selection', marker: /WOW_PROFILE_SELECTION null=1 qualified=1 fallback=1 shadow=1/ },
            { image: 'wow-file-module_filename_boundary', marker: /overlap allocated=2 flushed=2/ }
        ],
        inOutput: true, timeout: 30000
    },
    'native-hook-packet': {
        component: 'common', testKind: 'unit',
        cases: [{ image: 'native-hook-packet' }],
        architectures: ['x86', 'x64']
    },
    'worker-io-connection': {
        component: 'worker-base', testKind: 'unit',
        cases: [{ image: 'worker-io-connection', marker: /^PASS worker I\/O acquisition/m }],
        architectures: ['x86', 'x64']
    },
    'native-launch-codec': {
        component: 'common', testKind: 'unit',
        cases: [{ image: 'native-launch-codec', marker: /^PASS native launch codec round-trip/m }],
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
    ...Object.fromEntries(['page', 'span'].map(kind => {
        const image = 'ccpu-x87-' + kind + '-test';
        return [image, {
            component: 'mvdm-host', testKind: 'unit', worker: true, target: image + '.exe',
            inOutput: true, timeout: 30000,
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
        component: 'mvdm-host', testKind: 'unit', worker: true, target: 'ccpu-memory-suite.exe',
        inOutput: true, timeout: 30000,
        cases: [{ name: 'ccpu-high-linear-page-test', image: 'ccpu-memory-suite', args: ['high-linear-page'], markers: [
            /CCPU_CONDITIONAL_TRANSFER_MATRIX cases=13824 failures=0 legacy_high_ip16_included=1/,
            /CCPU_HIGH_LINEAR_PAGE_BOUNDARY_OK/
        ] }]
    },
    'ccpu-event-consumers': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [{ image: 'ccpu-event-consumers', name: 'result', recordExit: true }],
        worker: true, inOutput: true, timeout: 10000
    },
    'wow-dde': {
        component: 'mvdm-host', testKind: 'unit',
        cases: Object.entries({
            // The invalid empty-list deletion case was retired in 277ca306a.
            alias: /DDE_ALIAS cases=289 errors=0 nodes=0 guest_proof=0 transport_proof=0/,
            execute: /DDE_EXECUTE cases=76 errors=0 modes=7 guest_proof=0/,
            conversion16: /conversion16_errors=0 guest_proof=0/,
            conversion32: /conversion32_errors=0 guest_proof=0/
        }).map(([name, marker]) => ({ name, image: 'wow-dde-' + name, marker, reject: /^FAIL /m,
            ...(name.startsWith('conversion') ? { lineCount: name === 'conversion16' ? 56 : 48 } : {}) })),
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-copydata-lifetime': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [{ image: 'wow-copydata-lifetime', name: 'body', copyAs: 'unit.exe', markers: [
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
            { image: 'wow-common-dialog-boundary', name: 'body', copyAs: 'unit.exe', testKind: 'unit',
                marker: /COMMON_DIALOG_BOUNDARIES errors=0 leaves=7 scenarios=42 guest_proof=0/i },
            { image: 'wow-common-dialog-reference', name: 'native-reference', copyAs: 'native.exe', testKind: 'host-reference',
                marker: /NATIVE_COMMDLG_REFERENCE_RESULT errors=0 modes=2/i }
        ],
        frozenInputs: ['src/compat/wow_common_dialog_calls.c', 'test/compat/wow_common_dialog_calls_fixture.c',
            'test/integration/observation/wow_native_common_dialog_reference.c'],
        generatedInputs: ['common_dialog_exact_body.h'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-hook-native-binding': {
        component: 'compat', testKind: 'unit',
        cases: [{ image: 'wow-hook-native-binding', name: 'fixture', copyAs: 'fixture.exe', args: ['--boundary'],
            marker: /WOW_HOOK_NATIVE_BOUNDARY errors=0 calls=24 local=17 global=1 invalid=1 null=1 mismatch=1 callback=1 dead=1 foreign=1 handles=([0-9]+)\/\1/i }],
        frozenInputs: ['test/compat/wow_hook_native_binding_fixture.c', 'src/compat/wow_hook_native_binding.c',
            'src/compat/include/wow_hook_native_binding.h'],
        note: 'Unit argument seam only; real native/USER16 hook execution remains required.',
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-hard-error-decoder': {
        component: 'ntvdm-exe', testKind: 'unit',
        cases: [{ image: 'wow-hard-error-decoder', name: 'fixture', copyAs: 'fixture.exe',
            marker: /PASS source-slot\/default\/cancel decoder contract/i, count: [/^PASS /gm, 6] }],
        identityInputs: ['src/ntvdm-exe/win32/wow_hard_error_dialog.c', 'src/ntvdm-exe/win32/wow_hard_error_decoder.c',
            'src/ntvdm-exe/win32/wow_hard_error_dialog.h', 'test/ntvdm-exe/win32/wow_hard_error_request_fixture.c',
            'test/ntvdm-exe/win32/wow_hard_error_decoder_fixture.c'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-winsock-provider': {
        component: 'mvdm-host', testKind: 'host-reference',
        cases: [{ image: 'wow-winsock-provider', name: 'probe', copyAs: 'probe.exe', markerOnStderr: true,
            marker: /WINSOCK_PROVIDER result=0 stage=restore hook calls=[1-9]\d* foreign=0 outside_blocking=0 cancel=0 error=0/i }],
        identityInputs: ['test/integration/observation/wow_winsock_provider_probe.c',
            ...['wsock32.dll', 'ws2_32.dll'].map(file => path.join(process.env.SystemRoot || 'C:/Windows', 'SysWOW64', file))],
        evidence: true, timeout: 20000
    },
    'wow-owned-read': {
        component: 'compat', testKind: 'unit',
        cases: [{ image: 'wow-owned-read', name: 'body', copyAs: 'unit.exe', args: ['--fast'], requireX86: true,
            marker: /OWNED_VIEW_READ errors=0 selected=fast /i }],
        frozenInputs: ['src/compat/mvdm_softpc_wow_page_domain.c', 'test/compat/wow_owned_view_read_fixture.c'],
        generatedInputs: ['owned_view_read_body.h'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-file-cache': {
        component: 'mvdm-host', testKind: 'unit',
        cache: 'msvc-x86-release/wow32',
        cases: [{ image: 'wow-file-cache', name: 'fixture', copyAs: 'cache-test.exe', requireX86: true,
            marker: /WOW_FILE_CACHE checks=[1-9][0-9]* failures=0/ }],
        generatedPaths: ['file-cache-production-object.txt'],
        frozenInputs: ['tools/build/wow32/file-cache-test.cmake'],
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-return-unwind': {
        component: 'compat', testKind: 'unit',
        cases: [
            { image: 'wow-unwind-class_copy', name: 'ClassCopy', copyAs: 'class-copy.exe',
                requireX86: true, marker: /CLASS_COPY_BODY_UNWIND errors=0 / },
            { image: 'wow-unwind-native_wait_publication', name: 'NativeWaitPublication',
                copyAs: 'native-wait-publication.exe', requireX86: true,
                marker: /NATIVE_WAIT_PUBLICATION_BODY errors=0 / }
        ],
        frozenInputs: ['src/compat/mvdm_softpc_wow_page_domain.c', 'src/compat/wow_user_task_lifecycle.c',
            'test/compat/wow_class_copy_unwind_fixture.c', 'test/compat/wow_native_wait_publication_fixture.c',
            'tools/build/fixtures/wow-return-unwind.cmake'],
        generatedInputs: ['class_copy_body.h', 'native_wait_publication_body.h'],
        note: 'Exact source-body controls with lower-service stand-ins.',
        evidence: true, inOutput: true, timeout: 30000
    },
    'wow-parameter-map': {
        component: 'mvdm-host', testKind: 'unit',
        cases: [{ image: 'wow-parameter-map', name: 'body', copyAs: 'unit.exe',
            marker: /PARAMETER_MAP failures=0 scenarios=67 reverse=148 buffer=84 forward=72/i }],
        frozenInputs: [
            ...['wow.h', 'wowusr.h', 'wowcmpat.h'].map(file => 'src/mvdm-host/inc/' + file),
            ...['walias.h', 'wmdisp32.h', 'wparam.h', 'wcall16.h', 'wparam.c', 'wmsg16.c',
                'wmsgcb.c', 'wmdisp32.c', 'wcntl32.c', 'wuwind.c'].map(file => 'src/mvdm-host/wow32/' + file),
            'src/non-mvdm/public/internal/windows/inc/wowuserp.h',
            ...['wow_message_lifetime.h', 'wow_message_progress.h', 'wow_control_message_abi.h'].map(file => 'src/compat/include/' + file),
            'test/mvdm-host/wow32/wow_parameter_map_fixture.c'
        ],
        generatedInputs: ['parameter_types.h', 'parameter_map_records.h', 'parameter_cache.h', 'parameter_exact.h']
            .map(file => 'parameter-map/' + file),
        note: 'Selected original release cache and exact extracted bodies with actual finalizer; lower services doubled.',
        evidence: true, inOutput: true, timeout: 30000
    }
};

const snapshot = files => Object.fromEntries(files.map(file => [file, hashFile(file)]));
const buildGraph = profile => profile.cache === 'msvc-x86-release/call-boundaries-native' ? 'controls'
    : profile.cache === 'msvc-x86-release/wow32' ? 'wow32' : profile.worker ? 'worker' : 'fixtures';
const duration = tick => Math.round(performance.now() - tick);

async function runProfile(name, profile, destination, frozen, timings, ObjectPath) {
    if (profile.testKind) writeJson(path.join(destination, 'classification.json'), {
        suite: name, cases: profile.cases.map(item => ({
            name: item.name ?? item.image, kind: item.testKind ?? profile.testKind
        }))
    });
    const architectures = profile.architectures ?? ['x86'];
    for (const arch of architectures) {
        const separate = architectures.length > 1 && profile.cases.length > 1;
        const out = separate ? path.join(destination, arch) : destination;
        if (separate) fs.mkdirSync(out);
        const dual = architectures.length > 1 && !separate;
        const graph = buildGraph(profile);
        const cache = path.join(repo, graph === 'worker' || graph === 'wow32'
            ? unitProductRoot(arch) + '/' + graph
            : 'build/.ninja/' + (profile.cache ?? 'fixtures-' + arch));

        if (profile.map) {
            const map = fs.readFileSync(path.join(cache, profile.map.file), 'utf8');
            for (const marker of profile.map.required ?? []) assert.match(map, marker);
            if (profile.map.reject) assert.doesNotMatch(map, profile.map.reject);
            fs.copyFileSync(path.join(cache, profile.map.file), path.join(out, 'fixture.map'), fs.constants.COPYFILE_EXCL);
        }
        const locators = (profile.generatedPaths ?? []).map(file => path.join(cache, file));
        const selected = locators.map(file => fs.realpathSync(fs.readFileSync(file, 'utf8').trim()));
        if (ObjectPath) assert.equal(selected[0], fs.realpathSync(path.resolve(repo, ObjectPath)),
            'Object must be the selected current production wkfileio object');
        const frozenGenerated = snapshot([...(profile.generatedInputs ?? []).map(file => path.join(cache, file)), ...locators, ...selected]);
        if (profile.evidence) {
            writeJson(path.join(out, 'inputs.json'), {
                ...frozen, ...frozenGenerated,
                ...snapshot((profile.identityInputs ?? []).map(file => path.resolve(repo, file)))
            });
        }
        for (const verify of profile.cases) {
            const label = dual ? arch : verify.name ?? verify.image;
            const stdout = path.join(out, label + '.txt');
            const stderr = profile.inOutput || verify.markerOnStderr ? path.join(out, label + '.err') : undefined;
            const builtImage = path.join(cache, verify.image + '.exe');
            const image = verify.copyAs ? path.join(out, verify.copyAs) : builtImage;
            if (verify.copyAs) fs.copyFileSync(builtImage, image, fs.constants.COPYFILE_EXCL);
            const bytes = (verify.requireX86 || profile.evidence) && fs.readFileSync(image);
            if (verify.requireX86) {
                assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60) + 4), 0x14c, 'Expected a Win32 x86 fixture');
            }
            if (profile.evidence) writeJson(path.join(out, label + '.identity.json'), { [image]: hashBytes(bytes) });
            const args = [
                ...(verify.args ?? []),
                ...(verify.inputs ?? []).map(file => path.join(cache, file)),
                ...(verify.outputs ?? []).map(file => path.join(out, file))
            ];
            const start = performance.now();
            const result = await runOwned(image, args, {
                cwd: profile.inOutput ? out : repo,
                env: profile.environment?.(out),
                stdout, stderr,
                timeout: verify.timeout ?? profile.timeout
            });
            const expectedExit = verify.expectedExit ?? 0;
            timings.cases.push({ profile: name, case: verify.name ?? verify.image, architecture: arch,
                component: verify.component ?? profile.component,
                elapsedMs: duration(start), exit: result.exit, expectedExit, passed: false });
            if (profile.evidence) writeJson(path.join(out, label + '.process.json'), { image, args, timeout: verify.timeout ?? profile.timeout, ...result });
            if (verify.recordExit || profile.evidence) fs.writeFileSync(path.join(out, label + '.exit'), String(result.exit) + '\n');
            const text = fs.readFileSync(stdout, 'utf8');
            process.stdout.write(text);
            assert.equal(result.exit, verify.expectedExit ?? 0, verify.image + ' failed; see ' + stdout);
            const witness = verify.markerOnStderr ? fs.readFileSync(stderr, 'utf8') : text;
            for (const marker of verify.markers ?? (verify.marker ? [verify.marker] : [])) {
                assert.match(witness, marker, 'Expected witness missing: ' + verify.image);
            }
            if (verify.reject) assert.doesNotMatch(witness, verify.reject, 'Unexpected failure: ' + verify.image);
            for (const [pattern, count] of verify.counts ?? (verify.count ? [verify.count] : [])) {
                assert.equal([...witness.matchAll(pattern)].length, count, 'Incomplete results: ' + verify.image);
            }
            for (const [leaf, markers] of Object.entries(verify.artifacts ?? {})) {
                const artifact = path.join(out, leaf);
                if (markers) {
                    const contents = fs.readFileSync(artifact, 'utf8');
                    for (const marker of markers) assert.match(contents, marker, 'Artifact witness missing: ' + leaf);
                } else assert(!fs.existsSync(artifact), 'Unexpected fixture artifact: ' + leaf);
            }
            if (verify.lineCount) assert.equal([...text.matchAll(/^case=/gm)].length, verify.lineCount, 'Incomplete converter results');
            timings.cases.at(-1).passed = true;
        }
        for (const [file, hash] of Object.entries({ ...frozen, ...frozenGenerated })) {
            assert.equal(hashFile(file), hash, 'Fixture input changed: ' + file);
        }
    }
    if (profile.report) writeJson(path.join(destination, 'registration.json'), profile.report());
    if (profile.evidence) writeJson(path.join(destination, 'result.json'), { passed: true, scope: profile.note ?? name });
    if (profile.note) console.log(profile.note);
    console.log('PASS ' + name);
}

async function userDeclarations(out) {
    const layout = await buildFixture(['x86', 'wow-user-declarations'], { stdout: path.join(out, 'layout.log') });
    assert.equal(layout.exit, 0, 'Original layouts or multipass pointer identity failed');
    const overflow = path.join(out, 'overflow.log');
    const negative = await buildFixture(['x86', 'wow-user-capacity-overflow'], { stdout: overflow });
    assert.notEqual(negative.exit, 0, 'Original capacity overflow was accepted');
    assert.match(fs.readFileSync(overflow, 'utf8'), /The size of the function array is greater than the allocated storage/i);
    const sources = ['src/non-mvdm/windows/core/ntuser/inc/user.h', 'test/compat/user_declarations.c',
        'build/.ninja/msvc-x86-release/wow32/user-capacity-overflow.c'];
    const rows = ['"Algorithm","Hash","Path"'];
    for (const source of sources) {
        const file = path.join(repo, source);
        rows.push(['SHA256', hashFile(file), file].map(value => '"' + value.replaceAll('"', '""') + '"').join(','));
    }
    fs.writeFileSync(path.join(out, 'inputs.csv'), rows.join('\r\n') + '\r\n');
    console.log('PASS original USER layouts, multipass pointer identity and overflow rejection');
}

const names = [...Object.keys(profiles), 'wow-user-declarations'];
export function prepareNative({ Suite, OutputRoot, Architecture, Only, plan, Object: ObjectPath }) {
    assert(!ObjectPath || Suite === 'wow-file-cache', '--object applies only to wow-file-cache');
    const caseKind = (profile, item) => item.testKind ?? profile.testKind;
    const cpuUnits = Suite === 'cpu-units';
    assert.equal(cpuUnits, Boolean(plan), 'CPU replay requires the primary selection');
    const auditedUnits = Suite === 'audited-units' || cpuUnits;
    assert(!auditedUnits || !Architecture && !Only, 'Audited units require the complete selected architecture matrix');
    const selected = Suite === 'all' ? names : auditedUnits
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
    const output = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
    const start = performance.now();
    const timings = { cpuProfile: unitCpuProfile(), builds: [], cases: [] };
    if (Suite === 'audited-units') {
        timings.outsideSelection = Object.entries(profiles).flatMap(([profile, definition]) => definition.cases
            .filter(item => caseKind(definition, item) !== 'unit')
            .map(item => ({profile, case: item.name ?? item.image, kind: caseKind(definition, item)})));
        assert(timings.outsideSelection.every(item => item.kind),
            'Classify every non-unit case: ' + timings.outsideSelection
                .filter(item => !item.kind).map(item => item.profile + '/' + item.case).join(', '));
        timings.compileOnly = names.filter(name => !profiles[name] || !profiles[name].cases.length);
    }
    const runs = new Map();
    const targets = [];
    const selectedCases = [];
    for (const name of selected.filter(name => profiles[name])) {
        const profile = { ...profiles[name] };
        if (auditedUnits) {
            profile.cases = profile.cases.filter(item => caseKind(profile, item) === 'unit' &&
                includesOwner(item.component ?? profile.component) &&
                (!plan || plan[name].includes(item.name ?? item.image)));
            if (!profile.cases.length) continue;
            if (plan) profile.architectures = ['x86'];
            assert(profile.cases.every(item => item.component ?? profile.component), 'Unit has no component: ' + name);
        }
        if (Architecture) profile.architectures = [Architecture];
        if (only) profile.cases = profile.cases.filter(item => only.includes(item.name ?? item.image));
        runs.set(name, {profile, frozen: prebuildInputs(profile)});
        const buildTargets = auditedUnits && profile.cases.length < profiles[name].cases.length
            ? profile.cases.map(item => item.unitTarget ?? item.image)
            : [profile.target ?? name];
        for (const architecture of profile.architectures ?? ['x86']) {
            for (const target of buildTargets)
                targets.push({architecture, graph: buildGraph(profile), target});
            if (auditedUnits) {
                selectedCases.push(...profile.cases.map(item => ({profile: name, case: item.name ?? item.image,
                    architecture, workerImage: buildGraph(profile) === 'worker' ? item.image : undefined,
                    component: item.component ?? profile.component})));
            }
        }
    }
    if (auditedUnits) {
        assert(cpuUnits || selectedCases.length, 'No audited native units were selected');
        timings.selectedCases = selectedCases;
    }
    const reconcile = auditedUnits && planCases(timings.selectedCases);
    timings.preparationMs = duration(start);
    return {targets, timings, execute};

    async function execute(build) {
        try {
            if (build) await build(targets, output, timings.builds);
            for (const name of auditedUnits ? runs.keys() : selected) {
                const destination = (auditedUnits ? runs.size : selected.length) > 1 ? path.join(output, name) : output;
                if (destination !== output) fs.mkdirSync(destination);
                if (name === 'wow-user-declarations') {
                    const begin = performance.now();
                    await userDeclarations(destination);
                    timings.declarationsMs = duration(begin);
                } else {
                    const {profile, frozen} = runs.get(name);
                    await runProfile(name, profile, destination, frozen, timings, ObjectPath);
                }
            }
            if (reconcile) reconcile(timings.cases);
        } finally {
            writeJson(path.join(output, 'timings.json'), { ...timings, elapsedMs: duration(start) });
        }
        if (auditedUnits) console.log('PASS ' + timings.cases.length + ' audited native unit runs; ' +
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
