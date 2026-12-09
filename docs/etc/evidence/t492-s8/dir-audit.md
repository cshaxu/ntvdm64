# S8 unit audit in Windows directory order

IDs are line numbers from the initial `dir /s /b /a-d /o:n test` capture
at `build/t492-s8/p43-dir-files.txt`, preserved as [dir-baseline.txt](dir-baseline.txt).
That capture has 1,389 files. Paths
below are relative to `test/`. The numbered rows identify source inputs,
and several rows can belong to the same runnable case. Record moves and
deletions against their original IDs. New tests resulting from a split use
the original ID with a suffix.

| ID | Original path | Entry and owner | Disposition |
| --- | --- | --- | --- |
| D0001 | `environment-requirements.json` | Product verification prerequisite data | Retain as configuration. |
| D0002 | `README.md` | Test runner documentation | Retain as documentation. |
| D0003 | `adapter-basesrv/verify-original-guest-contracts.mjs` | Explicit classifier and lifecycle controls with verified guest archive inputs | P67 merged classifier coverage into D0173 and moved the lifecycle runner beside its fixture under `integration/broker`. Both use the shared archive helper. |
| D0004 | `adapter-mvdm-host-out/nt_thread_alert_compat_fixture.c` | `thread-lifecycle / nt-thread-alert-fixture` uses Windows NTDLL | Host reference moved to `observation/nt_thread_alert_compat_fixture.c`. |
| D0005 | `adapter-mvdm-host-out/thread_start_module_fixture.c` | DLL input of D0006, checks native DLL startup and ownership inheritance | Move to `integration/thread_start_module_fixture.c`. No separate case added. |
| D0006 | `adapter-mvdm-host-out/thread_start_session_fixture.c` | `thread-lifecycle / thread-start-session-fixture` uses the NTVDM session, original host thread exit, and redirector DLL | Move to `integration/thread_start_session_fixture.c`. D0006a extracts generic initialization and argument rules. The session test keeps ownership handoff, rollback, native join, DLL and original-exit behavior. |
| D0006a | D0006 split | Compat thread startup over lib-win32 | `compat/thread_start_test.c` verifies uninitialized state, repeated initialization and invalid argument precedence. |
| D0007 | `adapter-mvdm-host-out/basesrv/t394_s4_command_scalar_state_fixture.c` | `command-directory / ntvdm-command-directory-test`, mvdm-host DEM | Move to `mvdm-host/dos/dem/command_directory_test.c`. Use inward Compat context with a bounded copy seam. Preserve live far-pointer reads, invalid reads, owner isolation and epoch invalidation. |
| D0008 | `adapter-mvdm-host-out/monitor/t291_s3_wow_task_frame_fixture.c` | `wow-task-frame` only built a test-only link of the unused `mvdm_wow_task_frame.c` | Delete the fixture and target. Original `wcall16.c` frame behavior remains covered by `wow-extension-contracts`. |
| D0009 | `adapter-mvdm-host-out/softpc/t365_s2_dem_file_lifecycle_lease_fixture.c` | `dem-file-lifecycle` called fixture-owned Windows file APIs and common memory leases | Delete the fixture and target. There was no DEM call. `guest-memory` keeps address translation, bounds and lease commit/discard coverage. |
| D0010 | `adapter-mvdm-host-out/win32/t280_s9_dem_declaration_fixture.c` | `dem-declarations`, mvdm-host DOS data declarations | Move to `mvdm-host/dos/dem/dem_declarations_test.c`. Correct the obsolete DOSWOWDATA size assertion using the current host declaration and guest initializer, and check field offsets. Track as compile-only. |
| D0011 | `adapter-mvdm-host-out/wow/bitmap-native-fixture.h` | Overrides allocation and native resource lookup for the selected `clres.c` conversion code in D0017 | Move alongside D0017 under `integration/wow-bitmap`. Shared input, no separate case. |
| D0012 | `adapter-mvdm-host-out/wow/draw-state-failure.h` | Redirects three GDI providers in the original draw-state composition | Move alongside D0034 to `integration/wow-controls`. Keep its selection-failure seam for scratch bitmap replacement requested by original DrawState and its allocation counters for the benchmark. D0012a owns initial Compat allocation failure. |
| D0012a | D0012 split | Compat draw-state resource setup | `compat/wow_control_draw_state_test.c` verifies both DC failures and initial bitmap failure, preserved errors and balanced GDI handles. |
| D0013 | `adapter-mvdm-host-out/wow/fixture-bitmap.bmp` | Synthetic payload referenced by D0018 | Move alongside D0018 under `integration/wow-bitmap`. Shared input, no separate case. |
| D0014 | `adapter-mvdm-host-out/wow/t335_s3_wow_callback_frame_lease_fixture.c` | Tests Compat resource leases; the old setup used an NTVDM session | Move to `compat/wow_callback_frame_lease_test.c`. Use a Compat context with the existing controlled address-space projection, without linking the worker. Keep five rejection paths, a valid retry and commit/discard. The removed TEB roundtrip was unrelated to these leases; real callback TEB use remains covered in the CCPU callback fixture. |
| D0015 | `adapter-mvdm-host-out/wow/verify-clipboard-epoch.mjs` | Runs selected original WOW Open/CloseClipboard functions and the Compat epoch provider | Merge into the shared runner as `clipboard-epoch`. Move the paired source D0030 to `mvdm-host/wow32/clipboard_epoch_test.c` in the same change. Preserve all 56 assertions and six clear events on both architectures. |
| D0016 | `adapter-mvdm-host-out/wow/wow_bitmap_binding_failure_fixture.c` | Compat failure and unwind paths with test-owned GDI/provider boundaries | Move to `compat/wow_bitmap_bindings_test.c` and add its independently buildable x86 case to the audited unit selection. |
| D0017 | `adapter-mvdm-host-out/wow/wow_bitmap_binding_fixture.c` | Cross-component WOW lookup, DIB conversion and real GDI resources | Move to `integration/wow-bitmap`. Move pure registration, nesting and repeated shutdown assertions to D0016. Keep original conversion coverage with the real GDI chain because its result asserts resource interpretation and native pixel values together. |
| D0018 | `adapter-mvdm-host-out/wow/wow_bitmap_binding_fixture.rc` | Compiles numeric and named references to D0013 for D0017 | Move alongside D0017 and D0013. Shared input, no separate case. |
| D0019 | `adapter-mvdm-host-out/wow/wow_bitmap_thunk_integration_fixture.c` | Links original `WU32LoadBitmap` projection to the resource and native conversion chain in D0017 | Move alongside D0017. Preserve pixel, rejection and cleanup assertions in the same executable. |
| D0020 | `adapter-mvdm-host-out/wow/wow_button_dc_fixture.c` | Original `btnctl.c` with a live Win32 window, capture and DC lifetime | Move to `integration/wow-controls`. Keep synchronous window destruction and capture transfer in one executable so it observes the real host lifetime. |
| D0021 | `adapter-mvdm-host-out/wow/wow_button_dc_unreached.c` | Fail-fast link seams for D0020 | Move with D0020. The seams assert that unrelated services stay unreachable and supply no separate case. |
| D0022 | `adapter-mvdm-host-out/wow/wow_button_lifetime_fixture.c` | Compat lifetime and atlas resources composed with original bitmap blit and native message callbacks | Move to `integration/wow-controls`. Preserve nested removal, borrowed state and retained resources through the original blit. |
| D0023 | `adapter-mvdm-host-out/wow/wow_button_resource_provider.h` | Test-only declaration shared by the projected provider and several fixtures | Move to `test/support` and keep one declaration for every consumer. |
| D0024 | `adapter-mvdm-host-out/wow/wow_button_resources_fixture.c` | Original button geometry and render provider composed with the Compat atlas and real GDI | Move to `integration/wow-controls`. Preserve native pixels, acquisition and render failure rollback, partial retry and resource lifetime within the same provider contract. |
| D0025 | `adapter-mvdm-host-out/wow/wow_class_address_owner_probe.c` | Windows USER reference, built without product providers | Move to `observation`. Retain as an explicit research case, outside the unit count. |
| D0026 | `adapter-mvdm-host-out/wow/wow_class_client_fixture.c` | WOW class registration, original server projection and native class table | Move to `integration/wow-class`. Preserve version, module selection, procedure representation and original-to-native registration checks. |
| D0027 | `adapter-mvdm-host-out/wow/wow_class_client_fixture_provider.h` | Shared original class provider binding for the fixture family | Move to `test/support`; update every consumer, including the page-domain fixture. No separate case. |
| D0028 | `adapter-mvdm-host-out/wow/wow_class_procedure_fixture.c` | Native class creation and procedure replacement through original typed callers | Move to `integration/wow-class`. Preserve original caller and real window handoff assertions. |
| D0029 | `adapter-mvdm-host-out/wow/wow_class_query_fixture.c` | Original class words plus synchronized native and logical queries | Move to `integration/wow-class`. Preserve publication and rollback through the actual registration chain. |
| D0030 | `adapter-mvdm-host-out/wow/wow_clipboard_epoch_fixture.c` | D0015's compiled input in the common runner | Previously moved to `mvdm-host/wow32/clipboard_epoch_test.c` and verified on x86 and x64 in P46. Count the source here and the runnable unit only once. |
| D0031 | `adapter-mvdm-host-out/wow/wow_combined_fixture_seams.c` | Shared lifecycle link seams for the worker fixture graph | Move to `integration/wow-class` with the lifecycle composition. The file supplies providers, not a separate case. |
| D0032 | `adapter-mvdm-host-out/wow/wow_common_dialog_callback_fixture.c` | Compat callbacks and original task-cleanup body | Move to `integration/wow-controls`. Keep nested callback entry, resource association, exceptional cleanup and original uninitialized-task cleanup in the same scenario. |
| D0033 | `adapter-mvdm-host-out/wow/wow_control_brush_fixture.c` | Compat brush binding, original brush and drawing routines, controlled native recipients | Move to `integration/wow-controls`. Preserve original recipient selection, paint origin and borrow lifetime together. |
| D0034 | `adapter-mvdm-host-out/wow/wow_control_draw_state_fixture.c` | Original DrawState and text routines with live GDI and Compat draw resources | Move to `integration/wow-controls` with its D0012 test header. Compat setup failures already run in D0012a; the original selection and replacement assertions stay here. |
| D0035 | `adapter-mvdm-host-out/wow/wow_control_entry_fixture_provider.h` | Test-only original control-provider aliases shared by class and lifecycle fixtures | Move to `test/support` and update the consumers. No separate case. |
| D0036 | `adapter-mvdm-host-out/wow/wow_control_string_fixture.c` | Real control, text descriptor and message dispatch with original text helpers | Move to `integration/wow-controls`. Keep descriptor handoff, native window and message, codepage and drawing comparisons. Extract counted conversion, string initialization, bounded copies and character scans to D0036a. |
| D0036a | D0036 split | Original non-mvdm RTL routines over inward Compat text services | `non-mvdm/windows/core/ntuser/rtl/large_string_test.c` enters the audited native unit profile. It compiles the original providers on the existing x86 controls graph and runs without creating a window. |
| D0037 | `adapter-mvdm-host-out/wow/wow_cpd_class_normalization_probe.c` | Native experiment for an already rejected class token decoder | Move to `observation` and retain the explicit research target. The run reproduces all four historical encoding expectation failures (exit 1); this is negative native evidence, outside the unit suite. |
| D0038 | `adapter-mvdm-host-out/wow/wow_creation_menu_fixture.c` | Production creation-menu code and native USER creation callbacks | Move to `integration/wow-controls`. Cover menu attachment before creation completes, child IDs, explicit menus and cleanup after rejection. |
| D0039 | `adapter-mvdm-host-out/wow/wow_creation_owner_fixture.h` | Test-only owner for creation and class-procedure scenarios | Move to `test/support` and update both consumers. No separate case. |
| D0040 | `adapter-mvdm-host-out/wow/wow_creation_unwind_injection.c` | Injects failure after native window destruction, while the creating scope still owns its borrow | Move to `integration/wow-class`. Remains a fault-only build input; normal creation still links the unmodified object. |
| D0041 | `adapter-mvdm-host-out/wow/wow_def_window_bits_fixture.c` | WOW32 public bits binding with real inward table providers | Move to `wow32-dll/source` and run through the common audited unit entry. Assert short-buffer rejection, zeroing, copied bits and preservation of bytes outside the result. |
| D0042 | `adapter-mvdm-host-out/wow/wow_default_messages_faults.h` | Test-owned allocation and registration leaves for D0043 | Move with D0043 to `non-mvdm/windows/core/ntuser/kernel`. No separate case. |
| D0043 | `adapter-mvdm-host-out/wow/wow_default_messages_fixture.c` | Original message table construction with inward state and controlled allocation/registration failures | Move to `non-mvdm/windows/core/ntuser/kernel` and run through the common audited unit entry. Verify publication, rollback, table membership and repeat initialization without a window. |
| D0044 | `adapter-mvdm-host-out/wow/wow_default_native_fixture.c` | Default dispatch and native non-client hit testing with an actual window | Move to `integration/wow-controls`; retain the real window and hit testing. |
| D0045 | `adapter-mvdm-host-out/wow/wow_default_original_fixture.c` | Original default-window message processing with controlled window state and dispatch | Move to `non-mvdm/windows/core/ntuser/client` and register as a unit. Text, colors, dispatch and destruction sequencing run without creating a window. |
| D0046 | `adapter-mvdm-host-out/wow/wow_default_state_fixture.c` | Native display and system settings captured into the original default-window context | Move to `integration/wow-controls`. Keep system-color, display and border comparisons with the real host and table provider. |
| D0047 | `adapter-mvdm-host-out/wow/wow_default_window_binding_fixture.c` | Compat default-window binding and borrow handling with controlled providers | Move to `compat` and register as a unit. Preserve bind, dispatch and cleanup assertions. |
| D0048 | `adapter-mvdm-host-out/wow/wow_dialog_call_fixture.c` | Compat dialog call scope with controlled native and task providers | Move to `compat` and register as a unit. Preserve normal and exceptional return and menu-call cleanup. |
| D0049 | `adapter-mvdm-host-out/wow/wow_dialog_context_fixture.c` | Compat dialog state and class-atom translation with controlled task inputs | Move to `compat` and register as a unit. Keep the same-component class-atom provider. |
| D0050 | `adapter-mvdm-host-out/wow/wow_dialog_creation_entry_fixture.c` | Compat creation dispatch using controlled dialog, task and borrow providers | Move to `compat`; register as a unit for dispatch, argument forwarding and cleanup on failure. |
| D0051 | `adapter-mvdm-host-out/wow/wow_dialog_creator_lifetime_fixture.c` | Original dialog creator with real native parent and child lifetimes | Move to `integration/wow-controls`; retain creation and cleanup in one scenario. |
| D0052 | `adapter-mvdm-host-out/wow/wow_dialog_end_original_fixture.c` | Original EndDialog using native dialog, child and owner windows | Move to `integration/wow-controls`; retain focus, ownership and teardown coverage. |
| D0053 | `adapter-mvdm-host-out/wow/wow_dialog_finalization_fixture.c` | Compat finalization over original dialog layout operations | Move to `integration/wow-controls`; retain layout updates and carrier, scope and unwind assertions across the actual boundary. |
| D0054 | `adapter-mvdm-host-out/wow/wow_dialog_getset_fixture.c` | Original client/server get-set operations and WOW32 control extent provider | Move to `integration/wow-controls`; retain the coupled layout, conversion and style-write checks. |
| D0055 | `adapter-mvdm-host-out/wow/wow_dialog_initialization_faults.h` | Controlled allocation/failure entrypoints for D0056 | Move alongside D0056. No separate case. |
| D0056 | `adapter-mvdm-host-out/wow/wow_dialog_initialization_fixture.c` | Compat procedure publication using real native windows and failure leaves | Move to `integration/wow-controls`; keep native procedure restoration and failure behavior together. |
| D0057 | `adapter-mvdm-host-out/wow/wow_dialog_keyboard_entry_fixture.c` | Compat dispatch to controlled dialog keyboard and owner providers | Move to `compat`; register as a unit for scoped routing and release. |
| D0058 | `adapter-mvdm-host-out/wow/wow_dialog_keyboard_lifetime_fixture.c` | Original keyboard navigation with native focus and control retirement | Move to `integration/wow-controls`; keep real focus and destruction sequencing together. |
| D0059 | `adapter-mvdm-host-out/wow/wow_dialog_keyboard_unreached.c` | Fail-fast link providers for D0058 | Move with D0058. No separate case. |
| D0060 | `adapter-mvdm-host-out/wow/wow_dialog_lifetime_fixture.c` | Original modal body, ending and pointer binding in one lifecycle | Move to `integration/wow-controls`; preserve message sequence and final release. |
| D0061 | `adapter-mvdm-host-out/wow/wow_dialog_mnemonic_lifetime_fixture.c` | Original mnemonic handling with button lifetime and native environment | Move to `integration/wow-controls`; preserve nested callback and retirement assertions. |
| D0062 | `adapter-mvdm-host-out/wow/wow_dialog_native_creation_fixture.c` | Native dialog creation inside actual WOW and CCPU lifecycle | Move to `integration/wow-class` alongside the lifecycle fixtures. |
| D0063 | `adapter-mvdm-host-out/wow/wow_dialog_native_owner_probe.c` | Native window comparison and actual Compat ownership bindings | Move to `integration/wow-controls`. Keep both the research target and the existing composition runner case. |
| D0064 | `adapter-mvdm-host-out/wow/wow_dialog_navigation_fixture.c` | Original navigation, default-window providers and real host behavior | Move to `integration/wow-controls`; preserve real navigation behavior. |
| D0065 | `adapter-mvdm-host-out/wow/wow_dialog_scope_faults.c` | Controlled finalization failure input for composed lifecycle | Move to `integration/wow-class`. No separate case. |
| D0066 | `adapter-mvdm-host-out/wow/wow_dialog_template_fixture.c` | Original USER resource template parser and pre-dispatch argument handling | Move to `non-mvdm/windows/core/ntuser/client` and register in the audited unit entry. The controlled dialog manager verifies forwarded size and flags without creating a window. |
| D0067 | `adapter-mvdm-host-out/wow/wow_dispatch_exception_fixture.c` | Original wndproc and exception handlers composed with the host callback boundary | Move to `integration/wow-class` and retain the established native dispatch and cleanup scenarios. |
| D0068 | `adapter-mvdm-host-out/wow/wow_edit_call_fixture.c` | Compat edit calls composed with WOW32 window-state and extent providers | Move to `integration/wow-controls`. Keep extent validation and the actual scope rules in the same composed case. |
| D0069 | `adapter-mvdm-host-out/wow/wow_edit_conversion_fixture.c` | Compat conversion transport through controlled native leaves | Move to `compat` and register as a unit. Preserve callback arguments and returned value checks. |
| D0070 | `adapter-mvdm-host-out/wow/wow_edit_drawing_fixture.c` | Original drawing with Compat rectangle provider | Move to `integration/wow-controls`; the existing button drawing target retains geometry and output checks. |
| D0071 | `adapter-mvdm-host-out/wow/wow_edit_drawing_resources_fixture.c` | Compat drawing resource allocation, rollback and publication | Move to `compat` and register as a unit with controlled GDI failures. |
| D0072 | `adapter-mvdm-host-out/wow/wow_edit_lookaside_fixture.c` | Original pool routines and shared control globals with Compat binding | Move to `integration/wow-controls`; preserve pool overflow and reuse through the composed providers. |
| D0073 | `adapter-mvdm-host-out/wow/wow_edit_memory_callbacks_fixture.c` | Original edit memory macros with controlled callback leaves | Move to `non-mvdm/windows/core/ntuser/client` and register as a unit. Preserve invocation and cleanup counts without creating a native window. |
| D0074 | `adapter-mvdm-host-out/wow/wow_edit_view_fixture.c` | Original edit state and native owner/popup windows | Move to `integration/wow-controls`; preserve actual window projection and visibility checks. |
| D0075 | `adapter-mvdm-host-out/wow/wow_font_tracking_fixture.c` | Compat font tracking, built with deterministic search or actual Windows font discovery | Move to `compat`. Keep the already-selected tracking unit and the separate real search scenario from the same source. |
| D0076 | `adapter-mvdm-host-out/wow/wow_gdi_etm_fixture.c` | Compat extended text metrics with controlled results or actual GDI | Move to `compat`. Retain the already-selected result-contract unit and the native comparison executable. |
| D0077 | `adapter-mvdm-host-out/wow/wow_hook_callback_fixture.c` | Original callback owner and Compat creation guards and borrowing | Move to `integration/wow-class`; retain original registration effects, nested calls and rollback as one composed scenario. |
| D0078 | `adapter-mvdm-host-out/wow/wow_idle_hook_fixture.c` | Original foreground-idle owner, Compat binding and real USER hook chain | Move to `integration/wow-class`; keep the private-queue forwarding witness. |
| D0079 | `adapter-mvdm-host-out/wow/wow_init_allocation_fixture.c` | Allocation failure input for the original queue and its task rollback cohort | Move to `integration/wow-class`. No separate case. |
| D0080 | `adapter-mvdm-host-out/wow/wow_init_notification_fixture.c` | Original initialization, worker session and real WOW class registration | Move to `integration/wow-class`; keep the original notification and ownership scenarios. |
| D0081 | `adapter-mvdm-host-out/wow/wow_init_release_fixture.c` | Controlled release failure input for the task rollback cohort | Move to `integration/wow-class`. No separate case. |
| D0082 | `adapter-mvdm-host-out/wow/wow_mnemonic_drawing_fixture.c` | Original mnemonic rendering composed with native text and Compat context | Move to `integration/wow-controls`; keep actual drawing and context cleanup checks. |
| D0083 | `adapter-mvdm-host-out/wow/wow_modal_native_unreached.c` | Unreferenced, excluded-from-all object with no final link consumer | Remove the source and unused build definition. Current dialog ending and modal lifetime have independent retained fixtures. |
| D0084 | `adapter-mvdm-host-out/wow/wow_native_creation_binding_fixture.c` | Actual native window creation, WOW owner and CCPU scope | Move to `integration/wow-class`; update both ordinary and unwind builds. |
| D0085 | `adapter-mvdm-host-out/wow/wow_native_dispatch_gate_fixture.c` | Native window dispatch gated by task and window lifecycle | Move to `integration/wow-class` with the worker lifecycle input. |
| D0086 | `adapter-mvdm-host-out/wow/wow_native_extension_boundary_fixture.c` | Original extension entrypoints, runtime ownership, callback frame and native loader | Move to `integration/wow-class` and preserve the packaged runner's source receipt. |
| D0087 | `adapter-mvdm-host-out/wow/wow_original_dde_free_fixture.c` | Original hdata copy/free against test-owned memory and GDI handles | Move to `non-mvdm/windows/core/ntuser/client` and run as a bounded unit. It does not need a DDE peer or window. |
| D0088 | `adapter-mvdm-host-out/wow/wow_original_hook_cleanup_fixture.c` | Original hook tracking and cleanup with real native window | Move to `integration/wow-class`. Keep the worker cleanup scenario. |
| D0089 | `adapter-mvdm-host-out/wow/wow_original_menu_resource_fixture.c` | Resource conversion, native menus and worker ownership | Move to `integration/wow-class`. Runs in the menu-resource composition. |
| D0090 | `adapter-mvdm-host-out/wow/wow_original_menu_thunk_fixture.c` | Original menu thunk and conversion boundary in D0089's worker case | Move alongside D0089. Preserve its separate marker in the same worker case. |
| D0091 | `adapter-mvdm-host-out/wow/wow_original_probe_fixture.c` | Original read-probe range and alignment semantics | Move to `non-mvdm/base/ntos/ex` and run as a standalone unit. Remove the duplicate invocation from the USER capture fixture, which keeps its capture and TLS assertions. |
| D0092 | `adapter-mvdm-host-out/wow/wow_page_domain_parent_stub.c` | Shared parent providers for WOW worker cases | Move to `integration/wow-class` and update all configured variants. No separate case. |
| D0093 | `adapter-mvdm-host-out/wow/wow_process_retirement_fixture.c` | Native parent, child and popup ownership across worker retirement | Move to `integration/wow-class`. Preserve the actual window teardown assertions. |
| D0094 | `adapter-mvdm-host-out/wow/wow_public_memory_abi_fixture.c` | x86 declaration and calling-convention check against the original MVDM build profile | Move to `mvdm-host/wow32`. Preserve the compile-only target and its evidence; add no runtime case. |
| D0095 | `adapter-mvdm-host-out/wow/wow_shell_scope_fixture.c` | Builds the Compat callback adapter for the existing native Shell provider tests | Moved to `compat`. The four existing host-integration variants retain their assertions. |
| D0096 | `adapter-mvdm-host-out/wow/wow_standard_class_fixture.c` | Restores native class procedure identities and validates original class storage | Moved to `integration/wow-class`. Retained the existing standard-class case. |
| D0097 | `adapter-mvdm-host-out/wow/wow_startup_td_fixture.c` | Compiles the original startup task-data projection for lifecycle tests | Moved to `integration/wow-class` with the consumers' build reference updated. |
| D0098 | `adapter-mvdm-host-out/wow/wow_style_notification_probe.c` | Opt-in host USER style behavior reference | Moved to `observation`. Retained it outside default unit coverage. |
| D0099 | `adapter-mvdm-host-out/wow/wow_task_environment_fixture_provider.h` | Provider setup for native process retirement | Moved to `integration/wow-class` next to the consumer. |
| D0100 | `adapter-mvdm-host-out/wow/wow_task_lifecycle_fixture_provider.h` | Shared lifecycle setup for native task and page-domain fixtures | Moved to `integration/wow-class` and updated all four include paths, including D0099. |
| D0101 | `adapter-mvdm-host-out/wow/wow_task_order_fixture.c` | Original task scheduling with native message delivery | Moved to `integration/wow-class`. Retained one worker case for task order and eligibility. |
| D0102 | `adapter-mvdm-host-out/wow/wow_task_profile_fixture.c` | Actual registry read and original WOW profile handling | Moved to `integration/wow-controls`. Both read-only registry scenarios remain, with policy rejection asserted once. |
| D0103 | `adapter-mvdm-host-out/wow/wow_text_drawing_context.c` | Fixture-owned font context shared by three native control checks | Moved to `integration/wow-controls` and retained one shared implementation. |
| D0104 | `adapter-mvdm-host-out/wow/wow_text_measure_failure_fixture.c` | Allocation and text measurement failure semantics with the original control provider | Moved to `integration/wow-controls`. Preserved failure checks and linked providers. |
| D0105 | `adapter-mvdm-host-out/wow/wow_typed_procedure_callers.c` | Real WU32 thunk calls with native class and window procedure ownership | Moved to `integration/wow-class` and retained the existing class-procedure case. |
| D0106 | `adapter-mvdm-host-out/wow/wow_user_capture_fixture.c` | Original USER string capture, TLS isolation and allocation boundaries | Moved to `non-mvdm/windows/core/ntuser/client`. Registered in the audited unit set and removed from the native control diagnostic's runtime list. |
| D0107 | `adapter-mvdm-host-out/wow/wow_user_client_view_layout_fixture.c` | Unused layout-size printer with a stale direct include of the original USER header | Removed the executable and its unique compiler profile. The existing declarations gate retains production-layout checks and overflow rejection. |
| D0108 | `adapter-mvdm-host-out/wow/wow_user_task_lifecycle_fixture.c` | Task startup and cleanup with actual window providers | Moved to `integration/wow-class`. Both build variants use the new source. |
| D0109 | `adapter-mvdm-host-out/wow/wow_user_thunk_scope_fixture.c` | WOW thunk and shared window ownership across providers | Moved to `integration/wow-class`. Retained the existing lifecycle case. |
| D0110 | `adapter-mvdm-host-out/wow/wow_window_access_fixture_provider.h` | Private input provider reused by task, class and dispatch fixtures | Moved to `support`. Updated all consumers. |
| D0111 | `adapter-mvdm-host-out/wow/wow_window_access_unreached.h` | Fail-loud doubles shared by access and dialog checks | Moved to `support`. The two callers still share definitions. |
| D0112 | `adapter-mvdm-host-out/wow/wow_window_class_lifetime_fixture.c` | Native class and window retirement across production providers | Moved to `integration/wow-class`. Used distinct WOW private instance tokens so the native wrong-instance check exercises rejection. |
| D0113 | `adapter-mvdm-host-out/wow/wow_window_client_message_fixture.c` | Compat window-message binding with controlled transport and borrow doubles | Moved to `compat` and registered once as a bounded unit. Removed its duplicate control-diagnostic build and run. |
| D0114 | `adapter-mvdm-host-out/wow/wow_window_destroy_event_probe.c` | Historical host research without a regression consumer or cleanup equivalence claim | Removed the probe, its companion DLL and their private build target. |
| D0115 | `adapter-mvdm-host-out/wow/wow_window_procedure_fixture.c` | Native window procedure and original WOW task handoff | Moved to `integration/wow-class`. Retained the actual provider chain. |
| D0116 | `adapter-mvdm-host-out/wow/wow_worker_lease_abi_fixture.c` | x86 WOW-to-worker calling convention and task-parent lease results | Moved to `wow32-dll/source`; added the missing runtime registration to the audited unit set. |
| D0117 | `adapter-mvdm-host-out/wow/wow_worker_native_imports.asm` | Native x86 import cells for lifecycle binaries | Moved to `integration/wow-class` with the only consuming build graph. |
| D0118 | `adapter-mvdm-host-out/wow/wow_worker_static_imports.c` | Test-side static worker imports for the same lifecycle binaries | Moved to `integration/wow-class`. Centralized build paths for the cohort. |
| D0119 | `adapter-mvdm-host-out/wow/button-lifetime/precomp.h` | Original button client compilation and DC pass-through doubles | Moved beside the control integration sources. |
| D0120 | `adapter-mvdm-host-out/wow/button-lifetime/resource-leaves.h` | Destruction accounting for button lifetime tests | Moved beside the control integration sources. |
| D0121 | `adapter-mvdm-host-out/wow/button-resources/leaves.h` | Resource-creation and failure doubles used by the control binary and provider projections | Moved beside the control integration sources, retaining one shared header. |
| D0122 | `adapter-mvdm-host-out/wow/dialog-getset/precomp.h` | Original dialog client/server input and projected CallProc declarations | Moved beside the control integration sources and updated projection and compilation inputs. |
| D0123 | `adapter-mvdm-host-out/wow/dialog-lifetime/precomp.h` | Controlled modal dialog state for original modal, pointer and end paths | Moved beside the control integration sources. All three paths retain the same input. |
| D0124 | `adapter-mvdm-host-out/wow/dialog-template/precomp.h` | Superseded dialog template declaration stand-in | Removed. The active unit builds the original parser with the production header. |
| D0125 | `adapter-mvdm-host-out/wow/edit-drawing/precomp.h` | Controlled GDI inputs for original edit drawing | Moved beside the control integration sources and updated all three builds. |
| D0126 | `adapter-mvdm-host-out/wow/edit-view/precomp.h` | Client and server state inputs for edit view checks | Moved beside the control integration sources, shared by the same four builds. |
| D0127 | `adapter-mvdm-host-out/wow/mnemonic-drawing/precomp.h` | GDI and allocator doubles for the original mnemonic drawing projection | Moved beside the control integration sources. Updated the fixture and projection. |
| D0128 | `adapter-mvdm-host-out/wow/text-measure/precomp.h` | Caller-controlled allocation and text-measurement results | Moved beside the control integration sources and updated both original and fixture sides. |
| D0129 | `addon/addon_publication_file_lock.c` | Holds the destination file for the addon publisher's rejection case | Moved next to the publication integration and updated the fixture target. |
| D0130 | `addon/format-evidence.mjs` | Shared Shell Link prefix and sparse-file helpers | Moved to `support`; both the format and WINPATH runners reuse the same helper. |
| D0131 | `addon/verify-addon-publication.mjs` | Exercises the generated publisher, receipts and locked destinations in an owned copy | Moved to `integration/addon-publication` alongside its native helper. |
| D0132 | `addon/verify-formats.mjs` | GRP, LNK and PIF command and format contracts | Moved under `addon/tools-exe`. Kept one driver for the three existing format cases. |
| D0133 | `addon/fatadd/fat-addon-contract.c` | FATADD data, session and native-backed file operations | Retained at the production component path. The existing x86 executable supplies the native checks. |
| D0134 | `addon/ini/verify.mjs` | Independent INI CLI semantics and composed driver configuration | Split the INI CLI contract into `addon/tools-exe/ini` and the driver staging integration into `integration/guest-ini`. |
| D0135 | `addon/lfncmp95/vdd-contract.c` | LFNCMP95 dispatch and real addon DLL contract | Moved to `addon/win95-drv/lfncmp95-vdd`. Retained its DLL and original DEM timestamp boundary assertions. |
| D0136 | `addon/path95/verify-relocation.mjs` | WINPATH hive and literal-text relocation against read-only source files | Moved under `addon/winpath-exe` with a Win95-specific entry name. |
| D0137 | `addon/reg/verify-layout.mjs` | REG layouts, allocator, malformed inputs and batch operations | Moved under `addon/tools-exe/reg`, preserving all six selectors. |
| D0138 | `addon/win95-machine/compat.c` | COMPAT95 instruction checks with synthetic DOS inputs | Moved to `addon/win95-drv/compat95-sys`; retained the common machine executable. |
| D0139 | `addon/win95-machine/ios.c` | IOSCMP95 instruction-level nested entry and one-shot behavior | Moved to `addon/win95-drv/ioscmp95-386`. |
| D0140 | `addon/win95-machine/krnl.c` | KRNLEXEC classification, EXEC result and lifetime checks | Moved to `addon/krnlexec-sys`. Kept the distinct kernel/ordinary samples and mocked DOS services. |
| D0141 | `addon/win95-machine/machine.c` | Shared loader, emulator setup and case selection | Moved to `support/win95-machine`. Five driver cases reuse the same executable. |
| D0142 | `addon/win95-machine/machine.h` | Shared machine fixture types and test declarations | Moved alongside the shared runtime and added one include root to CMake. |
| D0143 | `addon/win95-machine/pdb.c` | PDBCMP95 PSP/DTA and ownership against controlled VMM callbacks | Moved to `addon/win95-drv/pdbcmp95-386`; retained original instruction provenance. |
| D0144 | `addon/win95-machine/README.md` | Pinned SDK and case-specific test inputs | Moved next to shared test support and updated commands and historical links. |
| D0145 | `addon/win95-machine/rmm.c` | RMMCMP95 instruction test with the original RMM.PDR signature input | Moved to `addon/win95-drv/rmmcmp95-386`. |
| D0146 | `addon/win95-machine/verify.mjs` | Existing addon-wide build, provenance and result runner | Moved to `addon/verify-machine.mjs`. Retained one selector and pinned input requirements for all five cases. |
| D0147 | `addon/winpath/verify-relocation.mjs` | Cross-tool and CMD package relocation with preserved inputs and reversible output | Moved to `integration/win-path`. Retained all six selectors. |
| D0148 | `app/console_graphics_native_test.c` | Standalone historical host graphics-buffer probe | Removed the source and its unconsumed build target. |
| D0149 | `app/console_input_batch_stubs.c` | Controlled lifecycle and renderer boundaries for the console batching fixture | Moved beside its integration test. |
| D0150 | `app/console_input_batch_test.c` | Compat batching with real worker, NTVDM, and original history providers | Moved to `integration/console-input-batch`, preserving all seven witnesses and the existing runtime gate. |
| D0151 | `app/console_keyboard_layout_native_test.c` | Standalone historical keyboard layout availability reference | Removed the source and its unconsumed build target. |
| D0152 | `app/console_prepend_native_test.c` | Historical Console prepend against the actual host API | Moved beside native Console integration fixtures. Existing reference runner owns the result. |
| D0153 | `app/console_title_native_test.c` | Standalone historical title reference | Removed the source and its unconsumed build target. |
| D0154 | `app/console_video_observed.c` | Standalone instrumented NTCON image without a current invocation | Removed the test hook sources, link target and unique compile profile. |
| D0155 | `app/frontend_capability_inheritance_test.c` | Native child process, Console handles and independent lifetime reference | Moved beside native Console integration fixtures. |
| D0156 | `app/frontend_chain_input.c` | Console chain input and missing-prompt witness | Moved beside native Console integration fixtures. |
| D0157 | `app/frontend_chain_target.c` | GUI and console payload for live frontend chain tests | Moved beside native Console integration fixtures, retaining both link modes. |
| D0158 | `app/frontend_gui_boundary_test.c` | Native GUI payload for Run16 Console boundary checks | Moved beside the two consuming batch fixtures. |
| D0159 | `app/frontend_scope_lifetime_test.c` | Bounded composition of Run16 scope and NTCON service logic | Moved to native Console integration with both x86 and x64 consumers intact. |
| D0160 | `app/frontend-gui-boundary.cmd` | Batch driver for GUI exclusion and return status | Moved beside its native witness and updated the routing runner. |
| D0161 | `app/frontend-segments.cmd` | Batch driver for frontend identity across GUI boundaries | Moved beside its native witness and updated the routing runner. |
| D0162 | `app/keyboard_bios_join_test.c` | Original BIOS buffer and unread-key merge policy | Moved to `mvdm-host/softpc.new/host/src` and registered in the audited unit suite. |
| D0163 | `app/keyboard_origin_device_test.c` | Original keyboard controller provenance, reset and EOI policy | Moved to `mvdm-host/softpc.new/base/keymouse` and registered in the audited unit suite. |
| D0164 | `app/keyboard_origin_return_test.c` | Original unused-key return, history order and cleanup | Moved to `mvdm-host/softpc.new/host/src`. The earlier merged return cases stay with this fixture. |
| D0165 | `app/native_lifetime_pair_test.c` | Live Run16 launcher, direct target and descendant lifetime | Moved to native Console integration and requested waiting explicitly. The isolated package still leaves the target running after forced launcher exit. Recorded the failure with the assertion intact. |
| D0166 | `app/native-console-nested.cmd` | Real nested native command and immediate exit status witness | Moved beside the other Console batch drivers. The routing runner now uses one path resolver. |
| D0167 | `app/run16_gui_wait_test.c` | Native launch and wait behavior across console, GUI and input cases | Moved to native Console integration. Cases 1-10 passed. Locked-image status returned 87 where the fixture expects 1; the remaining cases did not run. |
| D0168 | `app/run16_package_observed.c` | Unlinked test override of in-process Run16 package discovery | Removed the obsolete object and its exclusive compiler profile. |
| D0169 | `app/v7_graphics_test.c` | Compat software graphic surface and Video7 publication with controlled callbacks | Moved to `compat`, dropped the outer NTVDM include and registered the unit. |
| D0170 | `app/worker_shutdown_test.c` | Worker-base shutdown status and handle ownership | Moved to `worker-base`, reduced link inputs to the actual production close object and registered the unit. |
| D0171 | `app/wow_console_native_test.c` | Native WOW hidden-console reference | Moved beside its other native Console reference fixtures. |
| D0172 | `broker/ntsrv_idle_client.c` | Native client for live broker idle and registration checks | Moved to `integration/broker` and retained its worker build target. |
| D0173 | `broker/original_classifier.c` | XP classifier assertions for DOS, Win16 and related headers | Moved to `non-mvdm/base/win32/client` and registered in the audited unit suite with verified archive inputs. |
| D0174 | `broker/original_server_lifecycle.c` | Original server lifecycle with real process, handle and endpoint providers | Moved to `integration/broker`; kept the bounded registry-only invocation. |
| D0175 | `broker/package_identity_dll_test.c` | DLL witness loaded under the package-identity fixture | Moved beside the consuming integration fixture. |
| D0176 | `broker/package_identity_test.c` | Package identity across real processes, modules and named resources | Moved to `integration/broker` with its existing runner. |
| D0177 | `broker/resource_attachment.c` | Resource lifetime across the broker RPC transport | Moved to `integration/broker` with its IDL and provider registration. |
| D0178 | `broker/resource_attachment.idl` | Test-specific RPC contract for resource attachment | Moved beside both operands; updated the MIDL input and dependency in the worker graph. |
| D0179 | `broker/resource_registration.c` | Provider registration for resource attachment integration | Moved beside its transport fixture and updated the worker graph. |
| D0180 | `broker/rpc_async_test.h` | Shared async RPC wait and completion support | Moved to `support` and rewired all five active consumers. |
| D0181 | `broker/verify-broker-packages.mjs` | Runs package scope, transport and lifecycle integration checks | Moved to `integration/broker` and reused existing fixture helpers. |
| D0182 | `build/console_text_snapshots_test.mjs` | Synthetic tests for the audit tool's snapshot merge algorithm | Retain as a verification-tool check. It exercises repeated lines and scroll positions, prompt growth, unrelated repaint and failed captures. |
| D0183 | `build/host_cpu_endian_fixture.c` | Checks the real SoftPC register byte order | Move to `mvdm-host/softpc.new/host/inc` and register the default build in the x86/x64 unit selection. The explicit legacy macro and excluded CPU30 branch remain product-build controls. |
| D0184 | `build/setup-profile-fixture.mjs` | Common launcher stand-in and fixture I/O for Win3.x and Win95 patch-script checks | Retain one helper for both consumers. Count assertions in the callers. |
| D0185 | `build/Test-AddonBackdatedInputs.mjs` | Actual FATADD C and ASM rebuild with backdated edits | Retain as a manual build-invalidation check with byte-for-byte source restoration. It modifies source timestamps and cannot join routine unit execution. |
| D0186 | `build/Test-BuildHygiene.mjs` | Owned cleanup and cache preservation controls | Retain as build tooling verification. The cleanup checks and timestamp rebuild checks in D0185 protect distinct behaviors. |
| D0187 | `build/Test-PackageIdentityTool.mjs` | Stamp and manifest validation, staged-package mutation and cleanup while a broker is live | Retain as build/package verification. It covers the tool and stage lifecycle; D0175–D0176 cover the product-side DLL and identity interpretation. |
| D0188 | `build/Test-PublicationBoundary.mjs` | Checks publication path controls and immutable archive contents | Retain once as the subordinate check invoked by addon publication verification. |
| D0189 | `build/unit-targets.mjs` | Shared cached-target builder and build receipt helper | Retain one helper for the checkpoint lanes. Count the invoked cases in their owning components. |
| D0190 | `build/verify-audited-unit-checkpoint.mjs` | Runs the audited CTest, native and host-object lanes and reports timing | Retain as the aggregate driver. Its selection receipt is distinct from final default gate coverage. |
| D0191 | `build/verify-cab-tool.mjs` | Executes the CAB CLI on owned cabinets, including extraction and continuation | Retain as a tool-level contract. Keep its 21 commands in the same run. |
| D0192 | `build/verify-disabled-vxd.mjs` | Checks the test-only VxD disabling helper against direct and generated launcher config | Retain as a test-tool contract. All seven cases share synthetic profiles and exercise the existing launcher where required. |
| D0193 | `build/verify-early-windows-setup.mjs` | Win1.01 and Win2.03 patch, DOSONLY launcher selection and restoration | Retain one tool runner parameterized by Windows version. Its constructed media and launcher stand-in do not exercise the guest. |
| D0194 | `build/verify-guest-launch-inputs.mjs` | Stage copy receives published compatibility assets before Win95 launcher selection | Retain the preparation tool check. Missing inputs and wrong ownership are tested before invoking the fixture launcher. |
| D0195 | `build/verify-guest-path-preparation.mjs` | Path rebasing failures on missing PIF and occupied candidate output | Retain the no-write tool check, which owns a short disposable directory and verifies input preservation. |
| D0196 | `build/verify-lnk-tool.mjs` | Shortcut tool CLI round trips and failure preservation | Retain the tool lane. Its owned sample and optional original shortcuts exercise the command and artifact boundaries. |
| D0197 | `build/verify-patch-utilities.mjs` | PIF and hash CLI operations and output preservation | Retain one shared CLI check with separate suites. Reuse the runner without joining distinct executable contracts into a product unit. |
| D0198 | `build/verify-product-build.mjs` | CPU macro branch controls, compiler-profile audits and diagnostics link checks | Retain the build checks. Update its WOW compile-profile rule to the D0211 path. |
| D0199 | `build/verify-setup-profile.mjs` | Win95 Setup prepare-only PIF, ScanDisk options and failure preservation | Retain as a tool check of media-side argument and profile generation. |
| D0200 | `build/verify-setup-workflow.mjs` | Win95 Setup handoff to installed target using mocked launcher status and prompted path | Retain separately from prepare-only. It uses the same short-stage helper and asserts the post-launch handoff. |
| D0201 | `build/verify-setver-xp-identity.mjs` | SETVER original hash and exact per-version private table changes | Retain as archive and patched-artifact verification. The optional Win95 input reads a historical copy and makes no current Win95 runtime claim. |
| D0202 | `build/verify-unit-ctest.mjs` | Discovers, builds and executes x86/x64 CTest unit registrations | Retain the CTest lane invoked by D0190. Its registered cases are counted once in the aggregate. |
| D0203 | `build/verify-win31-preparation.mjs` | Prepares an owned Windows 3.1 test copy and checks payload and profile restoration | Retain as fixture preparation against original install and package inputs. It exercises setup of the integration environment. |
| D0204 | `build/verify-win31-probe-paths.mjs` | Binds DOS and Windows witness binaries to alternate guest paths | Retain the binding and no-write/refusal controls as probe-tool checks. |
| D0205 | `build/verify-win31-profile.mjs` | Builds path-keyed fixture profiles and checks the cache no-op | Retain the build-invalidation check. D0204 checks the late-binding operation, while this entry checks the cached profile builder. |
| D0206 | `build/verify-win3x-setup.mjs` | Offline Win3.0/3.1 Setup and launch profile checks | Retain one runner parameterized by version and its shared profile fixture. |
| D0207 | `build/verify-win95-installed-profile.mjs` | Focused LFN/FATADD activation and installed-profile initialization | Retain the drivers' registration, refusal and setup-generation tool checks. Both modes share the same short-stage helper. |
| D0208 | `build/verify-win95-launch-profiles.mjs` | Apply and reapply on an installed Win95 copy, with original backup inventory | Retain as an installed-artifact check. It exercises real source file identity and preservation across reapply. |
| D0209 | `build/verify-win95-setup-media.mjs` | Rebuild Setup media and verify CAB stream and recovery identity | Retain as media/tool verification. Archive contents and recovery assertions belong together. |
| D0210 | `build/verify-win95-setup-profile.mjs` | Synthetic Win95 launcher options, FATADD setup and recovery | Retain the offline command suite using D0184. It covers generated profile and synthetic recovery without needing a Win95 install. |
| D0211 | `build/wow_thunk_macro_boundary.c` | Asserts original WOW thunk macros are present in the original profile and absent in adapter builds | Move to `mvdm-host/wow32` beside the owning source hierarchy. The WOW32 build compiles both variants once and neither creates a runnable case. |
| D0212 | `build/wow-message-probes.cmake` | Root CMake definitions for native WOW message and DDE peers | Retain central build definitions. Capture, external message, cross-worker and pending-send runners use these integration targets. |
| D0213 | `common/application_search_test.c` | Native and scoped executable resolver rules | Move to `lib-win32/process-image` and call the real resolver directly. The former Common forwarding function has no production callers. Register x86/x64 and remove the launcher ABI's duplicate test invocation. |
| D0214 | `common/guest_memory_fixture.h` | Session test setup shared by capture, worker memory and redirector composition fixtures | Move to `support` with a Session-specific name. Update all three consumers to remove ownership implied by the old path. |
| D0215 | `common/base_srv/vdm_payload_test.c` | Protocol envelopes and copied payload validation through the actual Common transport provider | Register in Common unit coverage and preserve provider checks. The component-fixture entry delegates to that runner. Remove redundant identical header includes. |
| D0216 | `common/native-hook/packet_test.c` | Common native-hook packet encoding, lifetime and refusal checks | Already under its owning component and registered on x86/x64. Retain once. |
| D0217 | `common/rpc/frontend_control_test.c` | Client-side frontend RPC return, handle cleanup and ownership through test peers | Keep in Common and register in the shared Common RPC unit group. |
| D0218 | `common/rpc/interface_query_test.c` | Real local Windows RPC interface and cumulative deadline handling | Move to `integration/broker`; retain a focused invocation with the 10-second and remaining-budget checks. |
| D0219 | `common/rpc/management_test.c` | Management RPC result translation and disposal with controlled client stubs | Register in the Common RPC unit group and retain provider-specific assertions. |
| D0220 | `common/rpc/native_command_test.c` | Native-command RPC delivery, error mapping and caller-owned resources with controlled stubs | Register in the Common RPC unit group. Keep separate from the endpoint integration case. |
| D0221 | `common/rpc/worker_control_test.c` | Worker RPC handle, output reset and status contracts with controlled peers | Register in the Common RPC unit group. Shared build invocation preserves each executable's native-process isolation. |
| D0222 | `compat/base_classifier_path.c` | Classifier path projection, native layout, allocation and lifetime | Retain the x86/x64 fixture that reuses the selected product object. It owns path projection, while the non-mvdm classifier checks image categories. |
| D0223 | `compat/base_console_handle_test.c` | XP-tagged handles, native Console handle, file/pipe rejection and LastError | Register on x86/x64 through the existing fixture. The child creates its own Console when needed. Fix the assertion diagnostic newline. |
| D0224 | `compat/base_resource.c` | Native handle duplication and release through the resource adapter | Already in the x86/x64 selection. Retain the product object link and adapter-specific assertions. |
| D0225 | `compat/base_sound_sentry_test.c` | Maps the public BOOL provider result to NTSTATUS | Keep the Compat assertions under Compat and register on x86/x64. Separate the original caller's conversion in D0225a. |
| D0225a | D0225 split | Original NTUSER caller maps NTSTATUS to BOOL and invokes the provider once | Put the caller fixture under `non-mvdm/windows/core/ntuser/server`. Supply controlled status results and exercise no real accessibility signal. |
| D0226 | `compat/base_vdm_config.c` | Original BASE configuration mediation and input contracts | Retain the existing x86/x64 unit linked to the selected Compat provider. |
| D0227 | `compat/CMakeLists.txt` | CTest registrations for VM text, VM ingress and debug register tests | Retain the one registration per executable. The aggregate already invokes this CTest lane on both architectures. |
| D0228 | `compat/console_bitmap_test.c` | Local packed bitmap bounds, palette, mutex states and resource lifetime | Register in the cached Compat worker unit group. Leave presentation and IPC assertions with their respective owners. |
| D0229 | `compat/debug_registers_test.c` | Compat debugger context and CPU handoff using bounded providers | Retain the existing CTest registration. The separate worker binding fixture exercises its own binding contract. |
| D0230 | `compat/guest_environment_test.c` | Bounded DOS environment projection, duplicate replacement, validation and input preservation | Register in the Compat worker unit group. Seed a known SYSTEMROOT inside the owned test process. |
| D0231 | `compat/guest_memory_lease_boundary_test.c` | Checked guest leases and address rejection with bounded memory | Retain the existing x86/x64 unit. Session activation and CCPU mapping assertions already live with their respective providers. |
| D0232 | `compat/keyboard_origin_test.c` | Keyboard history selection, wrap, receipt batching and reset | Register in the Compat worker unit group. BIOS buffer join and hardware-controller assertions are separate. |
| D0233 | `compat/monitor_printer_test.c` | Compat monitor and printer dispatch through controlled callbacks | Already registered under Compat. Keep the native unit profile and existing marker. |
| D0234 | `compat/mvdm_vm_ingress_test.c` | VM ingress ownership with mock CPU and broker boundaries | Retain the existing CTest unit on both architectures. |
| D0235 | `compat/ntioapi_completion_test.c` | Completion conversion and cleanup through mocked native calls | Register in the Compat worker unit group. Keep deterministic completion cases separate from real host ABI comparison. |
| D0236 | `compat/ntioapi_facade_test.c` | Compat declarations and I/O exit status compared with local NTDLL | Register on x86/x64. The test probes controlled invalid inputs and needs no external endpoint. |
| D0237 | `compat/physical_mapping_ems_lifecycle_test.c` | Native commit, alias, decommit and rebind over 32 EMS cycles | Merge into D0241, preserving checks for zeroed recommitted bytes, alias redirection and resource balance. |
| D0238 | `compat/physical_mapping_fixture.h` | Stub guest allocator and fatal-error seam for real native views | Keep once, shared by the normal mapping and allocation-failure executables. |
| D0239 | `compat/physical_mapping_lifetime_test.c` | Allocation failure, capacity refusal and independent release | Move its test registration out of the thread lifecycle profile into the physical mapping profile. The allocator substitutions still need a separate executable. |
| D0240 | `compat/physical_mapping_query_test.c` | Two-owner external-page lookup against a deterministic model | Merge into D0241 with its address, error preservation and 1,000-step model checks intact. |
| D0241 | `compat/physical_mapping_test.c` | Two-owner native aliases, low-address restoration, retained backing and detach | Make this the normal mapping executable with D0237 and D0240. Build on x86/x64 using only Compat providers and native operations. Remove the unused worker-shell link target. |
| D0242 | `compat/redirector_async_publication_test.c` | Async result and guest memory lease completion | Retain the x86/x64 Compat unit. Its controlled CPU and lease seams keep it independent of the live redirector. |
| D0243 | `compat/redirector_guest_copy_fixture.c` | Bounded OEM guest copies and overflow reporting | Retain the current x86/x64 Compat unit. The test uses the actual host conversion routine. |
| D0244 | `compat/redirector_oem_fixture_binding.h` | Shared force-included test binding for Windows DBCS conversion | Retain the shared Compat fixture header. It serves both adapter and original-provider tests without counting a separate case. |
| D0245 | `compat/rtl_counted_oem_test.c` | Counted string initialization, OEM capacity and thread environment lifetime | Register on x86/x64. Retain the current release check until the common delivery test entry takes over its invocation. |
| D0246 | `compat/softpc_event_thread_shutdown_fixture.c` | Compat admission, failed start, terminal join and late resume refusal | Retain the x86/x64 thread lifecycle unit. P114 adds close before resume with preserved suspend count, absorbing D0977. |
| D0247 | `compat/softpc_firmware_resource_fixture.c` | Firmware lookup failure with no product resources in the executable | Register x86/x64 as a standalone unit. Cover null and unknown names, absent known resources and unchanged output. Remove its duplicate execution from the package-resource runner. |
| D0248 | `compat/softpc_media_resource_fixture.c` | Staged media layout, real SYSTEM.INI shadow lifetime and flat-copy refusal | Retain in the package-resource integration runner. Both positive and refusal paths use the same fixture. |
| D0249 | `compat/softpc_observer_error_test.c` | Error preservation with trace sink enabled, disabled and unavailable | Retain its existing four-case x86/x64 Compat registration. |
| D0250 | `compat/softpc_wow_boot_environment_fixture.c` | WOW guest startup environment and allocation ownership | Register x86/x64 independently of the media stage. Use an explicit expected root and locally seeded host environment. Remove duplicate package-runner execution. |
| D0251 | `compat/software_video_publisher_test.c` | Bounded publication worker with local events and a controlled sink | Register x86/x64. P117 adds the distinct dirty-epoch assertions from D1061 here. |
| D0252 | `compat/system_root_test.c` | Product-root path construction and length and traversal rejection | Register the existing worker target. The fixture executable lives below the expected root supplied by the runner. |
| D0253 | `compat/v7_pointer_test.c` | V7 software cursor state, clipping, AND/XOR, restore and damage | Register the existing worker target. The separate graphics publication fixture validates the consumer and does not replace pointer primitives. |
| D0254 | `compat/verify-native-resolution.cmake` | Explicit CMake runner for native USER/GDI export resolution and cache measurements | Retain as a host probe. The per-process runs isolate cached resolver state and load actual system modules. |
| D0255 | `compat/vm_text_test.c` | Compat VM text frame freshness, palette, cursor and buffer behavior | Retain its existing x86/x64 CTest unit under Compat. |
| D0256 | `compat/wow_class_copy_unwind_fixture.c` | Exact production class-copy body's heap ownership and unwind | Already selected in the native unit runner. Retain its Boolean failure, exception and allocation fallback assertions. |
| D0257 | `compat/wow_common_dialog_calls_fixture.c` | Exact Compat dialog boundary with controlled provider calls | Already selected as a unit. Its native reference companion stays outside the unit list. |
| D0258 | `compat/wow_cursor_resource_route_fixture.c` | Compat cursor resource routing and failure handling through controlled providers | Retain the existing registered unit and route-specific assertions. |
| D0259 | `compat/wow_gdi_alias_fixture.c` | GDI alias semantics, native lifetime and object-type handling | Retain the registered x86/x64 unit. |
| D0260 | `compat/wow_gdi_alias_scale_fixture.c` | GDI alias lookup and churn samples at different table sizes | Keep as an opt-in measurement built by its dedicated target. Regular behavior is covered by D0259. |
| D0261 | `compat/wow_hook_native_binding_fixture.c` | Native hook argument and binding lifecycle with a controlled provider | Retain the registered Compat unit. The native/USER16 chain is tested separately. |
| D0262 | `compat/wow_input_membership_fixture.c` | Compat input membership and logical component edges | Retain its bounded `membership-original` unit selection. Neighboring focus, capture and caret cases use live host state. |
| D0263 | `compat/wow_input_plan_scale_fixture.c` | Measures input group plan construction, application and release at scale | Retain as a dedicated benchmark. The bounded membership test covers logical state changes. |
| D0264 | `compat/wow_native_resolution.c` | Actual host private exports, cold initialization and cache measurement | Keep together with D0254 as an opt-in host probe with process isolation between export cases. |
| D0265 | `compat/wow_native_wait_publication_fixture.c` | Exact wait-publication projection unwind with controlled boundaries | Already selected in the x86 native unit group. |
| D0266 | `compat/wow_owned_view_read_fixture.c` | Exact fast owned-view read projection | Retain its x86 unit selection. Comparison and timing modes remain explicit. |
| D0267 | `compat/wow_registration_trace_error_fixture.c` | LastError across disabled, invalid, oversized and enabled trace paths | Register x86 and require a trace file as a positive witness for the enabled path. |
| D0268 | `compat/wow_registry_lease_fixture.c` | Token lifetime, close and shutdown wait, exception unpin and capacity | Register the bounded x86 unit mode. Check all 4,096 slots once in unit mode and retain the opt-in benchmark. Share provider stubs with D0270. |
| D0269 | `compat/wow_registry_provider_fixture.c` | Shadow registry and Compat token provider concurrency on an owned file | Register x86/x64. It uses a private fixture file and exercises concurrent reads and writes and unlock after a controlled error. |
| D0270 | `compat/wow_registry_shutdown_fixture.c` | Actual binding object invalid-output path and populated shutdown | Retain the x86 product-object unit. Extract shared provider stubs so D0268 no longer includes an unrelated test entrypoint. |
| D0271 | `compat/wow_required_root_capture_fixture.c` | Exact required-root capture and refusal with controlled providers | Retain the existing x86 Compat unit. |
| D0272 | `compat/wow_shared_clock_test.c` | Independent clock pages, update thread lifetime, retry and disposal | Register the existing x86 Compat worker fixture. It owns its events and thread. |
| D0273 | `compat/wow_user_runtime_fixture.c` | Compat runtime lifecycle and callout reacquisition | Retain the existing Compat unit. Its peer and callout assertions complement D0274. |
| D0274 | `compat/wow_user_session_binding_fixture.c` | Compat session binding, child inheritance, rollback and terminal retry | Retain the existing unit. Its lifecycle seam uses controlled providers. |
| D0275 | `compat/wow_window_entry_scale_fixture.c` | Throughput and capacity measurements for the window entry provider | Retain the dedicated benchmark outside the ordinary unit selection. |
| D0276 | `compat/wow_window_graph_test.c` | Window graph validation, full slot identity, missing links and cycle refusal | Register the x86 Compat worker fixture. The test operates on bounded rows and does not open windows. |
| D0277 | `compat/base-dispatch/base_dispatch_test.c` | Native BASE dispatch through a controlled connection provider | Register its x86 worker target. The private original message headers describe ABI inputs and the unit links the Compat dispatcher. |
| D0278 | `compat/command/application.c` | Owned mapped-drive resolution and command composition, plus INI encoding refusal | Register lookup and BOM refusal in CTest on both architectures with configure-time synthetic inputs. |
| D0279 | `compat/command/CMakeLists.txt` | Test graph for mapped command contracts with shared providers | Reuse the existing application executable and inputs for CTest. Keep the separately runnable launch-directory integration fixture. |
| D0280 | `compat/command/command_guest_launch.c` | Bounded guest launch coordination and exit | Retain the existing CTest unit instead of repeating it through another runner. |
| D0281 | `frontend-base/channel_test.c` | Channel framing, cancellation, rollback and reply ordering | Register the existing x86 worker and x64 frontend targets in the same Frontend Base unit suite. |
| D0282 | `frontend-base/service_test.c` | Lifecycle authority, release ordering and failed-join preservation | Register both existing product target variants. Keep service assertions under Frontend Base. |
| D0283 | `frontend-base/video_test.c` | Video staging, explicit commit, cancellation and serial order all call the compat provider | P116 moves this receiver unit to compat CTest on x86/x64 and adds an incomplete legacy data feed assertion. |
| D0284 | `integration/base_client_rpc_first_test.c` | Original BASE, native worker and launcher behavior through actual RPC and service peers | Retain the shared executable invoked by `verify-s7-rpc-fixtures.mjs`. The fixture verifies the production handoff chain beyond individual client adapters. |
| D0285 | `integration/broker_frontend_bootstrap_test.c` | Broker-owned request admission, frontend binding, worker loss and result consumption | Retain the live RPC fixture used by broker and product verification. |
| D0286 | `integration/check-nesticle-frames.mjs` | Recognizes menu pixels in three captured NESticle frames and preserves viewable evidence | Retain as verifier support. It consumes captured frames and adds no separate production test. |
| D0287 | `integration/console_input_contract_fixture.c` | Native Console input, screen readback and live VDM session composition | Retain as a private-desktop integration check. Uses a detached, owned Console for queue and resize assertions. |
| D0288 | `integration/default_media_probe.asm` | Independent DOS query stimulus for configured default devices | Retain as `DEFAULTS.COM`, used by the DOS device/media verifier. |
| D0289 | `integration/dos4gw-nesticle.md` | NESticle fixture provenance and acceptance procedure | Retain with its consuming integration runner. It contributes no runnable case. |
| D0290 | `integration/frontend-chain-plan.mjs` | Runtime setup and ordered targets shared by two frontend-chain runners | Retain one preparation helper for both live chain checks. |
| D0291 | `integration/krnlexec_fixture.asm` | Independent `KRNTEST.EXE` guest image for the KRNLEXEC driver control | Retain as the payload called by D0292. |
| D0292 | `integration/krnlexec_probe.asm` | DOS EXEC control with and without KRNLEXEC | Retain as `KRNPROBE.COM` and keep the exact driver and no-driver expectations in the SFT/Console verifier. |
| D0293 | `integration/krnlexec_windows_probe.asm` | Historical manual WIN.COM counter witness without a maintained build or runner | Remove the obsolete local source. Git blob `941839a09182b9b3d8efb213182f3f5beaaad187` and the T485 historical record preserve the original witness. |
| D0294 | `integration/monitor_rpc_test.c` | Actual monitor/worker/launcher management RPC and task lifecycle | Retain as integration. It exercises process ownership and real management endpoints. |
| D0295 | `integration/native_observation_probe.c` | Retired native descendant observation payload whose only current invocation checks its own missing-argument return | Remove the source, build target and two self-check executions. Git blob `4e41d24a5181e8f1a227e34598005cce87a155c3` preserves the former probe. |
| D0296 | `integration/nthook_install_test.c` | Hook installation, real subprocess behavior and failed-payload cleanup | Retain the live hook integration fixture with its existing worker and hook configurations. |
| D0297 | `integration/prepare-guest-probe-copy.mjs` | Shared short-path guest staging with explicit ownership and cleanup | Retain the common preparation helper. Its active Windows runners and bounded cleanup verifier share one owner check. |
| D0298 | `integration/prepare-guest-probes.mjs` | Builds independently authored probe media and copies it into owned destinations | Retain the shared fixture preparation CLI. |
| D0299 | `integration/rmmcompat-witness.inc` | Guest editor action definitions for the RMM compatibility check | Retain as an explicit dependency of the corresponding guest probe. |
| D0300 | `integration/run-prepared-windows-desktop.mjs` | Shared launch, observation and retirement of an isolated Windows desktop | Retain one executor across Windows 3.1 and Windows 95 integration entrypoints. |
| D0301 | `integration/sftcon_probe.asm` | Active SFT layout and native Console stimulus | Retain as `SFTTEST.COM`, used by the SFT/Console verifier. |
| D0302 | `integration/verify-application-search.mjs` | Launches the selected native image through Run16 and exercises guest COMMAND handoff | Remove six real-process launches whose resolver assertions are covered by the lib-win32 unit. Retain package-boundary selection, actual image identity and both handoff cases. |
| D0303 | `integration/verify-broker-io-handoff.mjs` | Real native, nested Console and nested Window stream return | Retain the child exit value, parent input return and CAF ownership receipts in integration. |
| D0304 | `integration/verify-broker-retirement.mjs` | Actual broker and worker retirement paths | Retain worker lifetime, fault exit and no-survivor receipts in integration. |
| D0305 | `integration/verify-chain-input-driver.mjs` | Exercises the input driver in a private desktop and real Console | Retain as a standalone harness check, including the missing-prompt negative control. |
| D0306 | `integration/verify-command-native-edit-return.mjs` | Real modern EDIT and the resumed DOS COMMAND | Retain the EDIT screen and subsequent MEM output from the same guest run. |
| D0307 | `integration/verify-command-observation.mjs` | Cold start, cooked Console input and Window typeahead | Retain as guest and host input integration. The modes have distinct readiness and input witnesses. |
| D0308 | `integration/verify-component-fixtures.mjs` | Mixed focused entry for frontend-base, worker lifecycle, command binding, pinned window library and native worker | Keep the documented composition and manifest checks. Frontend Base and broker protocol already delegate to shared unit profiles. The related NTCON parser and record conversion now run in their own component profile. |
| D0309 | `integration/verify-console-caf-return.mjs` | Real CAF return after a task deletes itself, closes, or exits | Retain the input echo, live frontend and broker management receipts. |
| D0310 | `integration/verify-console-close-contract.mjs` | Repeats the same three client invocations and exit contracts as the Console transport runner | Delete duplicate wrapper and package staging. The maintained runner selects `--only console-client-test` and verified all three real Console exits. |
| D0311 | `integration/verify-console-source-handoff.mjs` | Real Console re-entry, with a separate Window-close control | Retain both validated source-reentry routes as integration cases. |
| D0312 | `integration/verify-continuous-worker-chain.mjs` | Transfers foreground across staged payloads and observes the same authenticated frontend and broker | Retain the real multi-process cycle, direct exit values, stable identity, returned DOS parent and eventual frontend retirement. |
| D0313 | `integration/verify-cpu-guest-programs.mjs` | Boots real DOS workloads for CPU/BIOS/EMS and checks control receipts | Retain the guest instruction/interrupt execution and independent failing-oracle control outside the unit gate. |
| D0314 | `integration/verify-dem-fcb-guest.mjs` | Assembles and runs the guest FCB request sequence and checks its wire receipt | Retain DOS FCB entry and process retirement as package integration. |
| D0315 | `integration/verify-direct-task-trace.mjs` | Observes DIRECT records over management RPC while a real target is waiting | Retain read-only snapshot invariants, target output and direct exit status in integration. |
| D0316 | `integration/verify-dlc-provider-boundary.mjs` | Runs INT 5Ch without the optional host DLC provider and reads the DOS status | Keep status `07` as a guest integration witness. The existing MVDM host units independently cover allocation, queue delivery and loader failure. |
| D0317 | `integration/verify-dos4gw-nesticle.mjs` | Runs DOS4GW with verified fixture inputs, captures the visible menu and exercises input | Retain in the Full gate with its fixture identity and nonempty frame proofs. |
| D0318 | `integration/verify-dos-command-continuation.mjs` | Executes DOS or native batches and a native GUI under COMMAND | Retain real errorlevel, native GUI startup marker and continued COMMAND execution in integration. |
| D0319 | `integration/verify-dos-device-media.mjs` | Starts original SHARE/ANSI and tests startup media settings | Retain distinct absent/loaded driver control, screen-cell witness, BLASTER and DOS SFT checks. |
| D0320 | `integration/verify-dos-frame-publication.mjs` | Runs DOS with an instrumented package and decodes visible or wire-captured frames | Retain as a guest integration diagnostic for idle deduplication and ordered frame publication. |
| D0321 | `integration/verify-dos-guest-state.mjs` | Runs real guest INT21, DPMI debug, mouse, serial and DEM probes | Retain guest integration. The DEM directory-reset host case remains separate because it relies on real filesystem queries and `NtVdmControl`. |
| D0322 | `integration/verify-dos-identity-pair.mjs` | Captures DOS identities from a diagnostic worker and releases two instances in controlled order | Move to `observation/verify-dos-identity-pair.mjs`. Its capture receipt records an experiment. The separate analyzer interprets the identity evidence. |
| D0323 | `integration/verify-dos-native-loss.mjs` | Verifies distinct real target and waiter losses during nested task execution | Retain process identity, live survivor and resumed COMMAND witnesses in integration. |
| D0324 | `integration/verify-dos-observation.mjs` | Checks actual guest execution against broker observations and the Direct stack | Retain instance relation and exclusion checks across the full path. The bounded publisher unit now runs in the Worker Base profile. |
| D0325 | `integration/verify-dos-wow-isolation.mjs` | Runs WOW and DOS concurrently and checks surviving DOS activity after closing the identified WOW worker | Retain the independent worker, frontend and real recovery receipts as package integration. |
| D0326 | `integration/verify-dpmi-prebuilt-cleanup.mjs` | Runs verified DPMI binaries that allocate, resize and leave live blocks on exit | Retain the guest exit and restored allocation capacity witnesses. |
| D0327 | `integration/verify-forcedos.mjs` | Exercises actual DOS, WOW and native execution through alternate and nested routes | Retain execution and exit evidence across the launcher/worker boundary. |
| D0328 | `integration/verify-frontend-lifetime.mjs` | Observes real frontend, launcher and worker lifetime with isolated participants | Retain the normal/individual-loss and unrelated-survivor contracts for host integration. |
| D0329 | `integration/verify-frontend-relaunch.mjs` | Runs repeated native/DOS transitions and checks cooked input and the original caller | Retain three selectable relaunch profiles with real process and prompt return. |
| D0330 | `integration/verify-frontend-restoration.mjs` | Probes failed restoration calls in an actual Console fixture | Retain the private desktop and Console fault coverage in integration. |
| D0331 | `integration/verify-frontend-transport-contracts.mjs` | Mixed host transport and bounded NTCON dispatcher cases | Move pointer and frame-dispatch execution to the NTCON unit profile. Remove the duplicate synthetic mouse execution from the private desktop selection. Keep observed Console lifecycle and input handoff. |
| D0332 | `integration/verify-guest-audio-output.mjs` | Exercises DOS DSP/DMA and observes rendered host audio | Retain as hardware/environment dependent integration. |
| D0333 | `integration/verify-guest-desktop-startup.mjs` | Runs Windows desktop startup, windowed DOS fullscreen roundtrip and mode evidence | Retain actual guest/window witnesses in the Full gate. |
| D0334 | `integration/verify-guest-lfn.mjs` | Runs actual guest LFN requests including concurrent enumeration and codepage assertions | Retain guest/SFT/provider composition in integration. |
| D0335 | `integration/verify-guest-windows-audio.mjs` | Runs guest MCI playback and compares rendered audio | Retain the reused Windows runtime, optional display transition and real WAV/MIDI witnesses. |
| D0336 | `integration/verify-memory-transition-guest.mjs` | Runs actual XMS, EMS, DPMI and TSR payloads under selected launch routes | Retain memory transition and guest/parent exit evidence. |
| D0337 | `integration/verify-missing-hook-dll.mjs` | Exercises actual launched peers with the optional DLLs absent for all four width pairs | Retain cross-process fallback, isolated fixture copies and matching output. |
| D0338 | `integration/verify-mixed-batch.mjs` | Executes mixed native, DOS and WOW batches through real shells and collects a journal | Retain payload execution order, machine-width and GUI witnesses. |
| D0339 | `integration/verify-monitor-tree-integration.mjs` | Issues real management queries and closes selected test processes while unrelated tasks remain active | Retain process and task-tree correspondence in integration. Move the related monitor layout fixture to `ntmon-exe`, where its mocked selection logic runs without a Console. |
| D0340 | `integration/verify-native-console-close.mjs` | Closes a real Console with observed nested process ownership | Retain actual closure and survival assertions, separate from mocked client close contracts. |
| D0341 | `integration/verify-native-console-reference.mjs` | Observes Windows Console behavior through standalone native payloads | Move to `observation/verify-native-console-reference.mjs`. Preserve all three reference cases and their unavailable-host result. |
| D0342 | `integration/verify-native-console-routing.mjs` | Runs native targets through isolated launcher packages and inspects startup, streams and frontend identity | Retain real redirect/append/pipeline results and frontend recovery. |
| D0343 | `integration/verify-native-guest-output.mjs` | Runs native EXE and BAT callers across a guest Console boundary | Retain shared output and exact direct exit code. |
| D0344 | `integration/verify-native-gui-routing.mjs` | Launches actual native GUI targets and observes package-domain routing and completion | Retain interactive and process identity witnesses. |
| D0345 | `integration/verify-native-hook-chain.mjs` | Runs native CMD chains and observes DOS and WOW execution through the actual staged package | Retain machine, process, window and exit witnesses. |
| D0346 | `integration/verify-native-machine-projection.mjs` | Relates real process architecture to the broker and monitor projection | Retain direct/reentry/GUI identity checks across package components. |
| D0347 | `integration/verify-native-modal-control.mjs` | Observes a real native dialog and peer window during cancellation | Retain host window lifecycle and isolation evidence. |
| D0348 | `integration/verify-native-monitor.mjs` | Observes the real NTMON screen under a native launcher | Retain visible tree and architecture labels as end-to-end checks, separately from NTMON logic. |
| D0349 | `integration/verify-native-observation.mjs` | Joins process receipts with real broker observations across creation, exit and reporting variants | Retain correlation, runtime coverage and native exit evidence. |
| D0350 | `integration/verify-native-vt-fidelity.mjs` | Uses native producers and a live Console to verify virtual-terminal output on two architectures | Retain native output fidelity integration. |
| D0351 | `integration/verify-nested-broker-lifecycle.mjs` | Observes real broker, worker, launcher and shell lifetimes in nested chains | Retain outcome-specific process and Console evidence. |
| D0352 | `integration/verify-ntvdm-export-live.mjs` | Loads a VDD in an actual DOS session and observes export calls during MEM | Retain the live export and guest completion receipts. |
| D0353 | `integration/verify-ntvwm-carrier.mjs` | Runs carrier fixtures under an isolated native package | Retain actual console/process/game behavior as integration. The related controlled input geometry fixture now runs under the NTVWM unit owner. |
| D0354 | `integration/verify-ntvwm-session-management.mjs` | Observes real NTVWM session identity, trace and lifecycle over management RPC | Retain the end-to-end session cases. Test controlled next-command handle ownership separately through the new NTVWM unit profile. |
| D0355 | `integration/verify-original-dos-programs.mjs` | Exercises actual shipped DOS tools and their command, file and TSR behavior | Retain original binary execution and output checks. |
| D0356 | `integration/verify-pic-reset-eoi.mjs` | Links production PIC, RTC and mouse devices and optionally verifies IRQ delivery in a real DOS guest | Retain the host-device composition and guest controls with link provenance. |
| D0357 | `integration/verify-redirector-guest.mjs` | Compares native enumeration and checks DOS async, NetAPI and message routes | Retain environment-dependent provider and guest integration. |
| D0358 | `integration/verify-root-carrier-exit.mjs` | Checks real root process exits and independent Console behavior across nested callers | Retain process, output and carrier-exit witnesses. |
| D0359 | `integration/verify-run16-dos-control.mjs` | Sends generated Console control events to real DOS COMMAND sessions | Retain control delivery and actual post-control execution receipts. |
| D0360 | `integration/verify-run16-service-loss.mjs` | Observes package broker loss while native or WOW targets are active | Retain real ownership, closure and survival checks. |
| D0361 | `integration/verify-s44-vdd-shadow.mjs` | Uses actual VDD callbacks and DOS MEM output around shadow registry setup and worker lifetime | Retain startup, callback and teardown integration. |
| D0362 | `integration/verify-s7-rpc-fixtures.mjs` | Uses real isolated broker identity, RPC requests and wait participants | Retain package authentication and lifecycle receipts in integration. |
| D0363 | `integration/verify-sftcon.mjs` | Runs SFT/Console driver probes or delegates Windows startup to the shared runner | Retain real guest driver, file-capacity and startup evidence. |
| D0364 | `integration/verify-shadow-readers.mjs` | Runs original readers through the shadow provider and checks traces | Retain actual guest and original reader integration. |
| D0365 | `integration/verify-text-geometry-handoff.mjs` | Exercises real text geometry through alternating guest and native output | Retain observed row, viewport and caller receipts in integration. |
| D0366 | `integration/verify-twelve-target-chain.mjs` | Runs real multi-target chains and observes identity, return values and ordering | Retain the end-to-end chain and management evidence. |
| D0367 | `integration/verify-video7-mode-flags.mjs` | Uses BIOS calls in a guest under default and all-modes configuration | Retain actual video mode admission and guest exit receipts. |
| D0368 | `integration/verify-video-frame-delivery.mjs` | Observes real guest frame delivery, palette and later text at the receiver | Retain the transport witness. Separate the related original text provider and Compat binding assertions into component units. |
| D0369 | `integration/verify-win101-mouse-driver-guest.mjs` | Runs guest mouse-driver probes with separate INT 33h mock and real providers | Retain guest execution and original ABI receipts. |
| D0370 | `integration/verify-win16-boundary-probes.mjs` | Runs authored/prebuilt Win16 probes for discovery, callbacks and generic-call controls | Retain actual WOW task and guest report evidence. |
| D0371 | `integration/verify-win16-ddeml-probe.mjs` | Loads a verified original DDEML DLL and checks init/register/callback behavior | Retain original binary and real Win16 receipts. |
| D0372 | `integration/verify-win16-directory-probe.mjs` | Exercises Win16 directory enumeration against a temporary host drive alias | Retain the host/guest comparison, alias ownership and optional window diagnostics. |
| D0373 | `integration/verify-win16-guest-contracts.mjs` | Runs real DC, printing and dialog witnesses, including task retirement | Retain separate cases and end-to-end output validation. |
| D0374 | `integration/verify-win16-message-probe.mjs` | Exercises guest and native window messages with controlled cross-worker or callback variants | Retain real message exchange, payload and completion evidence. |
| D0375 | `integration/verify-win16-multimedia-timer-probe.mjs` | Loads actual guest DLLs and observes USER/multimedia timer, MCI and OLE behavior | Retain real guest markers and variant-specific retirement. |
| D0376 | `integration/verify-win16-native-launch.mjs` | Runs Win16 WinExec and inspects the real native launch witness | Retain input identity, guest result and launched target evidence. |
| D0377 | `integration/verify-win16-printdlg.mjs` | Checks PrintDlg cancellation and returned printer-default handle semantics | Retain both real guest cases. D0373 instead validates dialog construction and retirement or actual output. |
| D0378 | `integration/verify-win16-service-probes.mjs` | Runs actual Win16 Winsock and ToolHelp fixtures | Retain the end-to-end cancellation, report order and cleanup assertions. |
| D0379 | `integration/verify-win16-shell-hook-probe.mjs` | Runs actual shell, clipboard and media variants with guest and host witnesses | Retain the environment-dependent paths and per-case results. |
| D0380 | `integration/verify-win31-groups.mjs` | Runs the real GRP executable for installed profiles and file-format changes | Retain the installed profile and command-line artifact checks. |
| D0381 | `integration/verify-win31-mouse-mocks.mjs` | Executes guest mouse-driver fixtures with controlled guest providers | Retain original guest calling convention and callback receipts. |
| D0382 | `integration/verify-win31-patinvert.mjs` | Runs original Windows video driver cases and compares rendered pixel witnesses | Retain guest/driver composition and exact pixels in integration. |
| D0383 | `integration/verify-win95-bootlogo.mjs` | Runs real Win95 startup with the boot-logo matrix and captures visible frames | Retain the original media, adapter identity and frame checks in integration. |
| D0384 | `integration/verify-win95-loader.mjs` | Runs guest loader, allocation or menu diagnostics in a copied Win95 installation | Keep the guest diagnostic runner with its explicit real-runtime inputs. |
| D0385 | `integration/verify-win95-paging-result.mjs` | Parses existing loader results and compares paging-on/off evidence | Move the offline report comparator to `observation/verify-win95-paging-result.mjs`. Positive and negative parser controls use synthetic receipts. |
| D0386 | `integration/verify-win95-rmm.mjs` | Exercises the real Win95 guest RMM provider across DOSONLY/multitask selections | Retain original-driver identity, setup composition and actual guest results. |
| D0387 | `integration/verify-window-mouse.mjs` | Exercises real guest mouse input and host live-window handoff | Retain wire/guest receipts. Register the separate Compat bridge unit for relative motion, pressure and route ownership. |
| D0388 | `integration/verify-wow-app-interaction.mjs` | Runs real Win16 programs and verifies window, menu or dialogue interaction | Retain observed UI witnesses and explicit modes in integration. |
| D0389 | `integration/verify-wow-clipboard-transfer.mjs` | Verifies actual Clipboard sharing and independent owners across guest/host boundaries | Retain real desktop prerequisites, callback and owner exit cases. |
| D0390 | `integration/verify-wow-diagnostic-cost.mjs` | Runs diagnostic workloads and their bounded baselines to compare measured costs | Retain paired measurement and control roles. Exclude these diagnostic timing runs from the default unit count. |
| D0391 | `integration/verify-wow-edit-tabstop-guest.mjs` | Watches real guest edit-control progress with a matched diagnostic build and observer | Retain the package and provider identity, task ownership and stage evidence. |
| D0392 | `integration/verify-wow-external-native.mjs` | Exercises actual guest/native message groups with coherent staged images | Retain provider, process and message exchange evidence. |
| D0393 | `integration/verify-wow-guest-api.mjs` | Executes Win16 API probes and decodes guest control and embedding receipts | Retain real guest transitions and separate diagnostic timeout control. |
| D0394 | `integration/verify-wow-host-attach-failure.mjs` | Runs isolated app startup with controlled WOW32 provider failures | Retain actual loader error, diagnostic marker and process exit. |
| D0395 | `integration/verify-wow-idle-shared.mjs` | Runs actual WOW worker combinations and guest shutdown | Retain separate startup, shared-worker lifetime and CBT/dialogue witnesses. |
| D0396 | `integration/verify-wow-logon-gameplay.mjs` | Observes WinMine with a real logon environment and owned process lifetime | Retain the explicit runtime and console/session boundary checks. |
| D0397 | `integration/verify-wow-mine-gameplay.mjs` | Drives real WinMine and its modal or sibling task variants | Retain the user interaction and task retirement witnesses in integration. |
| D0398 | `integration/verify-wow-mine-latency.mjs` | Drives real WinMine and reads posted-input intervals | Keep as an optional measurement workload, outside the unit count. |
| D0399 | `integration/verify-wow-observer-cost.mjs` | Pairs a real measured run with observer instrumentation and controls | Keep as a performance comparison, outside the unit count. |
| D0400 | `integration/verify-wow-output-contracts.mjs` | Executes a real GDI guest and checks its output receipt and exit | Retain guest output integration separately from bounded WOW provider tests. |
| D0401 | `integration/verify-wow-paired-callback-cost.mjs` | Compares frozen baseline and instrumented callback runs under fixed sampling | Retain paired benchmark and image-identity receipts outside the unit count. |
| D0402 | `integration/verify-wow-paired-latency.mjs` | Compares staged runtime variants using EMS and actual guest latency observations | Retain the paired benchmark independently of default units. |
| D0403 | `integration/verify-wow-sol-options.mjs` | Exercises real Solitaire options and observed dialogue lifetime | Retain the host-dependent guest options gate. |
| D0404 | `integration/verify-wow-write-lifecycle.mjs` | Runs original WRITE and verifies restart lifecycle in a staged package | Retain the actual application and resource retirement path. |
| D0405 | `integration/verify-xms-block-guest.mjs` | Runs genuine XMS probes and checks guest/worker outcomes | Retain full-path XMS evidence. Existing MVDM Host units independently cover startup, move and allocation. |
| D0406 | `integration/win31_empty_profile_probe.asm` | Guest PROFILE.EXE checks the installed empty-profile case | Retain the authored integration input in the Win31 matrix graph. |
| D0407 | `integration/win31_patinvert_probe.asm` | Guest PATINV.EXE emits the video-driver pixel witness | Retain the authored input to the Win31 graphics integration. |
| D0408 | `integration/win31_progman_dde_probe.asm` | Guest DDE.EXE exercises the running Program Manager's DDE path | Retain the authored input to the Win31 DDE integration. |
| D0409 | `integration/worker_identity_version_test.c` | Launches the real service and exercises authenticated identity and version negotiation | Retain broker integration including the previous client rejection. |
| D0410 | `integration/wow_cursor_resource_fixture.c` | Uses real USER cursor and resource lifetime | Retain the host integration; the bounded route behavior is covered separately in Compat. |
| D0411 | `integration/wow_embedding_guest.asm` | EMBTEST.EXE observes real guest embedding activity | Retain the input for the WOW guest API runner. |
| D0412 | `integration/wow_kerning_guest.asm` | KERNTEST.EXE observes real guest kerning responses | Retain the input for the WOW guest API runner. |
| D0413 | `integration/wow_palette_guest.asm` | PALTEST.EXE observes real guest palette operations | Retain the input for the WOW guest API runner. |
| D0414 | `integration/fixtures/wow_native_controls.c` | Exercises actual GDI surfaces and UI operations with native host providers | Retain the host-dependent control fixture. |
| D0415 | `integration/fixtures/wow_start_glass_fixture.c` | Mixed bounded StartGlass dispatch and real desktop calls | Move the dispatch fixture to Compat and register it on both architectures. Keep the actual desktop test in `integration/fixtures/wow_start_glass_desktop.c`. |
| D0416 | `integration/lfncmp95/README.md` | Describes isolated Win95 witness setup, ordinary/diagnostic gates and receipt limits | Retain alongside the guest fixtures. |
| D0417 | `integration/lfncmp95/read-result.mjs` | Compares guest reports with actual names and bytes in the captured drive | Retain as a companion evidence reader for the LFN witness family. |
| D0418 | `integration/lfncmp95/vdd-load-failure.c` | Supplies alternate VDD load behavior to the guest witness | Retain as a negative integration input. |
| D0419 | `integration/lfncmp95/vdd-unavailable.c` | Produces unavailable-provider variants for the guest witness | Retain the negative integration variants and their separate receipts. |
| D0420 | `integration/lfncmp95/win32-directory.h` | Implements guest directory and mapped-drive probes included by the Win32 witness | Retain with the witness. |
| D0421 | `integration/lfncmp95/win32-files.c` | Builds LFNTEST.EXE to run against installed Win95 and the actual driver pair | Retain as a guest execution input. |
| D0422 | `integration/lfncmp95/win32-lifetime.h` | Exercises child process cleanup of open files and searches | Retain with the Win95 witness. |
| D0423 | `integration/lib-nxvm/fixtures/window_frame.h` | Byte-identical duplicate of the lib-nxvm unit fixture | Delete the duplicate. Both real-window sources include the canonical header. Related NTCON payload duplication is consolidated into the lib-nxvm frame-copy unit. |
| D0424 | `integration/lib-nxvm/integration/kvm_window_modal_smoke.c` | Runs actual Win32 modal-window behavior | Retain the labeled desktop integration case and use the shared frame helper. |
| D0425 | `integration/lib-nxvm/integration/kvm_window_retirement_smoke.c` | Creates real windows and exercises termination and fault boundaries | Retain the labeled desktop integration case and use the shared frame helper. |
| D0426 | `integration/multitask/scheduling-witness.cmd` | Produces native CMD version and completion evidence for the guest scheduling path | Retain as a staged integration payload. |
| D0427 | `integration/multitask/verify-win31-profile-witness.mjs` | Runs real profile persistence or Program Manager DDE against a copied guest | Retain guest groups, files, DDE and startup receipts. |
| D0428 | `integration/multitask/verify-win31-setup-modes.mjs` | Runs the Win31 installation/mode matrix with live DOS scheduling and mouse input | Retain real guest and host handoff witnesses. |
| D0429 | `integration/multitask/verify-win95-guest-only.mjs` | Checks guest-only launch refusal and actual DOS/WIN95 behavior for the selected driver setting | Retain the real guest and launch policy evidence. |
| D0430 | `integration/multitask/verify-win95-launch-matrix.mjs` | Runs real Win95 desktop/DOS behavior over launch configurations | Retain the matrix with its existing shared scheduling helper. |
| D0431 | `integration/multitask/win31-scheduling-child.asm` | Guest SCHED.COM signals running, release and completion | Retain with the live scheduling witness. |
| D0432 | `integration/multitask/win95-guest-only.asm` | Authored Win95 guest launch policy stimulus | Retain with `verify-win95-guest-only.mjs`. |
| D0433 | `integration/multitask/windows-scheduling.mjs` | Shared Win31/Win95 isolated scheduling and mouse observation helper | Retain both live heartbeat and process/guest route receipts. |
| D0434 | `integration/ntvdm64-386/assert-pointer-frames.mjs` | Reads three captured text frames to verify inversion across a real frame update | Retain the documented offline observation reader. |
| D0435 | `integration/ntvdm64-386/build-vm-identity.mjs` | Delegates probe assembly and captures build evidence | Retain the shared Win31/Win95 identity build helper. |
| D0436 | `integration/ntvdm64-386/comspec-exit.c` | Native COMSPEC stimulus for staged return-code tests | Retain the authored executable input. |
| D0437 | `integration/ntvdm64-386/comspec-input.c` | Native COMSPEC stimulus for staged input handoff | Retain the authored interactive input. |
| D0438 | `integration/ntvdm64-386/dos-identity.asm` | Guest probe emits DOS instance identity receipts | Retain the fixture behind the two Windows identity runners. |
| D0439 | `integration/ntvdm64-386/dos-retirement.asm` | Guest probe supplies instance retirement markers | Retain with the Win31/Win95 identity builds. |
| D0440 | `integration/ntvdm64-386/dos-reuse.asm` | Guest probe exercises handle and instance reuse | Retain the authored fixture for the real guest identity lifecycle. |
| D0441 | `integration/ntvdm64-386/editor-actions.inc` | Shared guest editor input, menus and launch sequence | Retain the controller include shared by the Windows editor fixtures. |
| D0442 | `integration/ntvdm64-386/editor-blocking-actions.inc` | Guest controller checks blocking command order and DOS/PE routing | Retain the blocking profile in the shared controller. |
| D0443 | `integration/ntvdm64-386/editor-data.inc` | Controller markers and frontend exchange data | Retain as fixture input with no separate execution. |
| D0444 | `integration/ntvdm64-386/editor-events.inc` | Event and evidence definitions for the controller | Retain as fixture input with no separate execution. |
| D0445 | `integration/ntvdm64-386/editor-fullscreen-probe.mjs` | Native window and input evidence for actual guest transitions | Retain the shared Alt+Enter and menu verification used by the editor runner. |
| D0446 | `integration/ntvdm64-386/editor-production-key.inc` | Controller adapter for real frontend keyboard delivery | Retain the native input path used for guest editor evidence. |
| D0447 | `integration/ntvdm64-386/editor-production-mouse.inc` | Controller adapter for real frontend mouse input | Retain the actual mouse delivery witness. |
| D0448 | `integration/ntvdm64-386/editor-routines.inc` | Shared controller routines for input, geometry and child lifetime | Retain the common routines in the existing builds. |
| D0449 | `integration/ntvdm64-386/editor-text-child.inc` | Guest DOS text child lookup and geometry | Retain where the on-screen editor's child needs to be identified. |
| D0450 | `integration/ntvdm64-386/editor-welcome.inc` | Dismisses the identified guest welcome window | Retain as fixture setup with no separate execution. |
| D0451 | `integration/ntvdm64-386/editor-win95-actions.inc` | Win95 controller chooses shared and blocking actions | Retain selection of the existing shared profiles. |
| D0452 | `integration/ntvdm64-386/frontend-mouse-request.inc` | Format for the guest controller's frontend input request | Retain as fixture input with no separate execution. |
| D0453 | `integration/ntvdm64-386/host-continuation.c` | Worker diagnostic target records continuation and dispatch through an instrumented host | Retain the diagnostic target separately from production unit evidence. |
| D0454 | `integration/ntvdm64-386/host-init-failure.c` | Opt-in worker link seam used by identity runners for guest initialization rollback | Retain alongside the identity fixture and its documented provider substitutions. |
| D0455 | `integration/ntvdm64-386/host-wake.c` | Independent host publisher and real guest interrupt delivery | Keep the documented guest diagnostic seam. Move the sequential wake registration, FIFO, rejection and reset assertions out of D0870 into the Compat unit. D0870 retains bridge-close composition and synchronized retirement/reuse. |
| D0456 | `integration/ntvdm64-386/interrupt-observer.asm` | Authored guest IRQ and keyboard redirection witness | Keep in the interrupt fixture build. |
| D0457 | `integration/ntvdm64-386/io-operation-observer.c` | Opt-in VM I/O and input record trace with the real dispatch body | Keep as a manual diagnostic input, with no default case. |
| D0458 | `integration/ntvdm64-386/keyboard-handoff-observer.c` | Opt-in trace of original keyboard history and output status | Keep as a manual diagnostic input, with no default case. |
| D0459 | `integration/ntvdm64-386/mouse-coordinate-observer.c` | Trace of actual mouse coordinate owner and mode transitions | Keep the manual wrapper. It consumes the projection generated by D0775 and does not duplicate that standalone unit's assertions. |
| D0460 | `integration/ntvdm64-386/mouse-input-observer.c` | Traces the selected host input loop after the original read | Keep the manual wrapper and its existing D0453 logging callback. |
| D0461 | `integration/ntvdm64-386/mouse-mode-observer.c` | Before/after trace of original video-to-mouse notification | Keep the manual wrapper and its existing D0453 logging callback. |
| D0462 | `integration/ntvdm64-386/mouse-vmd-callout.asm` | Manual guest VMD callback diagnostic | Keep as an opt-in guest fixture. |
| D0463 | `integration/ntvdm64-386/native-input-observer.c` | Native Console read and NTVWM input write trace | Keep the manual wrapper for observing native action order. |
| D0464 | `integration/ntvdm64-386/ordered-command.c` | Host command payload with marker-based release | Keep the integration payload built by the private-drives command builder. |
| D0465 | `integration/ntvdm64-386/README.md` | Diagnostic build and guest witness instructions | Keep next to the opt-in sources. |
| D0466 | `integration/ntvdm64-386/retire-vm.asm` | Separate test-only VxD used by the private-drives retirement builder | Keep for real retirement and stale wake validation. |
| D0467 | `integration/ntvdm64-386/sas-selector-observer.c` | Traces actual font write selectors across nested original execution | Keep with D0474 as manual paired instrumentation. |
| D0468 | `integration/ntvdm64-386/scanline-control.asm` | Manual guest control for display-grid diagnostics | Keep as an opt-in guest fixture. |
| D0469 | `integration/ntvdm64-386/verify-win31-editors.mjs` | Runs the shared controller against real Win3.1 editors | Keep as a guest integration entry. |
| D0470 | `integration/ntvdm64-386/verify-win31-identity.mjs` | Real Win3.1 identity runner and direct consumer of the shared probe builder | Keep its guest-specific setup and lifecycle checks. |
| D0471 | `integration/ntvdm64-386/verify-win31-identity-receipts.mjs` | Win3.1 case-specific assertions over preserved guest evidence | Keep together with the shared binary decoders in D0475. |
| D0472 | `integration/ntvdm64-386/verify-win95-editors.mjs` | Real Win95 editor and host input/fullscreen checks | Keep as a guest integration entry. The Win3.1 path also reuses its fullscreen helper. |
| D0473 | `integration/ntvdm64-386/verify-win95-identity.mjs` | Real Win95 identity runner; probe build used an extra Node child for the same builder | Call the shared builder directly for DOS, reuse and controller binaries. Keep its native build receipts and the Win95-specific verification. |
| D0474 | `integration/ntvdm64-386/video-geometry-observer.c` | Original video font-bank store trace | Keep with D0467 as manual paired instrumentation. |
| D0475 | `integration/ntvdm64-386/vm-identity-receipts.mjs` | Shared VM identity and reuse receipt decoder | Keep one shared decoder with separate guest-specific assertions at the callers. |
| D0476 | `integration/ntvdm64-386/win31-identity.asm` | Authored guest identity controller for the probe builder | Keep the assembly shared by both identity runners. |
| D0477 | `integration/ntvdm64-386/win31-lifecycle-watch.mjs` | Real host lifecycle events for Win3.1 identity checks | Keep with the identity runner, which controls interruption and retires only its pinned processes. |
| D0478 | `integration/private-drives/build-device-map-query.cmd` | Builds native device-map comparison and missing-map controls | Keep its current entry for D0498, which queries the actual host device table. |
| D0479 | `integration/private-drives/build-fat-addon.cmd` | Builds FAT test VDD plus four real guest payloads | Keep the Full integration builder. |
| D0480 | `integration/private-drives/build-guest.cmd` | Builds DOS drive operations, Win31 map witness and a native exit control | Keep the DOS runner's build entry and its shared guest inputs. |
| D0481 | `integration/private-drives/build-guest-concurrency.cmd` | Builds two-context concurrent path/file check and a negative control | Replaced by the shared Compat unit build. D0506 keeps the negative control as an explicit option on the same executable. |
| D0482 | `integration/private-drives/build-guest-paths.cmd` | Builds cross-seam guest path, OEM, NT path and backing-file checks | Retain for D0507's host comparison after extracting the bounded assertions into CTest. |
| D0483 | `integration/private-drives/build-native-launch.cmd` | Host runner binary and three DOS native-launch profiles | Keep the native launch integration builder. |
| D0484 | `integration/private-drives/build-native-pair.cmd` | x86 host executable for a two-session guest witness | Keep with the VM pair runner. |
| D0485 | `integration/private-drives/build-nested-map.cmd` | Assembles the nested DOS mapped-file witness | Keep for the documented nested guest route. |
| D0486 | `integration/private-drives/build-niddb-drives.cmd` | Combines product BIOS NIDDB object and Compat context/files | Keep the manual composition entry, which uses the real product object. |
| D0487 | `integration/private-drives/build-niddb-selector.cmd` | Composes NTVDM selector, Compat state and product BIOS object | Keep for D0520's combined native fixture. The focused selector unit builds through CTest. |
| D0488 | `integration/private-drives/build-ordered-command.cmd` | Builds native order and termination payload D0464 | Keep the documented guest lifecycle fixture entry. |
| D0489 | `integration/private-drives/build-path-boundary.cmd` | Builds the alternate native process/WinMM path witness | Keep as an explicit integration fixture choice. |
| D0490 | `integration/private-drives/build-retire.cmd` | Builds the native hold process and the linked retirement VxD | Keep for live guest retirement, using the test-only VxD. |
| D0491 | `integration/private-drives/build-search-core.cmd` | Builds bounded Compat explicit search checks from legacy integration location | Retire the CMD. D0540's source now builds and runs as a Compat unit with a generated host witness. |
| D0492 | `integration/private-drives/build-search-gap.cmd` | Builds the bounded Compat search binding regression | Retire the CMD. Use the Compat CTest entry with shared compiled sources and a fresh owned directory. |
| D0493 | `integration/private-drives/build-search-native.cmd` | Builds installed-host SearchPathW reference executable | Keep the manual host reference, separate from the Compat unit assertions. |
| D0494 | `integration/private-drives/build-setup-stage2.cmd` | Builds real Win95 setup/boot probes and frontend control | Keep as the setup-stage guest fixture builder. |
| D0495 | `integration/private-drives/build-snapshot.cmd` | Builds the read-only worker snapshot observer | Keep its documented diagnostic path, keyed to a matching worker link map. |
| D0496 | `integration/private-drives/copy-win31-package.cmd` | Copies a test runtime into an absent destination | Keep the shared copy primitive used by the Win95 runner. |
| D0497 | `integration/private-drives/create-win31-profile.cmd` | Changes paging and writes a PIF in the test installation | Keep as guest setup, whose outputs are used by private-drive Win31 profiles. |
| D0498 | `integration/private-drives/device-map-query.c` | Compares the real Windows process device table and free drive letters to the Compat mapping | Keep the native boundary fixture. Its host-table baseline and unused-letter assumptions are part of that evidence. |
| D0499 | `integration/private-drives/disable-setup-vxds.mjs` | Normalizes a copied Win95 setup input for selected profiles | Keep the setup helper and the independent harness test at `test/integration/setup/verify-disabled-vxd.mjs`. |
| D0500 | `integration/private-drives/dos-version.asm` | Asks real guest DOS for version and writes a receipt | Keep the authored DOSVER fixture in the addon test build. |
| D0501 | `integration/private-drives/dos-version-exec.asm` | Runs a child through guest DOS EXEC for version propagation | Keep the DOSEXEC fixture. It adds a parent/child boundary distinct from D0500. |
| D0502 | `integration/private-drives/drive_paths.asm` | Drives real DOS file, mount, LFN and SUBST scenarios | Keep the common assembly input shared by the DRVTEST profiles. |
| D0503 | `integration/private-drives/drive_win31.asm` | Win16 file operations across the mapped private drive | Keep the W31MAP payload used in the real guest. |
| D0504 | `integration/private-drives/enable-instance.cmd` | Configures the VM-only driver profile on an owned Win3.1 copy | Keep the guest setup call used by the private-drive Win3.1 runner. |
| D0505 | `integration/private-drives/fat-addon.md` | Records prerequisites and run commands for FAT guest coverage | Keep beside its referenced D0479 build. |
| D0506 | `integration/private-drives/guest-path-concurrency.c` | Tests atomic paired resolution and independent current directories under concurrent changes | Move to Compat. All file mutations occur inside the owned root. Synchronize the first directory switch and run the positive case on x86 and x64. Preserve the intentionally split resolution as a manual sensitivity control. |
| D0507 | `integration/private-drives/guest-paths.c` | Mixes bounded Compat path/file assertions with real host device, image and volume comparisons | Extract nine assertion groups into four Compat profiles with fresh inputs. Keep the native host comparison and its manual build. |
| D0508 | `integration/private-drives/guest-tree-copy.cpp` | Copies an installation for a real Win95 setup-stage test | Retain the native helper as an input to D0535. |
| D0509 | `integration/private-drives/launch-directory.c` | Mapped launch preparation and optional native cwd controls | P90 moved the fixture to `test/compat/command/launch_directory_test.c` and registered six bounded profiles. The native child and COMSPEC controls remain opt-in. |
| D0510 | `integration/private-drives/lfn_file_actions.inc` | Actual DOS long-name file operations and per-action receipts | Keep shared by D0502's LFN assembly profiles. |
| D0511 | `integration/private-drives/multivol-dos.asm` | Real DOS multi-volume read and rejection witness | Keep the common input used by D0479 for its DOS, Windows launch and no-driver variants. |
| D0512 | `integration/private-drives/multivol-win.asm` | Win16 multi-volume witness using the shared controller | Keep the guest integration fixture for the FAT build and Win95 runtime. |
| D0513 | `integration/private-drives/multivol-win-actions.inc` | Win16 controller actions for file reads across mapped volumes | Keep as D0512 fixture input. |
| D0514 | `integration/private-drives/multivol-win-data.inc` | Expected volume and result marker fields for D0512 | Keep as fixture data with no independent execution. |
| D0515 | `integration/private-drives/native-launch.asm` | Real DOS EXEC path to a native process with mapped and host path controls | Keep the three D0483 guest control variants. |
| D0516 | `integration/private-drives/native-launch.c` | Real spawned process records working directory and exit status | Keep the native payload. Its receipt pairs with D0515. |
| D0517 | `integration/private-drives/native-pair.c` | Two real spawned processes record distinct readiness and finish ordering | Keep for the Win3.1 VM pair integration. |
| D0518 | `integration/private-drives/nested-map.asm` | Real nested guest command opens and writes mapped files | Keep the NESTCHK payload built by D0485. |
| D0519 | `integration/private-drives/niddb-drive-context.c` | Original BIOS instance slot callbacks plus real Compat mapping and readback | Keep the explicit composition and omitted-swap control. The standalone original-object contract covers the inner allocation/retirement behavior. |
| D0520 | `integration/private-drives/niddb-selector.c` | Production selector plus actual BIOS NIDDB object and real mapped search/readback | Keep the optional combined fixture. Register the selector's own admission, provider publication, thread ownership, clone error and shutdown assertions under NTVDM with controlled inner dependencies. |
| D0521 | `integration/private-drives/observe-private-dos.mjs` | Shared private-runtime staging and native observer wrapper | Keep the shared DOS version and multi-volume setup and observer receipt path. |
| D0522 | `integration/private-drives/oem-boundary.c` | Cross-seam native composition with production OEM object, mapping and real backing files | Keep the explicit OEM boundary target. Its actual translated file operation and readback evidence are separate from bounded Compat path API tests. |
| D0523 | `integration/private-drives/open-error-probe.asm` | Unreferenced manual DOS probe for open errors; writes an AX/FLAGS report without judging it | Remove the undelivered probe. No maintained source builds it or consumes its receipt. Original Git blob: `d44e5423c9d5f4beb68722e884ae3fd4725734ce`. |
| D0524 | `integration/private-drives/path-boundary-probe.c` | Alternative native path and MIDI reference experiment | Retain its documented native reference entry outside the product unit count. |
| D0525 | `integration/private-drives/prepare-cancel.cmd` | Copies an authored DOS scenario only into an owned test stage and checks its bytes | Keep the cancellation setup call used by the DOS runner. |
| D0526 | `integration/private-drives/prepare-search-pif.cmd` | Places a guest program only on its mapped search path and creates its PIF | Keep the explicit preparation for real guest search verification. |
| D0527 | `integration/private-drives/prepare-vm-pair.cmd` | Assembles and copies each guest role and prepares the selected DOS/VM profile | Keep the shared setup for real Win3.1 pair scenarios. |
| D0528 | `integration/private-drives/raw-disk-boundary.c` | Calls original fixed/floppy paths with counted in-process I/O substitutes | Move to the MVDM host component and register its x86 unit. Move direct alias and invalid-index policy assertions to the Compat provider suite. |
| D0529 | `integration/private-drives/README.md` | Procedures for the private-drive guests and optional host comparisons | Retain with current unit and integration entry notes. |
| D0530 | `integration/private-drives/retire-hold.c` | Native child publishes readiness while the guest retirement test controls its lifetime | Keep with D0490 and the actual retirement scenario. |
| D0531 | `integration/private-drives/retire-vm.lnk` | Link description for test-only retirement VxD | Keep as D0490's linker input; it has no standalone result. |
| D0532 | `integration/private-drives/run-dos.mjs` | Shared live DOS runner for path resolution, cancellation, native launch and mapped file variants | Keep the actual runtime assertions and owned-process cleanup together. |
| D0533 | `integration/private-drives/run-dos-version.mjs` | Runs the actual DOS version and EXEC probes with the selected driver | Keep with shared staging and observer helper D0521. |
| D0534 | `integration/private-drives/run-multivol.mjs` | Runs actual guest media and FAT mapped/unmapped controls | Keep with shared staging and observer helper D0521. |
| D0535 | `integration/private-drives/run-setup-stage2.mjs` | Runs the actual Win95 setup media through a disposable copy and records guest results | Keep the setup-specific runner and existing shared process/package helpers. |
| D0536 | `integration/private-drives/run-win31.mjs` | Win3.1 private-drive desktop and distinct multi-VM profiles | Keep with the common prepared Windows desktop runner. |
| D0537 | `integration/private-drives/run-win95.mjs` | Win95 mapped-file desktop probe and no-mapping control | Keep with the same prepared Windows desktop runner. |
| D0538 | `integration/private-drives/run-worker-pair.mjs` | Concurrent independently owned host workers and lifecycle receipts | Keep the native composition because the outcome depends on real process identity and retirement. |
| D0539 | `integration/private-drives/search-binding-gap.c` | Compat mapped and unbound search regression | Completed in P89 as `test/compat/guest_search_binding_test.c`, registered on x86 and x64. |
| D0540 | `integration/private-drives/search-core.c` | Compat explicit search list and path resolution | Completed in P89 as `test/compat/guest_search_core_test.c`, registered on x86 and x64. |
| D0541 | `integration/private-drives/search-native.c` | Native Windows SearchPath comparison without product code | Keep the documented manual host reference, outside the unit suite. |
| D0542 | `integration/private-drives/setup-boot.asm` | Real guest DOS transition into setup/boot, with distinct initialization build variants | Keep in the setup stage-2 builder. |
| D0543 | `integration/private-drives/setup-desktop.asm` | Win16 desktop startup witness for actual setup and relaunch | Keep in the setup stage-2 builder. |
| D0544 | `integration/private-drives/setup-desktop-hold.inc` | Extends the Win16 witness long enough for external desktop verification | Keep as D0543's assembly input. |
| D0545 | `integration/private-drives/setup-observer.asm` | Historical manual in-guest setup comparison with sourced evidence | Keep its documented manual use; no default unit registration. |
| D0546 | `integration/private-drives/subst_actions.inc` | Actual guest DOS private alias creation/readback/removal witness | Keep in the common private-drive DOS assembly build. |
| D0547 | `integration/private-drives/system-transfer-observer.asm` | Standalone historical SYS observer, unreferenced by maintained builds or receipt readers | Remove from the live tree. Original Git blob: `53b38ec20da0a8e6970abf4e0da0bbe3fedc7f52`. |
| D0548 | `integration/private-drives/verify-mouse-click-order.mjs` | Real Win95 Calculator input order and button state under a private desktop | Keep the integration runner outside the unit count. |
| D0549 | `integration/private-drives/verify-win95-setup-stage.mjs` | Validates retained Setup receipts without launching a guest | Move to observation. Verify both profile branches and the desktop-readiness rejection with synthetic receipts. |
| D0550 | `integration/private-drives/version-wrapper-control.asm` | Authored DOS initializer control used by the setup stage-2 builder | Keep for real guest version and state restoration evidence. |
| D0551 | `integration/private-drives/vm_pair.asm` | Per-role path and alias operations in actual guest VMs | Keep the shared pair fixture input used by D0527. |
| D0552 | `integration/private-drives/vm_parent.asm` | Parent EXEC wrapper for per-VM nested program profiles | Keep as D0527's optional parent fixture. |
| D0553 | `integration/private-drives/win31_actions.inc` | Guest Win16 private-drive file action sequence | Keep the included action table referenced by D0503. |
| D0554 | `integration/private-drives/win31_data.inc` | Inputs and completion marker data for D0503 | Keep with the action table. |
| D0555 | `integration/private-drives/win95-setup-fixture.mjs` | Short isolated scratch stage and CMD calls used exclusively by build/setup tests | Move into `test/tools/build` and update all four consumers. |
| D0556 | `integration/private-drives/worker_exit.c` | Native watcher matches image path and records actual worker exit | Keep the fixture linked by the DOS builder and used in the live runner. |
| D0557 | `integration/win95-sound/.gitattributes` | Preserves exact audio media bytes and still listed three removed research sources | Retain only the active WAV attributes. |
| D0558 | `integration/win95-sound/inputs.json` | Historical source and package hash receipt | Keep the historical record alongside the documented current media. |
| D0559 | `integration/win95-sound/README.md` | Separates the historical recording from the current WAV/MIDI integrations | Keep as the media provenance and scope description. |
| D0560 | `integration/win95-sound/TADA.WAV` | Actual shared guest audio fixture | Keep the hash-verified synthetic media used by the live audio runner. |
| D0561 | `integration/wow-host/wow_fill_window_fixture.c` | Real HWND color callback, mapped GDI pixels and callback destruction | Keep the native-controls integration fixture. |
| D0562 | `integration/wow-host/wow_glyph_outline_rotation_fixture.c` | Real selected GDI font outlines and rotated output compared to native GDI | Keep the native glyph comparison with its font provider. |
| D0563 | `integration/wow-host/wow_input_lifetime_fixture.c` | Production membership composed with real queue and input lifetime | Keep the native case. Its live queue behavior is distinct from bounded membership policy. |
| D0564 | `integration/wow-host/wow_input_queue_witness.h` | Common native event and queue observation for D0563 and D0567 | Keep as shared fixture input. |
| D0565 | `integration/wow-host/wow_metafile_host_fixture.c` | Real Windows GDI metafile round trip and record enumeration | Keep the native GDI case that owns its output file. |
| D0566 | `integration/wow-host/wow_native_input_focus_fixture.c` | Real native focus, activation and input ordering | Keep the native focus profile. |
| D0567 | `integration/wow-host/wow_native_input_group_fixture.c` | Real input queue attachment and membership across threads | Keep the separate group profile using D0564. |
| D0568 | `integration/wow-performance/build.cmd` | Builds the accepted real-window timing replay probe | Keep the explicit opt-in performance build. |
| D0569 | `integration/wow-performance/provenance.json` | Binds the timing replay inputs to the accepted source and headers | Keep the evidence record. |
| D0570 | `integration/wow-performance/README.md` | Describes timing replay flows and UI verification | Keep alongside the optional runner. |
| D0571 | `integration/wow-performance/timeline-probe.c` | Native timeline and application window probe for three real-app flows | Keep with its pinned profile and desktop dependency. |
| D0572 | `integration/wow-performance/verify.mjs` | Stages an isolated product runtime and runs the optional timing replay | Keep as a real-app performance runner outside the unit count. |
| D0573 | `integration/wow-performance/visual-observer.h` | Frame and paint evidence for the performance probe | Keep as D0571's source input. |
| D0574 | `integration/wow-performance/profile/research-profile.h` | Runtime and test scenario profile for the preserved replay | Keep as the optional replay input. |
| D0575 | `lib-nxvm/CMakeLists.txt` | Registers component unit binaries and separately labeled desktop fixtures | Give the four fatal stop/join modes independent CTest entries alongside the original normal case. Keep one binary and the same assertions. |
| D0576 | `lib-nxvm/lib/base/base_text_smoke.c` | Bounded text conversion and buffer assertions | Keep the existing base text unit. |
| D0577 | `lib-nxvm/lib/base/clock_smoke.c` | Public clock arguments and monotonic/frequency agreement | Keep independently of mocked clock error paths. |
| D0578 | `lib-nxvm/lib/base/process_directory_smoke.c` | Actual process-directory entry plus controlled POSIX and Win32 pathname variants | Keep the existing cross-platform spelling, buffer and failure cases. |
| D0579 | `lib-nxvm/lib/base/linux/clock_failure_smoke.c` | Linux clock provider failure semantics | Keep for the upstream Linux platform; outside the Windows test selection. |
| D0580 | `lib-nxvm/lib/base/linux/keyboard_decode_smoke.c` | Linux key and input-record decoding | Keep the platform-specific source outside the Windows selection. |
| D0581 | `lib-nxvm/lib/base/linux/sync_fakes.h` | Controlled Linux synchronization API responses | Keep as D0582 fixture input. |
| D0582 | `lib-nxvm/lib/base/linux/sync_smoke.c` | Linux wait, synchronization and provider failures | Keep the platform-specific source outside the Windows selection. |
| D0583 | `lib-nxvm/lib/base/win32/clock_failure_smoke.c` | Controlled Windows clock failures leave outputs intact | Keep the distinct error-path unit alongside D0577. |
| D0584 | `lib-nxvm/lib/base/win32/keyboard_decode_smoke.c` | Map native Windows key records into base events | Keep the focused decoding unit. |
| D0585 | `lib-nxvm/lib/base/win32/keyboard_layout_smoke.c` | Layout and character planning for Win32 input | Keep separate from decoding physical key records. |
| D0586 | `lib-nxvm/lib/base/win32/sync_smoke.c` | Win32 gate, lock and wait contracts | Keep the platform-specific unit. |
| D0587 | `lib-nxvm/lib/fixtures/lifetime.cmake` | Verifies the exact child exit code and absence of unexpected cleanup | Simplify to check one fatal boundary per CTest invocation. |
| D0588 | `lib-nxvm/lib/fixtures/lifetime.h` | Records fatal termination and unexpected cleanup of the fixture | Keep the signature and exit hook used by all four modes. |
| D0589 | `lib-nxvm/lib/fixtures/window_frame.h` | Canonical frame fixture helper shared across unit and actual window tests | Retain after the duplicate copy was removed in P86. |
| D0590 | `lib-nxvm/lib/kvm-base/frame_exchange_smoke.c` | Frame publication, reader ownership, invalidation and concurrent redraw | Keep the core frame exchange assertions. |
| D0591 | `lib-nxvm/lib/kvm-base/hotkey_policy_smoke.c` | Matcher ordering, completed and incomplete chords and repeat routing | Keep distinct from logical keyboard lifetime and synthesized input. |
| D0592 | `lib-nxvm/lib/kvm-base/input_delivery_smoke.c` | Event routing through delivery and matching boundaries | Keep the focused delivery assertions. |
| D0593 | `lib-nxvm/lib/kvm-base/kvm_component_contract_smoke.c` | Component epoch, exchange notification and FIFO/stop contract | Keep the owning KVM base unit. |
| D0594 | `lib-nxvm/lib/kvm-base/kvm_frame_lock_smoke.c` | Independent thread acquires component control while a frame operation is blocked | Keep the lock-order unit with controlled synchronization. |
| D0595 | `lib-nxvm/lib/kvm-base/kvm_keyboard_lifetime_smoke.c` | Physical key identity, release and synthetic key lifetimes under a controlled layout | Keep alongside the matcher policy unit. |
| D0596 | `lib-nxvm/lib/kvm-base/kvm_mailbox_selection_smoke.c` | Selection-specific wake allocation, cleanup and error handling | Keep the bounded mailbox unit. |
| D0597 | `lib-nxvm/lib/kvm-base/text_cursor_smoke.c` | Cursor state validation and animation behavior | Keep the core cursor unit. |
| D0598 | `lib-nxvm/lib/kvm-window/geometry_smoke.c` | Core containment, fitting, and stable geometry | Keep the geometry unit separate from Win32 window management. |
| D0599 | `lib-nxvm/lib/kvm-window/kvm_frame_copy_smoke.c` | Window payload copy, retained readers and allocation-failure retry | Keep the owner fixture consolidated in P86. |
| D0600 | `lib-nxvm/lib/kvm-window/kvm_frame_damage_mouse_smoke.c` | Frame damage, rendering coverage and relative mouse motion | Keep the window-owned checks. D0590 owns the frame exchange mechanics. |
| D0601 | `lib-nxvm/lib/kvm-window/kvm_leaf_control_capacity_smoke.c` | Per-leaf control capacity and freeze delivery with synthetic leaf storage | Keep as a window unit without a desktop dependency. |
| D0602 | `lib-nxvm/lib/kvm-window/window_failure_output_smoke.c` | Window failure handling and stable output state | Keep the bounded unit with the other window contracts. |
| D0603 | `lib-nxvm/lib/kvm-window/linux/component_smoke.c` | Linux-specific KVM component check | Keep on its upstream platform, outside the Windows registration. |
| D0604 | `lib-nxvm/lib/kvm-window/win32/kvm_input_admission_smoke.c` | Win32 leaf uses controlled messages and timers to exercise input admission | Keep the focused unit. D0605 covers the related lifetime path. |
| D0605 | `lib-nxvm/lib/kvm-window/win32/kvm_window_capture_contract_smoke.c` | Capture and retirement under controlled native providers | Keep one binary. Normal and four fatal outcomes were given separate entries in P95. |
| D0606 | `lib-nxvm/lib/kvm-window/win32/modifier_state_smoke.c` | Win32 modifier decoding with fake key state | Keep the bounded leaf test. |
| D0607 | `lib-nxvm/lib/kvm-window/win32/window_keyboard_lifetime_smoke.c` | Window message adapter keyboard lifetime using a controlled layout | Keep distinct from base matcher policy and live focus tests. |
| D0608 | `lib-nxvm/lib/types/types_contract_smoke.c` | Shared lib-nxvm type and ABI contracts | Keep the current unit registration. |
| D0609 | `lib-win32/CMakeLists.txt` | Component CTest targets and separate cross-architecture matrix prerequisites | Register the file-identity and pipe fixtures on x86/x64. The worker no longer owns separate test link recipes. |
| D0610 | `lib-win32/README.md` | Describes component contracts and the independent width matrix | Record file identity and pipe coverage and keep the matrix invocation. |
| D0611 | `lib-win32/verify-matrix.mjs` | Explicit binary-width matrix across two separately built trees | Keep distinct from architecture-local CTest runs. The same-width controls are part of standalone comparison. |
| D0612 | `lib-win32/crt-compat/crt_compat_test.c` | Runtime formatting/scanning witness shared by standalone and production-object link checks | Keep one shared source with its existing CRT ABI verifier. |
| D0613 | `lib-win32/crt-compat/verify-crt-compat.mjs` | Audits actual link ownership and rejects missing or duplicate CRT symbols | Keep the specialized link-graph check. |
| D0614 | `lib-win32/file/identity_test.c` | Distinguishes files and aliases with owned hard-link inputs | Register both architectures in component CTest and use its build directory for inputs. Retire the separate worker link recipe. |
| D0615 | `lib-win32/handle/handle.c` | Handle duplication, inheritance and ownership | Keep its existing two-architecture CTest case. Remove the unused duplicate worker test target. |
| D0616 | `lib-win32/pipe/pipe_pair_test.c` | Owned same-process pipe creation and byte transfer | Register under lib-win32 on x86 and x64; retire the separate worker link recipe. |
| D0617 | `lib-win32/pipe/pipe_transfer_test.c` | Controlled partial I/O, completion priority, peer loss and cancellation drain | Register under lib-win32 on x86 and x64; retire the separate worker link recipe. |
| D0618 | `lib-win32/process-hook/cross_helper.c` | Controlled child startup result for the width matrix | Keep the dependent matrix helper binary. |
| D0619 | `lib-win32/process-hook/cross_helper.def` | Export definitions for D0618 | Keep as its linker input. |
| D0620 | `lib-win32/process-hook/cross_payload.c` | Architecture pairing and rejection in owned fixture processes | Keep the matrix payload outside local CTest. |
| D0621 | `lib-win32/process-hook/late_batch.c` | Batch lifecycle and cleanup | Keep the existing portable CTest registration. |
| D0622 | `lib-win32/process-hook/late_guard_race.c` | Bounded ownership and concurrent cleanup | Keep the component race test and its separate provider inputs. |
| D0623 | `lib-win32/process-hook/link.c` | Library linkage and provider surface | Keep the standalone CTest entry. |
| D0624 | `lib-win32/process-hook/payload.c` | Repeated install and cleanup in an owned fixture process | Keep the existing local lifecycle test. |
| D0625 | `lib-win32/process-hook/payload_direct.c` | Local cleanup/retry check and input to the explicit width matrix | Keep the shared binary and both entry modes. |
| D0626 | `lib-win32/process-hook/payload_test.c` | Bounded outcome validation with a controlled fixture | Keep the current CTest registration. |
| D0627 | `lib-win32/process-hook/propagate.c` | Owned process-family lifecycle and refusal checks | Keep the existing portable CTest registration. |
| D0628 | `lib-win32/process-hook/unwind.c` | Rollback and resource ownership | Keep the existing portable CTest registration. |
| D0629 | `lib-win32/process-hook/upstream-sha256.txt` | Pinned source hashes | Keep as source-identity input, outside runtime unit counts. |
| D0630 | `lib-win32/process-hook/verify-upstream.mjs` | Compares the pinned source with its imported counterpart | Keep the source-identity verifier separate from behavior tests. |
| D0631 | `lib-win32/process-hook/portable/CMakeLists.txt` | Common standalone and parent-consumed component fixture build | Keep the existing shared build entry. |
| D0632 | `lib-win32/process-hook/portable/README.md` | Describes toolchain and standalone test invocation | Keep with the portable build. |
| D0633 | `lib-win32/process-image/access.c` | Access status and validation against self/owned process handles | Keep the component contract. |
| D0634 | `lib-win32/process-image/image.c` | Machine input parsing and file/provider outcomes | Keep the architecture-local unit. |
| D0635 | `lib-win32/process-image/image_machine_test.c` | Two actual binary-width inputs and owned process checks | Keep the matrix's explicit two-tree runner. |
| D0636 | `lib-win32/process-launch/attributes.c` | Process attribute initialization and failure cleanup | P96 retired the duplicate worker target. Keep the component CTest registration. |
| D0637 | `lib-win32/process-launch/command_line.c` | Bounded command line composition and preservation of raw argument tails | Keep the component unit. |
| D0638 | `lib-win32/process-launch/process.c` | Owned suspended child, resume, exit and launch failure | Keep the existing component CTest. Retire the worker-only duplicate recipe. |
| D0639 | `lib-win32/process-observation/console_members_test.c` | Controlled snapshot resizing, retry limits and allocation cleanup | Register on x86/x64 in lib-win32 and retire the worker recipe. |
| D0640 | `lib-win32/process-observation/observation_failure_test.c` | Controlled native failure outputs and wait cleanup | Register in the component CTest on x86/x64. |
| D0641 | `lib-win32/process-observation/observation_test.c` | Actual own-process identity, child ancestry and wait callback retirement | Register in the component CTest on x86/x64. Retain its owned native process boundary. |
| D0642 | `lib-win32/rpc/local_binding_test.c` | Controlled local binding construction and resource release | Register on x86/x64 in lib-win32. Keep actual broker connectivity in integration. |
| D0643 | `lib-win32/rpc/peer_test.c` | Controlled peer validation, exit and identity mismatch | Register on x86/x64 in the provider component. |
| D0644 | `lib-win32/thread/thread_test.c` | Real owned thread entry acceptance, rejection and cleanup | Register the production SEH wrapper under MSVC x86/x64 and retire the legacy worker recipe. |
| D0645 | `mvdm/oemuni/oemuni_config_path_fixture.c` | Compat PIF path conversion with installed ANSI and OEM codecs | Move to Compat. Preserve the explicit native-codepage comparison entry. |
| D0646 | `mvdm/oemuni/oemuni_dbcs_fixture.c` | OEM size and byte semantics with controlled CP932 and real mapped lookup | Move to MVDM host OEM and register its x86 fixture. |
| D0647 | `mvdm/oemuni/oemuni_expand_failure_fixture.c` | OEM expansion and environment conversion failure and cleanup | Move to MVDM host OEM and register its x86 fixture. |
| D0648 | `mvdm/oemuni/oemuni_failure_fixture.c` | Actual installed codepages and native environment file-name results | Move to MVDM host OEM. Keep its explicit host-codepage comparison entry. |
| D0649 | `mvdm/oemuni/oemuni_family_fixture.c` | Native OEM host API family with an explicit CP437 requirement | Move to MVDM host OEM. Keep the opt-in native comparison separate from the bounded profiles. |
| D0650 | `mvdm/oemuni/oemuni_font_fixture.c` | Original OEM font wrapper and controlled conversion, reuse and failure | Move to MVDM host OEM and register its x86 fixture. |
| D0651 | `mvdm/oemuni/oemuni_font_retry_fixture.c` | DEM retry, UI/error outcomes, and font retirement with fake providers | Move to the MVDM host DEM owner and register its x86 fixture. |
| D0652 | `mvdm/oemuni/oemuni_media_fixture.c` | DEM media OEM bytes, padding and guard preservation | Move to MVDM host DEM and register the current-source x86 run. Keep the separate historical comparison runner. |
| D0653 | `mvdm/oemuni/oemuni_pif_caller_fixture.c` | Original COMMAND PIF caller with runtime short-path/codepage prerequisites | Move to the MVDM host COMMAND owner. Keep available as an explicit host comparison. |
| D0654 | `mvdm/oemuni/oemuni_pif_fault_fixture.c` | PIF I/O fault and resource cleanup using controlled providers | Move to the MVDM host PIF owner and register x86. |
| D0655 | `mvdm/oemuni/oemuni_pif_parser_fixture.c` | PIF parser and malformed inputs using caller-owned files | Move to the MVDM host PIF owner and register x86 with owned TEMP/TMP. |
| D0656 | `mvdm/oemuni/oemuni_pif_root_fixture.c` | Cross-component PIF and real NTVDM session root integration | Move to integration fixtures. Preserve the actual session composition test. |
| D0657 | `mvdm/oemuni/verify-media-owner.mjs` | Compares retained original snapshot with current DEM media projection | Move to observation and update its build and fixture hash reference. |
| D0658 | `mvdm/suballoc/suballoc_lifecycle_fixture.c` | Original allocator reuse, movement, exhaustion and commit failure | Move to the MVDM host allocator owner and register the supported x86 lifecycle. Keep the known-limitations audit mode explicit. |
| D0659 | `ccpu_bios_access_test.c` | Worker-backed BIOS access | Move to CCPU integration. |
| D0660 | `ccpu_bios_width_test.c` | Bounded fallback and mapped BIOS reads at two widths | Move to the CCPU owner and register both architecture builds. |
| D0661 | `ccpu_bit_fault_fixture.c` | Bit operations with worker-backed fault delivery | Move to CCPU integration. |
| D0662 | `ccpu_bit_memory_oracle.c` | Native CPU comparison | Move to observation. |
| D0663 | `ccpu_bounded_execution_fixture.c` | Bounded execution through the worker | Move to CCPU integration. |
| D0664 | `ccpu_bounded_execution_fixture_seams.c` | Test adapters specific to bounded execution | Keep beside the fixture in CCPU integration. |
| D0665 | `ccpu_far_exception_fixture.c` | Far exception execution in the worker | Move to CCPU integration. |
| D0666 | `ccpu_fist64_test.c` | FIST64 execution in the worker | Move to CCPU integration. |
| D0667 | `ccpu_halt_reset_test.c` | Worker halt and reset | Move to CCPU integration. |
| D0668 | `ccpu_host_fixture_seams.c` | Shared worker stand-ins for host-linked fixtures | Move to test support. |
| D0669 | `ccpu_monitor_boundary_fixture.c` | Worker-linked CPU and DPMI boundary cases | Move to CCPU integration and retain its existing case selection. |
| D0670 | `ccpu_port_privilege_fixture.c` | Port privilege checks using host fixtures | Move to CCPU integration. |
| D0671 | `ccpu_stack_transition_test.c` | Stack transitions in the worker | Move to CCPU integration. |
| D0672 | `ccpu_thread_lifecycle_test.c` | CPU thread and worker lifecycle | Move to CCPU integration. |
| D0673 | `ccpu_throughput_fixture.c` | Worker-backed CPU throughput | Move beside the worker-linked fixtures and keep opt-in. |
| D0674 | `ccpu_x87_page_fixture.c` | x87 page behavior using worker mappings | Move to CCPU integration. |
| D0675 | `ccpu_x87_span_fixture.c` | x87 access spans using worker mappings | Move to CCPU integration. |
| D0676 | `command_initialization_fixture.c` | Original COMMAND globals and initialization | Move to the COMMAND owner and select its bounded x86 check by default. |
| D0677 | `cvidc_sas_fixture.c` | SAS adapter for video fixtures reaching the worker session | Move to test support. |
| D0678 | `cvidc_vector_binding_fixture.c` | Full worker video-vector and SAS wiring | Move to CCPU integration. |
| D0679 | `debugger_event_transport_test.c` | Windows debug events across a child process | Move to debugger integration. |
| D0680 | `debugger_module_event_test.c` | Module event delivery to an external Windows debugger | Move to debugger integration. |
| D0681 | `debugger_worker_module_observer.c` | Observes a launcher and worker through native debug events | Move to observation. |
| D0682 | `dem_directory_reset_test.c` | Real filesystem and DEM handle retirement | Move to integration and preserve the current profile. |
| D0683 | `gfi_object_contract_fixture.c` | Selected floppy provider and table contract | Move to the disks owner and select the x86 positive case by default. |
| D0684 | `heartbeat_stop_interleaving.c` | Historical reproduction that succeeds when a broken wait is observed | Retire the source projection and its build-only dependency. Keep the prior investigation evidence. |
| D0685 | `ios_object_contract_fixture.c` | Selected port dispatch and transfer-width contract | Move to the SoftPC support owner and select the x86 positive case by default. |
| D0686 | `keyboard_controller_pic_test.c` | Keyboard and PIC timing through worker session state | Move to CCPU integration. |
| D0687 | `keycode_object_contract_fixture.c` | Key event translation and guarded storage | Move to the SoftPC host owner and select the x86 positive case by default. |
| D0688 | `native_int_prefix_control.c` | Native x86 Windows exception comparison | Move to observation and preserve the CPU comparison runner. |
| D0689 | `niddb_object_contract_fixture.c` | VM instance reuse and cleanup, distinct from allocation-failure retry | Move to the BIOS owner and select the positive reuse case by default. |
| D0690 | `nls_object_contract_fixture.c` | Resource lookup and output-capacity boundaries | Move to the SoftPC host owner and select the x86 positive case by default. |
| D0691 | `nt_com_mock_fixture.c` | Original serial open, read, write and close through test providers | Move to the SoftPC host owner and register under serial provider units. |
| D0692 | `ntvdm_export_live_vdd.c` | Export probe loaded by the actual worker | Move to VDD integration. |
| D0693 | `oem_command_uppercase_test.c` | CRT OEM uppercase control without product code | Move to observation. |
| D0694 | `original_external_memory_test.c` | Original memory provider with the worker link graph | Move to CCPU integration. |
| D0695 | `pic_reset_eoi_test.c` | PIC reset, interrupt and end-of-interrupt with worker bindings | Move to CCPU integration. |
| D0696 | `qevnt_object_contract_fixture.c` | Original event queue and lock behavior with a controlled clock | Move to the SoftPC system owner and select its x86 positive case. |
| D0697 | `redirector_remote_unavailable_test.c` | Compat RAP/browser return status and output preservation | Move to Compat, keep both argument forms and all provider checks once, and make native network enumeration an explicit integration mode. Reconcile the row from its original integration path. |
| D0698 | `s44_test_vdd.c` | Four test DLL profiles for real VDD loading and dispatch | Move to VDD integration and preserve the shared source. |
| D0699 | `s45_cmdkeyb_shadow_fixture.c` | COMMAND keyboard selection and package fallback with a private registry overlay | Move to COMMAND and select the bounded case with a copy of its executable in the output directory. |
| D0700 | `s45_serial_discovery_absent_fixture.c` | Unreferenced serial-discovery diagnostic with no product runner | Delete the diagnostic source. Keep the existing guest serial-discovery test. |
| D0701 | `serial_baud_test.c` | Baud forwarding, failure ordering and unchanged cached state at a projected provider seam | Move to the SoftPC host owner and register beside serial open/read/write/close. Enable release assertions and align the stale OpenNT cached-value assertion with XP's device-owned baud rate. |
| D0702 | `slave_bios_eoi_test.c` | BIOS slave and upstream PIC dispatch through actual worker bindings | Move to CCPU integration. |
| D0703 | `sound_dma_boundary.h` | Controlled test interfaces for the DSP build | Move with the audio integration fixture. |
| D0704 | `sound_dma_physical_fixture.c` | Real DSP and CCPU worker mappings | Move to audio integration. |
| D0705 | `sound_midi_fixture.c` | MIDI completion and routing with a local host stand-in | Move to SoftPC host and register the bounded case. |
| D0706 | `t282_s11_oem_support_fixture.c` | Original OEM directory and environment wrapper contracts | Move to OEM and register the bounded case. |
| D0707 | `t335_s3_callback_test_boundary.c` | Test argument/register boundary for actual WOW callbacks | Move with WOW callback integration. |
| D0708 | `t335_s3_original_callback_ccpu_fixture.c` | Actual CCPU and WOW callback entry, ordering and return | Move to WOW callback integration. |
| D0709 | `t335_s3_wcall16_unreachable_seams.c` | Adapter seams for the callback link profile | Move with WOW callback integration. |
| D0710 | `t461_registry_overlay_fixture.c` | Persistent overlay, actual child processes and concurrent writers | Move to integration. |
| D0711 | `umb_object_contract_fixture.c` | Original UMB descriptor ownership with controlled memory | Move to the SoftPC host owner and select its x86 positive case. |
| D0712 | `vdd_object_contract_fixture.c` | Original VDD provider callbacks and failure behavior with in-process stand-ins | Move to the SoftPC host owner and select its x86 positive case. |
| D0713 | `vdm_control_test.c` | Compat NtVdmControl ABI and immutable rejected requests | Move to Compat, remove the unreferenced duplicate x86 build, and select the existing x86/x64 fixture target. |
| D0714 | `verify-ccpu-bios-width.cjs` | Superseded standalone BIOS width verifier | Count the retirement already made in P99. The replacement runs in CTest on both architectures. |
| D0715 | `verify-modesw-guards.mjs` | Two build branches and two compiler rejection diagnostics | Move beside the DPMI32 tests and retain as a compiler contract. |
| D0716 | `verify-wow-edit-tabstop.mjs` | Standalone runner for 24 tab-stop and six word-break cases | Replace with the shared unit runner using the same current WOW object and case matrix. |
| D0717 | `wow_callback_abort_ccpu_fixture.c` | Callback abort with actual CCPU and worker session | Move to WOW callback integration. |
| D0718 | `wow_callback_abort_tls_fixture.c` | CCPU TLS used to inspect the integrated abort | Move alongside the abort fixture. |
| D0719 | `wow_dialog_page_faults.c` | Fault injection seam for the real WOW dialog lifecycle | Move with WOW class integration. |
| D0720 | `wow_dialog_real_lifecycle.h` | Shared real-dialog and ownership assertions | Move with the integration source that includes it. |
| D0721 | `wow_edit_tabstop_test.c` | Original WOW edit thunk, buffer and release outcomes | Move to the WOW32 source owner and register the complete matrix. |
| D0722 | `wow_embedding_root_test.c` | Real filesystem and overlay registry for embedding roots | Move to WOW class integration and label it as host integration. |
| D0723 | `wow_font_output_test.c` | Native font and GDI outputs | Move to WOW class integration and keep the existing selection. |
| D0724 | `wow_native_extension_provider.h` | Shared native extension test provider | Move to test support and update direct includes. |
| D0725 | `wow_page_domain_fixture.c` | Large cross-component WOW fixture using worker state and real window objects | Move to WOW class integration and preserve each build mode. |
| D0726 | `wow_page_domain_reclaim_fixture.c` | Page-domain reclaim combined with the worker provider graph | Move to WOW class integration. |
| D0727 | `wow_palette_host_short_test.c` | Historical native return-count comparison with no maintained producer | Retire the orphaned comparison. Maintain the current PALTEST guest coverage. |
| D0728 | `wow_palette_thunk_short_fixture.c` | Historical projected thunk with no maintained generated-body producer | Retire the orphaned projection. Maintain the current PALTEST guest coverage. |
| D0729 | `wow_terminal_schedule_witness.h` | Live worker/window witness for terminal schedule | Move with the integration source that includes it. |
| D0730 | `wow_thunk_provider.h` | Shared test provider for WOW thunk boundaries | Move to test support and update direct includes. |
| D0731 | `x87_layout_fixture.c` | Local x87 bit and structure layout | Move to the CCPU owner, explicitly enable assertions, and register its x86 check. |
| D0732 | `dos/verify-dem-source-contracts.mjs` | Static source and object-selection checks across DOS boundaries | Keep as a DOS build contract outside runtime unit counts. |
| D0733 | `dos/command/command_service_fixture.c` | Selected COMMAND dispatch table and rejection behavior | Keep in COMMAND and register the existing selected-object case. |
| D0734 | `dos/command/command_tail_fixture.c` | Bounded COMMAND tail formatting | Keep in COMMAND and register the five-condition fixture. |
| D0735 | `dos/command/t290_s3_cmdredir_fixture.c` | Original pipe and forwarding-thread shutdown | Move to integration and label the existing profile. |
| D0736 | `dos/command/temp_file_fixture.c` | Original temporary-file logic using an isolated test directory | Keep in COMMAND and register as a bounded local-filesystem unit. |
| D0737 | `dos/dem/dos_find_layout_test.c` | Original layout under actual x86 headers | Keep the fixture at the owner. P117 merges the additional x86 field checks from D1048. |
| D0738 | `dpmi/cpu40_descriptor_domain_fixture.c` | Descriptor domain operations under the complete worker graph | Move to CCPU integration. |
| D0739 | `dpmi32/dpmi_buffer_state_fixture.c` | Selected DOSX buffer allocation and reset | Keep the existing DPMI32 unit and default registration. |
| D0740 | `dpmi32/dpmi_swint_selected_fixture.c` | DPMI interrupt ownership and stack rollback | Keep the existing DPMI32 unit and default registration. |
| D0741 | `dpmi32/monitor_tib_layout_test.c` | Original monitor TIB offsets checked by the selected DPMI fixture | Record the supporting source separately without counting a duplicate executable. |
| D0742 | `dpmi32/pm_entry_contract_fixture.c` | Protected-mode entry and descriptor transition | Keep the existing DPMI32 unit and default registration. |
| D0743 | `S44-ENTRY-HOOK-NTVDM.REG` | VDD startup registration | Move beside VDD integration. |
| D0744 | `S44-MEMORY-NTVDM.REG` | VDD memory profile | Move beside VDD integration. |
| D0745 | `S44-TERMINATE-NTVDM.REG` | VDD shutdown registration | Move beside VDD integration. |
| D0746 | `S45-BOOTDRIVE-ABSENT-NTVDM.REG` | Missing boot-drive value | Move to shadow-reader integration. |
| D0747 | `S45-BOOTDRIVE-MALFORMED-NTVDM.REG` | Malformed boot-drive value | Move to shadow-reader integration. |
| D0748 | `S45-BOOTDRIVE-NTVDM.REG` | Valid boot-drive value | Move to shadow-reader integration. |
| D0749 | `S45-CPUENV-MALFORMED-NTVDM.REG` | Malformed CPU environment | Move to shadow-reader integration. |
| D0750 | `S45-CPUENV-NTVDM.REG` | Valid CPU environment | Move to shadow-reader integration. |
| D0751 | `S45-KEYBOARD-NTVDM.REG` | Keyboard selection profile | Move to shadow-reader integration and update the staging CMD. |
| D0752 | `S45-VDD-MULTILINE-NTVDM.REG` | Multiline VDD list | Move beside VDD integration. |
| D0753 | `S45-WOW-CONFIG-MALFORMED-NTVDM.REG` | Malformed WOW policy | Move to shadow-reader integration. |
| D0754 | `S45-WOW-CONFIG-NTVDM.REG` | Valid WOW policy | Move to shadow-reader integration. |
| D0755 | `tabstop-object-types.h` | Type declarations for the original edit object | Record the earlier P102 move beside the WOW32 unit. |
| D0756 | `tabstop-release-seams.c` | Bounded release provider for both edit invocations | Record the earlier P102 move beside the WOW32 unit. |
| D0757 | `wordbreak-object-fixture.c` | Six word-break cases | Record the earlier P102 move and shared registration. |
| D0758 | `niddb_no_retry_fixture.c` | Allocation failure without retry against the real BIOS object | Keep the existing owner and default unit. |
| D0759 | `ccpu_debug_match_test.c` | Original debugger match predicate | Keep the isolated CPU unit. |
| D0760 | `ccpu_event_consumers.c` | Current CPU event consumers with controlled delivery | Keep the existing CPU unit. |
| D0761 | `ccpu_leaf_declarations.c` | Compile-time CPU ABI and wrong-shape rejection | Keep the standalone build contract separate from executable units. |
| D0762 | `ccpu_neg64_test.c` | Arithmetic and guard boundaries | Keep the existing CPU unit. |
| D0763 | `ccpu_notification_fixture.c` | CPU scheduling and notification boundaries | Keep the existing CPU unit. |
| D0764 | `ccpu_tlb_test.c` | Bounded invalidation and page witnesses | Keep the existing CPU registration and backfill its inventory row. |
| D0765 | `guest_location_test.c` | CCPU location and range wrapper with inward context | Keep the existing CPU registration. |
| D0766 | `guest_memory_coordination_test.c` | Scoped CCPU memory coordination | Keep the existing CPU registration and backfill its inventory row. |
| D0767 | `original_mouse_coordinates_test.c` | Coordinate helpers from the original host mouse source | Move to its host owner and select it in the shared units. |
| D0768 | `original_mouse_display_mode_test.c` | INT33 entry and VDD mode transitions on controlled inputs | Select it in the shared units. |
| D0769 | `original_mouse_ega_restore_test.c` | EGA temporary geometry restoration | Select it in the shared units with assertions enabled. |
| D0770 | `original_mouse_restore_dispatch_test.c` | Saved ownership and restore dispatch | Select it as the shared case for restore and text cursor assertions. |
| D0771 | `original_mouse_text_cursor_test.c` | Software text cursor masks, position and restore | Exercise once through restore dispatch. Remove the separate build and invocation. |
| D0772 | `verify-mouse-display-mode.cjs` | Standalone original display-mode projection | Replace with the shared build and runner. |
| D0773 | `verify-mouse-ega-restore.cjs` | Standalone EGA body projection | Replace with the shared build and runner. |
| D0774 | `verify-mouse-restore-dispatch.cjs` | Standalone text cursor and restore dispatch projection | Replace with the shared build and runner. |
| D0775 | `verify-original-mouse-coordinates.cjs` | Unit producer and relative mouse integration diagnostic | Move the diagnostic to integration and replace its unit modes with the shared build. |
| D0776 | `blocked_video_tick_test.c` | CPU ticks remain live while the presentation provider is blocked | Keep the bounded host unit. |
| D0777 | `nt_sbfm_test.c` | Original FM callbacks without sound hardware | Link in the worker's own graph and select in the shared units. |
| D0778 | `planar_painter_object_fixture.c` | Device memory, dirty range and publication order | Keep the existing selected-object unit. |
| D0779 | `redirector_loader_dll.c` | Controlled dummy DLL provider for loader unit | Keep near the loader fixture. |
| D0780 | `redirector_loader_test.c` | Loader rollback, missing exports and reuse | Keep the existing selected-source unit. |
| D0781 | `softpc_delay_heartbeat_fixture.c` | Deterministic delay and heartbeat scheduling | Keep the bounded host unit. |
| D0782 | `softpc_ica_lock_fixture.c` | ICA lock and IRQ gate ownership | Keep the bounded host unit. |
| D0783 | `video7_packed_painter_test.c` | Packed renderer, written pixels and untouched space | Keep the bounded host unit. |
| D0784 | `gameport_test.c` | Joystick state and timing at the VDD boundary | Keep the default unit and backfill its inventory row. |
| D0785 | `dlc_worker_event_test.c` | DLC thread and event creation rollback | Keep the projected redirector unit. |
| D0786 | `redir_async_queue_test.c` | Existing redirector queue and interrupt glue | Keep the projected redirector unit. |
| D0787 | `redirector_lifecycle_test.c` | Controlled original initialization and DOS cleanup | Keep the existing owner and default unit. |
| D0788 | `redirector_netapi_fixture_binding.h` | Win32 seam for whole-worker redirector test | Move beside redirector integration. |
| D0789 | `redirector_netapi_provider_test.c` | Selected providers linked through worker session and guest memory | Move to redirector integration and label the existing profile. |
| D0790 | `remote_computer_name_test.c` | Original name conversion and host API boundary | Keep the isolated redirector unit. |
| D0791 | `environment_clone_fixture.c` | WOW clone sizing, OEM conversion, termination and rollback | Register the existing bounded fixture and remove its unrelated build-only dependency from provider contracts. |
| D0792 | `wow_accelerator_alias_fixture.c` | Original accelerator alias selection and destruction by task | Keep the existing WOW32 accelerator unit. |
| D0793 | `wow_accelerator_call_fixture.c` | Original resource count, partial tail and output | Keep the existing WOW32 accelerator unit. |
| D0794 | `wow_bitmap_call_fixture.c` | Original bitmap mapping and output order using a controlled provider | Keep the existing WOW32 resource call unit. |
| D0795 | `wow_callback_abort_fixture.c` | Original callback frame with controlled CPU/session seam and real inward lease | Keep one selected executable covering four frame phases and eleven abort outcomes. |
| D0796 | `wow_clipboard_format_fixture.c` | WOW format translation through controlled clipboard calls | Keep the existing WOW32 control unit. |
| D0797 | `wow_copydata_lifetime_fixture.c` | Two directions and four stages, including rollback and nested cleanup | Keep the existing WOW32 lifetime unit. |
| D0798 | `wow_cursor_call_fixture.c` | Original cursor query and alias order through synthetic handles | Keep the existing WOW32 resource call unit. |
| D0799 | `wow_dde_alias_fixture.c` | Original DDE alias and cleanup ordering with controlled leaves | Keep the existing WOW DDE unit. |
| D0800 | `wow_dde_conversion16_fixture.c` | Original conversion into Win16 data | Keep the existing WOW DDE unit. |
| D0801 | `wow_dde_conversion32_fixture.c` | Original conversion from Win16 data | Keep the existing WOW DDE unit. |
| D0802 | `wow_dde_execute_fixture.c` | Provider results, ownership and DDE execute branches | Keep the existing WOW DDE unit. |
| D0803 | `wow_dib_failure_cleanup_test.c` | Original failed DIB allocation rolls back resources | Keep the existing WOW32 DIB unit. |
| D0804 | `wow_dib_retirement_test.c` | Original DIB resource retirement | Keep the existing WOW32 DIB unit. |
| D0805 | `wow_fax_failure_test.c` | Original fax failure through controlled interfaces | Keep the unit selection inside WOW output contracts. |
| D0806 | `wow_file_attributes_cleanup_fixture.c` | Original attribute conversion and failure cleanup | Keep the existing WOW file unit. |
| D0807 | `wow_file_cache_test.c` | Current selected WOW file-cache object | Keep the native unit. Guest execution remains a separate case. |
| D0808 | `wow_keyboard_boundary_fixture.c` | WOW keyboard edits and rejected outputs through synthetic frames | Keep the existing WOW32 control unit. |
| D0809 | `wow_known_dll_fixture.c` | WOW DLL classification and loader result at controlled boundaries | Keep the existing WOW file unit. |
| D0810 | `wow_module_alias_fixture.c` | Original module alias and selected object lifetime | Keep the existing WOW32 module unit. |
| D0811 | `wow_module_filename_boundary_fixture.c` | Original module-name conversion and output capacity | Keep the existing WOW file unit. |
| D0812 | `wow_original_callback_frame_fixture.c` | Shared frame and CPU boundary for two callback tests | Keep as support. No duplicate executable is counted. |
| D0813 | `wow_parameter_map_fixture.c` | Original parameter-map extent and failure cases | Keep the existing WOW32 parameter-map unit. |
| D0814 | `wow_public_callback_rejection_fixture.c` | Real original public callback entry with a rejecting test provider | Keep the separate unit for rejected result publication. |
| D0815 | `wow_reverse_construction_fixture.c` | Original reverse thunk construction and rollback under service doubles | Keep the existing WOW32 reverse-construction unit. |
| D0816 | `wow_spool_failure_test.c` | Original spool provider error propagation | Keep the existing WOW provider unit. |
| D0817 | `wow_spool_loader_failure_test.c` | Original spool loader rollback | Keep the existing WOW provider unit. |
| D0818 | `wow_thunk_nls_fixture.c.in` | Projected original WOW NLS and code-page entry | Keep the current template and selected x86 unit. |
| D0819 | `wow_winsock_rundown_test.c` | Original socket teardown with controlled loading and cleanup callbacks | Keep the existing WOW provider unit. |
| D0820 | `xms_block_boundary_fixture.c` | XMS zero/bounded/overflow allocation at controlled seams | Keep the targeted case and the earlier removal of duplicate zero-length calls. |
| D0821 | `xms_init_fixture.c` | Original XMS initialization and suballocation fallback | Keep the existing owner-scoped runtime unit. |
| D0822 | `xms_mapped_memory_fixture.c` | Original mapped XMS allocation, overlap and reuse | Keep the existing selected-owner unit. |
| D0823 | `xms_move_failure_fixture.c` | Original XMS move failure and rollback | Keep the existing selected-owner unit. |
| D0824 | `native_capture_test.c` | Original CSR capture, pointer layout, local heap and probing | Select the existing x86/x64 builds. Keep all widths and one reuse repeat. |
| D0825 | `packstr.c` | Original netlib packing and data preservation | Keep the existing x86 selected-object unit. |
| D0826 | `conversion.c` | Selected RAP size, copying, widening and invalid-input checks | Build in the x86 graph owning the two real product archives and register its unit. |
| D0827 | `rap/verify.cmd` | Standalone RAP compiler/link/run wrapper | Retire now that the shared unit runner owns the assertions and dependencies. |
| D0828 | `server_enum_fixture_binding.h` | NetAPI provider stand-ins for original enumeration | Keep as support beside the non-MVDM assertions. |
| D0829 | `server_enum_test.c` | Original server enumeration and packing with controlled providers | Keep the existing single selected-object unit. |
| D0830 | `console_channel_lifetime_test.c` | Actual pipes, threads, Console and private desktop | Move to NTCON integration. Keep its source handoff launcher. |
| D0831 | `console_frame_failure_test.c` | Actual frame publication and injected failure with private desktop setup | Move alongside the channel fixture it includes. |
| D0832 | `console_frontend_test.c` | Real Windows Console transport operations | Move to NTCON integration and preserve the transport witness. |
| D0833 | `console_geometry_fixture.h` | Geometry setup shared by two real Console fixtures | Move beside its integration consumers. |
| D0834 | `console_pointer_dispatch_test.c` | Isolated NTCON dispatch with a bounded pointer provider | Keep its existing x86/x64 unit registration. |
| D0835 | `console_video_test.c` | NTCON video frame admission, rejected chunks and retirement | Keep its existing x86/x64 unit registration. |
| D0836 | `frontend_frame_codepage_test.c` | Real Console code-page and screen buffer operations | Move to NTCON integration and preserve the code-page runner. |
| D0837 | `frontend_session_arguments_test.c` | Argument width, parsing and rejected outputs | Keep its existing x86/x64 unit registration. |
| D0838 | `frontend_text_handoff_test.c` | Displayed text and palette handoff via real Console handles | Move to NTCON integration. |
| D0839 | `frontend_window_controller_test.c` | Private desktop window and real Console input transitions | Move to NTCON integration. |
| D0840 | `frontend_window_keyboard_test.c` | NTCON input state and record mapping plus host layout and cooked I/O | Register the bounded state case on both architectures. Keep host layout and cooked input in explicit integration modes. Remove the identical reset loop. |
| D0841 | `frontend_window_library_test.c` | NTCON frame decoding and native character presentation plus redundant lower-level cases | Register the NTCON assertions on both architectures. Remove duplicate lower-layer checks, preserving large and tall allocations at the lib-nxvm owner. |
| D0842 | `frontend_window_lifetime_test.c` | Lower-level startup rollback, cleanup failure and four fatal stop/join outcomes | Retire the duplicate source and links. The corresponding lib-nxvm CTest checks the real component and all four exits. |
| D0843 | `frontend_window_mouse_test.c` | NTCON mouse dispatch with controlled sink and failure cases | Keep its existing x86/x64 unit registration. |
| D0844 | `frontend_window_payload_test.c` | Former duplicate of frame allocation and held-reader contracts | Record the earlier migration into the lib-nxvm frame copy unit. |
| D0845 | `ntmon-exe/CMakeLists.txt` | One NTMon trace-view CTest producer | Keep the existing two-architecture registration. |
| D0846 | `trace_view_test.c` | NTMon trace formatting and ordering independent of live transport | Keep the existing x86/x64 unit. |
| D0847 | `get_cleanup_test.c` | GET cleanup under injected allocation and export failures, with owned local handles | Register the x64 service unit with assertions enabled. |
| D0848 | `idle_policy_test.c` | Service timeout transitions driven by explicit times | Register the x86/x64 state unit. |
| D0849 | `base_reservation_test.c` | Reservation ownership, authentication, claim and release | Register the x86/x64 state unit. Run the real child abandonment separately with `--abandon-child`. |
| D0850 | `base_service_fixture.c` | Shared harness for live service and worker scenarios | Move to `test/integration/ntsrv`. Preserve callers and product build targets. |
| D0851 | `base_service_reservation_test.c` | Multi-process service reservation and caller lifecycle | Move to `test/integration/ntsrv`. Keep its existing 50-case runner. |
| D0852 | `connect_cleanup_test.c` | Connect cleanup with dependency injection and owned local handles | Register the x64 service unit with assertions enabled. |
| D0853 | `dos_observation_fixture.c` | DOS occurrence, parent, replay, reuse and retirement | Register the x86/x64 state unit. Run real process exit separately with `--worker-exit`. |
| D0854 | `native_observation_fixture.c` | Native observation of actual process creation and exit | Move to `test/integration/ntsrv`. Preserve its build target. |
| D0855 | `native_service_layout_test.c` | Native pointer width and fixed wire layouts | Register the x86/x64 state unit. |
| D0856 | `service-fixture-cases.mjs` | Service integration scenario catalogue | Move alongside the runner in `test/integration/ntsrv`. |
| D0857 | `verify-service-fixtures.mjs` | Private-desktop service scenario runner | Move to `test/integration/ntsrv` and update caller documentation. |
| D0858 | `worker_wait_test.c` | Process wait and callback coordination against real child termination | Move to `test/integration/ntsrv`. Preserve its build target. |
| D0859 | `package_layout_fixture.c` | Package root derivation and command-configuration rejection without installed media, plus explicit media mode | Add the no-argument mode to default x86/x64 units. Preserve the installed-media path. |
| D0860 | `command/CMakeLists.txt` | CTest registration and projected test inputs for command capture | Keep CTest as the single default execution and remove the duplicate worker product-graph target. |
| D0861 | `command_capture.c` | NTVDM command preparation and guest-input adapter with synthetic guest storage | Keep in its existing x86/x64 CTest registration and remove duplicate integration execution. |
| D0862 | `command_launch.c` | Real child launches, redirected streams, exit codes and handle ownership | Move to `test/integration/ntvdm`. Preserve its target and integration runner. |
| D0863 | `vm_frontend_test.c` | NTVDM registry and I/O binding with injected frontends | Register its existing x86 executable as a unit. Remove the duplicate invocation from the frontend integration suite. |
| D0864 | `session_lifecycle_test.c` | Session lifecycle, rollback and thread-local escape ownership in one process | Register its existing x86 executable as a unit. |
| D0865 | `softpc/CMakeLists.txt` | CTest wiring for NTVDM execution, executor and guest FS instances | Register IRQ notification under compat and name the NTVDM suite for executor and BOP contracts. |
| D0866 | `dpmi_binding_test.c` | NTVDM's installed CPU and DPMI provider pointers, repeat initialization and mode transitions | Keep the existing x86 DPMI binding unit. |
| D0867 | `guest_memory_lease_test.c` | Session-level operation, completion guard and invalidation on teardown | Move to `ntvdm-exe/session`, preserving x86/x64 coverage and the shared memory fixture. |
| D0868 | `mvdm_vm_execute_test.c` | Four rejected or cancelled launches before any child exists, and four real child cases | Keep pre-launch and launch failures in x86/x64 CTest. Expose real process waits through the explicit integration runner. |
| D0869 | `mvdm_vm_io_test.c` | Executor fixture provider seam for failing a ready-event reset | Keep as shared compilation input of the NTVDM executor unit. |
| D0870 | `mvdm_vm_notification_test.c` | IRQ notifications, wake generations and NTVDM executor and BOP contracts | Extract IRQ cases to compat notification, move the retired producer check to compat wake and retain the composition under `mvdm_vm_executor_test.c`. |
| D0871 | `presentation_font.c.in` | Original host font and screen restoration with controlled console and VGA seams | Move to the host source owner. Run the current projection and exact regression control in the x86 unit selector. |
| D0872 | `presentation_startup.c.in` | Standalone worker startup and its presentation-only decision | Keep in NTVDM. Run both projection and precise regression control in the x86 unit selector. |
| D0873 | `softpc_relative_mouse_bridge_test.c` | Compat queue, pressure signalling and relative input routing | Verify the existing compat x86/x64 CTest case and prior move. |
| D0874 | `softpc_relative_mouse_guest_test.c` | Original host adapter with controlled guest memory and IRQ boundaries | Move to the host owner as `relative_mouse_adapter_test.c`, share the original mouse CMake projection and register the x86 unit. Keep the explicit observer generator working. |
| D0875 | `softpc_text_video_test.c` | Original host text and font frame production, with controlled providers | Verify the existing x86 unit and prior host-owner move. |
| D0876 | `standalone_cleanup_test.c` | Worker cleanup sequencing and rejection recovery | Update the fixture for the current guest filesystem boundary and add x86/x64 unit runs. Assert refusal retains resources and retry releases them. |
| D0877 | `v7_pointer_binding_test.c` | NTVDM original pointer ABI adapter and plane bounds with injected renderer | Register the existing x86 worker fixture. |
| D0878 | `verify-presentation-contracts.mjs` | Redundant build and process runner for bounded presentation projections | Remove the wrapper. Keep the existing Full gate calling the shared unit runner until the common unit gate takes over. |
| D0879 | `console_client_test.c` | NTVDM lifecycle decisions and actual Console/pipe transport with NTCON | Extract 14 lifecycle cases into the NTVDM unit selector with shared broker test seams. Move the actual transport fixture to `test/integration/native-console` and preserve its executable and transport runner. |
| D0880 | `console_graphics_publication_test.c` | Compat DIB publication, deferred coalescing and first palette frame | Move to compat and select x86/x64 units without a frontend or interactive desktop. Retire the standalone runner ahead of D1135. |
| D0881 | `console_text_producer_test.c` | Compat frame packing under injected source, palette and publication boundaries | Move to compat and select the existing x86 worker-build fixture. |
| D0882 | `wow_hard_error_decoder_fixture.c` | NTVDM slot, default selection and cancellation decoder | Keep in the existing NTVDM native-contract unit. The decoder driver checks six reported results across both fixture sources. |
| D0883 | `wow_hard_error_request_fixture.c` | NTVDM modal request template, response and malformed request handling with isolated dialog call | Keep as part of the decoder fixture's existing unit executable. |
| D0884 | `native_console_capture_test.c` | Real Console attachment, buffer, font and subprocess behavior | Move to native Console integration. Keep the worker-build observer executable. Drop the duplicate standalone run already covered by the instrumented palette fixture. |
| D0885 | `native_input_geometry_test.c` | NTVWM input translation with synthetic viewport and no framebuffer capture | Verify the existing native-contract unit. |
| D0886 | `native_join_test.c` | Signal, wait, readiness, disposal and borrowed owner lifetime | Keep NTVWM membership/execution/guard assertions in its unit. Put input-watch and publication assertions with worker-base and compat using the shared mock join seam. |
| D0887 | `ntvwm_carrier_order_test.c` | NTVWM final I/O and release order with substituted providers | Select x86/x64 units. Project the called NTVWM bodies instead of compiling the complete worker entry or generating its font input. |
| D0888 | `ntvwm_close_events_test.c` | Controlled WinEvent close, cleanup, wait and unrelated messages | Register the existing x86 unit. Execute all 11 distinct modes once rather than 16 times. |
| D0889 | `ntvwm_close_priority_test.c` | NTVWM authorization and eight real child exit/acknowledgement scenarios | Move to native Console integration with the existing standalone window-contracts runner. |
| D0890 | `ntvwm_palette_geometry_test.c` | Real Console viewport and palette setter checks using the shared capture scenario | Move beside the native capture integration fixture. Run the instrumented version once in window-contracts. |
| D0891 | `analyze-dos-identity-probe.mjs` | Recorded two-VM identity collision and Run16 retirement evidence | Retain as an explicit saved-run diagnostic. Success detects the recorded defect and does not prove a product regression pass. |
| D0892 | `application_search_identity_probe.c` | Reports the real executable used by the launch search integration | Move to `test/integration/application-search` and preserve the build target and executable. |
| D0893 | `audio_output_observer.c` | Native audio data and event observation for a running guest | Move to `test/integration/audio-output`. Update both the CMake target and recorded source identity. |
| D0894 | `audit-dos-console-build-surface.mjs` | Worker Ninja source inventory and optional compiled Console boundary audit | Retain as a static build audit without runtime unit credit. |
| D0895 | `audit-mouse-driver.mjs` | NE structure reader for built mouse fixture metadata | Retain as the mouse fixture builder's structural validation helper. |
| D0896 | `batch-journal.mjs` | Exact mixed-batch ordered receipt validation | Move to test support. Keep the integration import and source hash. Remove the unused CLI duplicate receipt parsing. |
| D0897 | `batch-journal.test.mjs` | Host-side tests of the receipt contract and its negative cases | Move to test support, cover invalid expected definitions and run once under the shared unit checkpoint with host accounting. |
| D0898 | `bios_capability.asm` | BIOS behavior while running a guest program | Preserve the guest-bios fixture and its binary path. |
| D0899 | `bios_dispatch_probe.asm` | Guest BIOS vectors, dummy interrupts and invalid-video paths | Preserve the profile-specific guest CPU fixture variants and integration witnesses. |
| D0900 | `build-mouse-driver-fixtures.mjs` | Builds and checks mouse driver and authored guest fixture inputs | Preserve the shared builder and its structural evidence. |
| D0901 | `build-win95-probe.mjs` | Produces Win95-compatible diagnostic PE images and validates metadata | Preserve as diagnostic preparation. It does not run Win95. |
| D0902 | `build-wow-diagnostic.mjs` | Forms diagnostic WOW output from selected inputs and records identity | Preserve as diagnostic build support. |
| D0903 | `caf_keyboard_probe_hook.c` | Optional keyboard input helper for the private-desktop Console observer | Preserve the existing optional observer hook as diagnostic input. |
| D0904 | `capture-ntmon-live-view.mjs` | Captures a live NTMON session and converts recorded cell images | Preserve the DOS and native observation callers. |
| D0905 | `ccpu_alu_oracle.c` | Native x86 reference generation for guest ALU comparison | Preserve as an independent integration data producer. |
| D0906 | `ccpu_alu_probe.asm` | Guest arithmetic result and flag comparison against reference data | Preserve as the Alu guest integration workload. |
| D0907 | `ccpu_bit_memory_probe.asm` | Guest memory bit instruction address and result checks | Preserve as the BitMemory integration workload. |
| D0908 | `ccpu_control_probe.asm` | Guest processor control and exception semantics | Preserve the Control workloads and expected failure controls. |
| D0909 | `ccpu_paged_snapshot.c` | Reads state of an owned runtime for a paged-memory diagnostic | Preserve the x64 observer target and its read-only diagnostic runner. |
| D0910 | `ccpu_sign_flag_probe.asm` | Guest sign, flags and string behavior | Preserve the SignFlags workload variants. |
| D0911 | `ccpu_transfer_probe.asm` | Guest register transfer and operand semantics | Preserve the Transfer workload variants. |
| D0912 | `ccpu_worker_snapshot.c` | Private-drive runtime diagnostic state snapshot | Preserve the isolated runner's explicit diagnostic build and result. |
| D0913 | `ccpu-link-image.mjs` | COFF and PE inspection for execution/link verification | Preserve as static build-evidence support for its two verifiers. |
| D0914 | `ccpu-page-walk.h` | Shared address decoding for the paged and worker state observers | Preserve one shared diagnostic header for both callers. |
| D0915 | `clean_console_command_integration.c` | Published runtime launched with a real clean Console | Move to native Console integration while preserving the observation-tools build entry. |
| D0916 | `command_dispatch_trace.c` | Trace variant of COMMAND dispatch in the worker build | Keep diagnostic-build ownership and the existing revision verifier. |
| D0917 | `command_environment_trace.c` | Trace variant of COMMAND environment in the worker build | Keep diagnostic-build ownership and the existing revision verifier. |
| D0918 | `command_native_child_fixture.c` | Native child side of the real COMMAND stream witness | Move to `test/integration/command-stream` without changing the S34N target. |
| D0919 | `command_return_seven.asm` | Authored DOS child with a fixed exit status | Keep the guest-command integration input. |
| D0920 | `command_stream_echo_fixture.c` | Native stdin/stdout witness for real COMMAND pipelines | Move beside the native child and observer. Preserve S34E. |
| D0921 | `command_stream_observer.c` | ConPTY and real process observation of COMMAND streams | Move beside both native stream fixtures. Preserve command-tools. |
| D0922 | `comms_capability.asm` | Guest communications capability workload | Keep guest-comms; no runtime unit selection. |
| D0923 | `comms_host_medium.asm` | Guest communication with a supplied host medium | Keep guest-comms-medium. |
| D0924 | `comms_loopback.asm` | Guest serial loopback workload | Keep guest-comms-medium. |
| D0925 | `console_channel_observed.c` | NTCON diagnostic wire capture against real transport | Move to native Console integration with the shared wire header. |
| D0926 | `console_client_observed.c` | Worker diagnostic wire, cursor and frame evidence | Move beside NTCON's matching transport observer. |
| D0927 | `console_cooked_buffer_probe.c` | Native Console baseline for cooked input during buffer switching | Retain the explicit historical diagnostic, outside product unit accounting. |
| D0928 | `console_grid_diagnostic.c` | Native-family diagnostic projection of Console grid changes | Preserve the diagnostic build and its source evidence. |
| D0929 | `console_handoff_pty_probe.c` | Actual ConPTY handoff and launched target startup | Keep x64 diagnostic target. |
| D0930 | `console_live_snapshot.c` | Checks the actual Console of an owned test process | Keep explicit x64 diagnostic target. |
| D0931 | `console_logical_geometry_probe.c` | Native logical geometry and font results with a real Console | Keep as an explicit baseline diagnostic. |
| D0932 | `console_resize_contract.c` | Real Console cell crop and regrow, including cursor and error paths | Move to native Console integration and expose its existing target to the fixture driver. |
| D0933 | `console_snapshot.h` | Shared test observer snapshot contract | Move to test support and remove the unused alternative capture branch. |
| D0934 | `console_snapshot_test.c` | Controlled geometry, output stability and failure behavior of the observer helper | Move to test support, add invalid/oversized geometry and register x86/x64 executions. |
| D0935 | `console_startup_observer.c` | Production runtime integration observation | Reuse the shared snapshot helper from its new location. |
| D0936 | `console_terminal_observer.c` | Real Console input and terminal integration observation | Retain the terminal observer and existing callers. |
| D0937 | `console_tsr_exit.asm` | Authored DOS TSR termination probe | Retain its standalone diagnostic use. |
| D0938 | `console_wire_observed.h` | Shared transport logging seam for NTVDM and NTCON diagnostic builds | Move with its two integration users. |
| D0939 | `dem_capability.asm` | Guest DEM capability workload | Retain guest-dem build and guest acceptance. |
| D0940 | `dem_fcb_probe.asm` | DOS FCB caller exercising the integrated DEM provider | Retain the FCBTEST guest input. |
| D0941 | `direct_disk_return.asm` | Authored guest witness for the on-screen Ignore response and BIOS result | Retain as the explicit historical diagnostic, outside unit selection. |
| D0942 | `disks_capability.asm` | Guest disk capability and reset paths | Retain both guest-disks and CPU DiskReset profile uses. |
| D0943 | `dos_audio_probe.asm` | Guest Sound Blaster audio with a real host observation | Retain the SBAUDIO input and its identity receipt. |
| D0944 | `dos_identity_child.asm` | Controlled A/B guest process identity reports | Retain the DOS identity diagnostic's explicit NASM pair. |
| D0945 | `dos_identity_observed.c` | Instrumented runtime observer in the identity diagnostic | Preserve the diagnostic worker build. |
| D0946 | `dos_observation_probe.asm` | Live DOS process, TSR and observation integration variants | Preserve all guest-observation output variants. |
| D0947 | `dos-identity-probe.md` | Diagnostic provenance and measured identity collision | Retain as evidence with its recorded limitations. |
| D0948 | `dos-native-dos-loss.bat` | Nested DOS/native/DOS transport loss workload | Move beside the DOS integration runner. |
| D0949 | `dos-native-loss.bat` | Native child loss and DOS prompt recovery | Move beside the nested variant. |
| D0950 | `dos-nonzero-continue.bat` | DOS batch continuation and exit-code assertions | Move to DOS integration. Preserve the generated S2NZ.BAT. |
| D0951 | `dos-nonzero-native.bat` | Native invocation of DOS children and preserved exit codes | Move to DOS integration. Preserve the generated S2NN.BAT. |
| D0952 | `dos-observation-resume.bat` | Live observation runner's staged command input | Move to DOS integration and update staging. |
| D0953 | `dosx_himem_capability.asm` | DOSX/HIMEM behavior of a running guest | Preserve the guest-ems D30 target. |
| D0954 | `dpmi_debug_lifetime.asm` | Guest DPMI install, release and lifetime variants | Preserve LIFE and LIFEFREE inputs. |
| D0955 | `dpmi_debug_lifetime.bat` | Runs consecutive guest debug lifetime stages | Move to DPMI integration. |
| D0956 | `dpmi_descriptor_contract.asm` | Guest descriptor contract for both client widths | Preserve the two guest-memory-transition variants. |
| D0957 | `dpmi_dispatch_trace.c` | Full worker diagnostic projection of DPMI dispatch | Retain diagnostic build inputs and all callers. |
| D0958 | `dpmi_exception_trace.c` | Worker exception trace for an explicitly selected diagnostic build | Retain the trace variant. |
| D0959 | `dpmi_exec_child.asm` | Authored guest exit receipt consumed by the COMMAND integration | Preserve S2EXIT7 output. |
| D0960 | `dpmi_fatal_exception.asm` | Guest 16/32-bit exception termination | Preserve both guest profile inputs. |
| D0961 | `dpmi_int21_state.asm` | Guest INT21 state plus TSR and profile flags | Preserve each distinguishable guest profile. |
| D0962 | `dpmi_interrupt_return.asm` | Guest interrupt return at different client and code widths | Preserve the three guest-memory-transition variants. |
| D0963 | `dpmi_ioctl_boundary.c` | Guest-driven real-mode call seam and IOCTL buffer balance | Retain the diagnostic worker; its guest service boundary is explicit. |
| D0964 | `dpmi_memory_info.asm` | Guest DPMI sizing at ordinary and high offsets | Preserve both guest-memory-transition inputs. |
| D0965 | `dpmi_pm_lifetime.bat` | Multi-command guest protected-mode lifetime | Move alongside the DPMI TSR scenario. |
| D0966 | `dpmi_pointer_trace.c` | Pointer evidence in selected DPMI diagnostic image | Preserve the worker trace role. |
| D0967 | `dpmi_suballoc.asm` | Guest allocation and live-resource exit variants | Preserve the two guest-memory-transition inputs. |
| D0968 | `dpmi_task_cleanup.asm` | Guest DPMI task cleanup workload | Keep the actual guest execution gate. |
| D0969 | `dpmi_tsr_lifetime.bat` | Multi-program guest TSR retention and cleanup | Move to DPMI integration. |
| D0970 | `dpmi_tsr_resident.asm` | Guest detection of resident state after handoff | Preserve TSR and protected-mode check variants. |
| D0971 | `dpmi_vcd_serial_ports.asm` | Guest discovery for the configured COM port mask | Preserve the serial-discovery input. |
| D0972 | `dpmi_watchpoint.asm` | Guest DPMI debug watch and delivery checks | Preserve the watchpoint guest profile. |
| D0973 | `dpmi_xmem_failure.c` | Controlled failure in a guest-driven xmem diagnostic | Preserve the worker diagnostic variant. |
| D0974 | `ems_call_return_probe.asm` | Guest EMS call/return mapping state | Preserve the CPU and memory-transition shared input. |
| D0975 | `ems_capability.asm` | Guest EMS capability behavior | Preserve the guest-ems workload. |
| D0976 | `ems_mapping_probe.asm` | Guest mapping, move and exchange workload | Preserve the CPU integration input. |
| D0977 | `event_thread_startup_failure.c` | Earlier outer wrapper with one redundant running mode and one useful suspended mode | Merge the suspended mode into D0246 in isolated runs and remove the old binary and child-process wrapper. |
| D0978 | `extract-win95-logo.mjs` | Offline extraction against a fixed IO.SYS identity | Keep explicit diagnostic preparation. |
| D0979 | `find-guest-copy-users.js` | Integration process ownership and cleanup inventory | Preserve shared integration ownership support. |
| D0980 | `fixture-process.mjs` | Shared process ownership, build invocation and receipt utilities | Retain the common harness and its existing import path. |
| D0981 | `forcedos_parent_probe.c` | Real native parent witness for the FORCEDOS integration | Move to DOS integration, retaining the forcedos-parent executable. |
| D0982 | `frontend_loss_noio.asm` | Guest workload which holds a session without Console I/O | Retain the authored guest-frontend-lifetime input. |
| D0983 | `frontend_loss_noio_test.c` | Actual process and frontend retirement witness | Move to native Console integration, retaining the NOIOLIFE executable. |
| D0984 | `guest_lfn_probe.asm` | Guest DOS and WOW long filename profiles | Retain the guest-lfn workload variants. |
| D0985 | `guest-archive.mjs` | Validates and extracts declared guest artifacts for callers | Retain the shared guest fixture support and archive identity checks. |
| D0986 | `input_milestone.h` | Shared observer text, prompt and echo interpretation | Move to test support with shared frame observation and update real observers. |
| D0987 | `input_milestone_test.c` | Deterministic prompt, cursor, stale output and foreign PID checks | Move to test support and register x86/x64. Replace desktop dependency with a controlled PID and assert no process open. |
| D0988 | `inspect-win31-ne.mjs` | Offline inspection of Win3.1 NE diagnostics | Retain as explicit diagnostic preparation. |
| D0989 | `inspect-win386-dosmgr.mjs` | Offline inspection of the selected DOS manager image | Retain as explicit diagnostic preparation. |
| D0990 | `keyba_observed.c` | Instrumented worker key input observation | Preserve the diagnostic worker build input. |
| D0991 | `keymouse_capability.asm` | Actual guest keyboard and mouse behavior | Preserve the guest-keymouse workload. |
| D0992 | `keymouse_capability_observer.c` | Native observer for the actual guest keyboard/mouse workload | Preserve guest-keymouse's observer target. |
| D0993 | `live_process_ip_snapshot.c` | Explicit state capture of the owned diagnostic target | Retain as native diagnostic input. |
| D0994 | `logon_environment.c` | Test logon environment capture for isolated runtime launches | Preserve the native helper and diagnostic/guest build users. |
| D0995 | `logon-environment.mjs` | Parses the native logon environment receipt and supplies it to observers | Keep integration support and shared entrypoint. |
| D0996 | `lpt_host_medium.asm` | Guest LPT behavior with host media | Preserve the guest-comms-medium input. |
| D0997 | `measure-native.mjs` | Explicit native measurement orchestration | Preserve benchmark tooling outside functional unit execution. |
| D0998 | `measure-window-render.c` | Measures window rendering workloads | Retain as an explicit render benchmark. |
| D0999 | `measure-worker-primitives.c` | Measures publication and relative input workloads | Retain as an explicit worker benchmark. |
| D1000 | `midi_tones.asm` | Independently generated guest audio witness data | Keep build rule and native audio fixture identity. |
| D1001 | `mixed_batch.bat` | Guest/native batch sequence input | Move to mixed-batch integration. |
| D1002 | `mixed_batch_child.bat` | Nested batch sequence input | Move beside its parent template. |
| D1003 | `mixed_batch_native.bat` | Native console and GUI batch sequence input | Move beside the runner's other templates. |
| D1004 | `mixed_batch_probe.c` | Real native x86/x64 console and GUI payload | Move alongside mixed-batch inputs, preserving both binary kinds. |
| D1005 | `mixed_batch_search.bat` | Actual mixed batch file-search sequence | Move beside the runner's other templates. |
| D1006 | `mixed_batch_wow.bat` | Actual WOW launch and continuation sequence | Move beside the runner's other templates. |
| D1007 | `monitor_layout_test.c` | NTMON layout logic and separate real Console layout mode | Verify prior move to NTMON and the x86/x64 `--logic` unit selection. |
| D1008 | `monitor_live_view_test.c` | Actual NTMON render with live NTSRV and distinct desktop evidence | Move to NTMON integration. |
| D1009 | `monitor_session_test.c` | Real standalone monitor, service connect/loss/restart and Console cleanup | Move to NTMON integration. |
| D1010 | `mouse-cursor-count.asm` | Actual guest cursor count transition witness | Retain the guest-api workload. |
| D1011 | `mouse-cursor-route.asm` | Actual guest cursor route transition witness | Retain the guest-api workload. |
| D1012 | `mouse-cursor-text.asm` | Actual guest text cursor drawing witness | Retain the guest-api workload. |
| D1013 | `mouse-cursor-video.asm` | Actual guest video cursor drawing witness | Retain the guest-api workload. |
| D1014 | `native_console_wait_probe.c` | Standalone host wait experiment with no build or runner | Remove the detached diagnostic. |
| D1015 | `native_guest_output.bat` | Template for native guest-output integration | Move with the native Console scenario and update its template source. |
| D1016 | `native_guest_output_test.c` | Real guest command and Console output witness | Move with the scenario, preserving its executable and receipt. |
| D1017 | `native_gui_startup_probe.c` | Real GUI child and inherited launch context | Preserve the existing worker build and OS-dependent witness. |
| D1018 | `native_host_root_probe.c` | Host executable and package directory identity witness | Preserve the native fixture target. |
| D1019 | `native_job_tracker_research.c` | Job and completion-port research implementation with a standalone test | Keep the manual diagnostic and its explicit build target outside product units. |
| D1020 | `native_job_tracker_research.h` | Shared interface for the standalone Job diagnostic | Keep with the diagnostic. |
| D1021 | `native_modal_control.c` | Native modal counterpart for WOW comparison | Keep with the existing modal integration build. |
| D1022 | `native_vt_fidelity_test.c` | Real producer, Console capture and frontend composition across components | Move to native Console integration. Keep the full and producer-only builds. |
| D1023 | `native_window_sizing_probe.c` | Actual host window sizing and presentation reference | Preserve the native reference target. |
| D1024 | `ne-image.mjs` | NE reader used by Win3.1 diagnostic inspection | Preserve the shared reader with its diagnostic caller. |
| D1025 | `nt_event_observed.c` | Diagnostic instrumentation linked for guest keyboard event evidence | Preserve the diagnostic worker build. |
| D1026 | `ntsrv_native_job_tracker_test.c` | Host Job diagnostic running real children and its research provider | Keep as an explicit diagnostic, not NTSRV logic coverage. |
| D1027 | `ntvdm_command_client_diagnostic.c` | Optional command-client build trace input | Preserve the trace build and its link evidence check. |
| D1028 | `ntvwm_capture_race_test.c` | Controlled read failure with real Console resize and screen buffer | Move to native Console integration and link the existing Console membership provider. |
| D1029 | `ntvwm_carrier_game_test.c` | Real carrier/native process and window lifecycle witness | Move to native Console integration. |
| D1030 | `ntvwm_carrier_guard_test.c` | Native HWND ownership alongside real requests | Move to native Console integration. |
| D1031 | `ntvwm_close_test.c` | Host Console closure with a real target process | Move to native Console integration. |
| D1032 | `ntvwm_console_state_test.c` | Live Console content, input and state | Move to native Console integration. |
| D1033 | `ntvwm_console_winevent_probe.c` | Manual Console WinEvent source observation | Retain as an explicit host API diagnostic. |
| D1034 | `ntvwm_execution_lifetime_test.c` | Native child creation and handle lifetime against actual host APIs | Move to native Console integration. |
| D1035 | `ntvwm_geometry_handoff_probe.c` | Real DOS and native children, scrollback and viewport handoff | Move to native Console integration and rename the report handle to avoid a CRT log declaration collision. |
| D1036 | `ntvwm_modern_edit_mouse_test.c` | Real native editor and Console mouse records | Move to native Console integration. |
| D1037 | `ntvwm_native_colour_probe.c` | Live Console palette geometry and image witness | Move to native Console integration. |
| D1038 | `ntvwm_next_command_test.c` | Controlled command/handle handoff unit | Preserve the already registered NTVWM x86/x64 product unit. |
| D1039 | `ntvwm_presentation_test.c` | Real pipe, Console capture and NTVWM presentation events | Move to native Console integration with both presentation and input-return modes. |
| D1040 | `ntvwm_surviving_client_test.c` | Real client and Console lifetime witness | Move to native Console integration. |
| D1041 | `ntvwm_text_frame_test.c` | Deterministic compat frame packing and mouse composition plus receiver behavior covered by D0283 | Run the producer in compat CTest on x86/x64, remove duplicate receiver checks and private-desktop scheduling. |
| D1042 | `ntvwm_unregistered_worker.c` | Detached sleeping worker from an earlier timeout experiment | Remove the unused fixture. |
| D1043 | `observe-ccpu-header-selection.mjs` | Explicit CCPU compile-input comparison | Retain the build diagnostic entry point. |
| D1044 | `observe-win31-enhanced.mjs` | Live Win3.1 desktop, target and guest-exit observations | Retain the documented isolated runtime diagnostic. |
| D1045 | `observe-wow-frontiers.mjs` | Real WOW startup frontiers used by product verification | Preserve the integration runner. |
| D1046 | `oem_file_contract.asm` | Actual DOS OEM file operations | Preserve the guest API integration input. |
| D1047 | `oem_pif_contract.asm` | Independent guest PIF and startup-directory comparison | Retain as an explicit guest diagnostic with its historical procedure. |
| D1048 | `original_guest_layout_probe.c` | Compile-time x86 DOS declarations, partly covered by the DOS-find unit | Merge the unique extended-error, mailslot and pipe checks into the existing mvdm-host layout unit. Remove the detached fixture. |
| D1049 | `owned-test-worker.h` | Shared worker identity checks used by snapshot probes | Preserve the shared diagnostic header. |
| D1050 | `pdbcmp95_dos_probe.asm` | Independent Win95 DOS task comparison input | Retain with the original comparison procedure. |
| D1051 | `pdbcmp95_tasks.inc` | Shared constants for the historical paired DOS task probe | Preserve the paired experiment input. |
| D1052 | `pe-image.mjs` | Test image reader used by linked-image and export verification | Preserve the shared parser. |
| D1053 | `performance-evidence.mjs` | Common evidence and receipt parsing for runtime and benchmark callers | Retain shared implementation. |
| D1054 | `pic_reset_eoi_guest.asm` | Real guest PIC interrupt/reset sequence | Retain the CPU integration workload. |
| D1055 | `pinned-test-process.mjs` | Shared process identities and cleanup for isolated integration | Preserve existing common process handling. |
| D1056 | `placeholder_alias_probe.c` | Standalone comparison of the host placeholder mapping API | Retain the manually invoked API reference. |
| D1057 | `prepare-mouse-fixtures.mjs` | Isolated runtime and guest setup for mouse verification | Preserve existing shared fixture preparation. |
| D1058 | `print-witness.mjs` | Common output verifier for printer and guest contracts | Preserve the shared witness. |
| D1059 | `private-desktop-windows.mjs` | Describes owned windows for live desktop integrations | Preserve the shared desktop helper. |
| D1060 | `private-mouse-input.c` | Mouse delivery helper linked into isolated desktop probes | Preserve the existing native input provider. |
| D1061 | `publication_dirty_epoch_fixture.c` | Counted publication wake and mixed source/explicit-frame delivery | Merge into the compat publisher unit with 32 equal-epoch signals and assertions for both delivered frames. Remove the detached target. |
| D1062 | `publication_high_resolution_measured.c` | Alternate measured publisher used by benchmark composition | Retain the explicit performance experiment. |
| D1063 | `pure_dos_capability.asm` | Guest EMS/DOS capability workload | Preserve the guest integration input. |
| D1064 | `read-ccpu-paged.mjs` | Session-bound snapshot reader for Win3.1 trace analysis | Preserve the shared diagnostic input. |
| D1065 | `read-keyboard-observation.mjs` | Binary keyboard evidence decoder | Retain for diagnostic receipt analysis. |
| D1066 | `rgb-png.mjs` | Shared PNG witness output for frame integrations | Preserve the encoder and its current callers. |
| D1067 | `rtc_alarm_probe.asm` | Guest RTC alarm delivery witness | Preserve the CPU/RTC integration input. |
| D1068 | `rtc_entry_probe.asm` | Guest RTC interrupt entry, asynchronous wait and flag behavior | Preserve the CPU/RTC integration input. |
| D1069 | `run16_control_event_test.c` | Standalone real Console control-event comparison | Keep as a manual private-desktop diagnostic. |
| D1070 | `run16_direct_command_observer.c` | Real fresh Console, COMMAND and host launch witness | Move to native launcher integration with its existing target. |
| D1071 | `run16_image_classification_test.c` | Host image metadata, path and suspended child checks | Move the host fixture to native launcher integration. Add a Run16-owned unit for the admission boundary. |
| D1072 | `run16_native_lifecycle_child.c` | Manual GUI/CUI companion workload with console and exit witnesses | Preserve as historical manual input, outside unit tests. |
| D1073 | `run16_new_console_lifecycle.c` | Manual fresh Console process and window lifecycle diagnostic | Retain the isolated diagnostic. |
| D1074 | `run16_unpaired_native_test.c` | Real launcher and native child lifetime payload | Move to native launcher integration and retain both image kinds. |
| D1075 | `runtime-package.mjs` | Shared package staging, identity and teardown used by verification and integration | Keep the common runtime implementation. |
| D1076 | `s44_vdd_bop.asm` | Authored VDD boundary workload built in two guest fixture configurations | Preserve the guest integration input. |
| D1077 | `s8_embedded_rom_resource_probe.c` | Manual resource identity comparison against a native worker image | Preserve the explicit image diagnostic. |
| D1078 | `serial_port_mask.c` | Host device-list reference for guest serial discovery | Move to DOS integration, preserving the existing target. |
| D1079 | `setup_bios_trace.c` | Setup diagnostic wrapping the guest BIOS disk boundary | Keep in the Setup diagnostic build. |
| D1080 | `setup_dasd_trace.c` | Setup diagnostic wrapping DOS direct disk requests | Keep in the Setup diagnostic build. |
| D1081 | `setup_disk_trace.h` | Shared trace format and helper used by six Setup providers | Preserve the shared diagnostic header. |
| D1082 | `setup_floppy_trace.c` | Setup diagnostic wrapping the floppy provider | Keep with the existing diagnostic build. |
| D1083 | `setup_ioctl_trace.c` | Setup diagnostic wrapping DOS device requests | Keep with the existing diagnostic build. |
| D1084 | `setup_raw_guard.c` | Setup diagnostic recording raw volume decisions | Keep with the existing diagnostic build. |
| D1085 | `setup_volume_trace.c` | Setup diagnostic recording the guest volume mapping | Keep with the existing diagnostic build. |
| D1086 | `setup_window_control.c` | Native window controller built by the private-drive Setup runner | Keep the documented integration build and shared observer input. |
| D1087 | `slave_bios_vector_probe.asm` | Guest slave-PIC/BIOS vector workload | Preserve the CPU integration input. |
| D1088 | `startup_modal_fixture.c` | Independent real host modal window for startup timing comparisons | Preserve the optional desktop fixture. |
| D1089 | `summarize-frame-codepage-comparison.mjs` | Offline frame/codepage evidence summarizer | Retain the reproducible report entry point. |
| D1090 | `summarize-wow-callback-cost.mjs` | Live receipt summarizer with a separate deterministic callback-correlation check | Move the pure correlation and its controls to test support. Existing diagnostics invoke the same tests and record the new inputs. |
| D1091 | `summarize-wow-callback-samples.mjs` | Offline callback sample distributions | Preserve the manual benchmark reader. |
| D1092 | `summarize-wow-cost.mjs` | Offline joined evidence for WOW costs | Preserve the manual report reader. |
| D1093 | `summarize-wow-mine-latency.mjs` | Offline latency summary of complete measurements | Preserve the report reader and its evidence boundary. |
| D1094 | `support_capability.asm` | Real guest support-service workload | Preserve the authored integration input. |
| D1095 | `system_capability.asm` | Actual guest timer, RTC and PIC control workload | Preserve both system and CPU integration build uses. |
| D1096 | `t448_dem_delete_probe.asm` | Guest fixture with independently built delete and directory-pressure profiles | Preserve all declared integration variants. |
| D1097 | `t448_mem_exec_probe.asm` | Historical independent MEM/EXEC diagnostic | Preserve the manual comparison input. |
| D1098 | `t448_mouse_checksum_probe.asm` | Guest mouse state and checksum workload | Preserve the guest API integration input. |
| D1099 | `tabstop_reader.cs` | Native reader of an owned guest Edit text snapshot | Preserve the WOW tabstop integration target. |
| D1100 | `tabstop-guest-snapshot.asm` | Guest Edit tabstop set/reset milestones | Preserve the paired guest integration input. |
| D1101 | `terminal_size_request_probe.c` | Native reference against a live terminal and its Console size | Preserve as a manual host diagnostic. |
| D1102 | `test-input-event.mjs` | Common native named-event orchestration for live test processes | Keep the shared fixture implementation. |
| D1103 | `text_geometry_guest_probe.asm` | Guest BIOS text geometry diagnostic | Preserve the manual guest workload. |
| D1104 | `timer_service_order_fixture.c` | Deterministic call order, thread and PIF-priority checks of the original timer service body | Assign to mvdm-host and run six controls in each architecture. |
| D1105 | `typeahead_witness_test.mjs` | Deterministic MEM output attribution and failure controls | Register two positive and eight negative cases in the common test-support lane. |
| D1106 | `typeahead-witness.mjs` | Shared command-stream receipt reader | Move the reader next to its support tests and update the command verification caller. |
| D1107 | `vdmredir_assign_macro.asm` | Real DOS redirector assignment macro workload | Keep the guest integration fixture. |
| D1108 | `vdmredir_dlc_probe.asm` | Guest DLC boundary workload and source identity witness | Keep the guest integration fixture. |
| D1109 | `vdmredir_mailslot.asm` | Guest mailslot workload | Keep the guest integration fixture. |
| D1110 | `vdmredir_message.asm` | Guest redirector message workload | Keep the guest integration fixture. |
| D1111 | `vdmredir_net_enum_info.asm` | Guest redirector enumeration and information workload | Keep the guest integration fixture. |
| D1112 | `vdmredir_netapi.asm` | Guest redirector API workload | Keep the guest integration fixture. |
| D1113 | `vdmredir_netbios.asm` | Guest synchronous NetBIOS workload | Keep the guest integration fixture. |
| D1114 | `vdmredir_netbios_async.asm` | Guest asynchronous NetBIOS workload | Keep the guest integration fixture. |
| D1115 | `vdmredir_pipe_async.asm` | Guest asynchronous named-pipe workload | Keep the guest integration fixture. |
| D1116 | `vdmredir_pipe_async_write.asm` | Guest asynchronous pipe-write workload | Keep the guest integration fixture. |
| D1117 | `vdmredir_pipe_call.asm` | Guest named-pipe call workload | Keep the guest integration fixture. |
| D1118 | `vdmredir_pipe_open_read.asm` | Guest pipe open/read workload | Keep the guest integration fixture. |
| D1119 | `vdmredir_pipe_timeout.asm` | Guest pipe timeout workload | Keep the guest integration fixture. |
| D1120 | `vdmredir_pipe_transact.asm` | Guest named-pipe transaction workload | Keep the guest integration fixture. |
| D1121 | `vdmredir_remote_unavailable.asm` | Guest test for unavailable remote services | Preserve the guest integration fixture and its source identity use. |
| D1122 | `vdmredir_service.asm` | DOS redirector service workload | Keep the guest integration fixture. |
| D1123 | `vdmredir_terminate_check.asm` | Guest verifier for resources after another owner terminates | Preserve the paired integration workload. |
| D1124 | `vdmredir_terminate_owner.asm` | Owner workload paired with the resource verifier | Preserve the paired integration workload. |
| D1125 | `vdmredir_use_enum.asm` | DOS redirector use enumeration workload | Keep the guest integration fixture. |
| D1126 | `vdmredir_use_info.asm` | DOS redirector use information workload | Keep the guest integration fixture. |
| D1127 | `vdmredir_use_lifecycle.asm` | Guest redirector use and release workload | Keep the guest integration fixture. |
| D1128 | `vdmredir_wksta.asm` | Native/guest workstation information workload | Keep the guest integration fixture. |
| D1129 | `vdmredir_wksta_set.asm` | Guest workstation operation workload | Keep the guest integration fixture. |
| D1130 | `verify-ccpu-execution-fixtures.mjs` | Specialized CPU scenarios, targeted bounded cases and original object ownership evidence | Retain the diagnostic entry and the shared unit registrations for NIDDB and DPMI buffer logic. |
| D1131 | `verify-ccpu-linked-image.mjs` | Linked production image, map and baseline comparison | Keep the binary provenance check outside behavioral unit counts. |
| D1132 | `verify-cleanup-identity.mjs` | Real tooling/executable identity and read-only verification | Keep the documented package/tool integration witness. |
| D1133 | `verify-command-performance.mjs` | Timed baseline and candidate sessions on real Console/window routes | Preserve the benchmark entry outside unit delivery. |
| D1134 | `verify-console-contracts.mjs` | Real Console and frontend codepage runs on a private desktop | Preserve the host integration runner. |
| D1135 | `verify-console-graphics-publication.mjs` | Retired duplicated x86/x64 publication runner | Its two checks now use the common host unit selector. |
| D1136 | `verify-console-input-batch.mjs` | Host Console input batching across the product client and guest-facing services | Preserve the integration gate. |
| D1137 | `verify-cpu-contracts.mjs` | ABI negative compiler controls, a native CPU reference and focused behavioral cases | Retain the independent diagnostics and existing dedicated unit registrations. |
| D1138 | `verify-dos-source-contracts.mjs` | Original/source contract checks for DOS paths | Preserve the source audit tool apart from behavioral unit counts. |
| D1139 | `verify-guest-media.mjs` | Extracted guest and runtime package identities | Keep as package verification, separate from host units. |
| D1140 | `verify-host-object-fixtures.mjs` | Shared host unit catalog and opt-in integration profiles | Classify 59 CCPU monitor scenarios and the actual HALT/reset chain as host integration. Require an explicit classification for every exclusion. Register the isolated mouse case. |
| D1141 | `verify-input-source-handoff.mjs` | Actual frontend/Console input-owner handoff scenarios | Keep the live integration runner. |
| D1142 | `verify-keyboard-contracts.mjs` | Retired entry replaced by three shared registrations | Preserve the existing component-owned assertions and common selection. |
| D1143 | `verify-keyboard-controller-pic.cmake` | Original controller/PIC link-map, build profile, and independent runtime assertions | Retain the targeted multi-provider diagnostic. |
| D1144 | `verify-mouse-callback-reentry.mjs` | Bounded callback and input-consumer assertions with controlled registers and input | Move both sources to mvdm-host and run the fixture through the unit catalog. Remove the duplicate Full gate and standalone runner. |
| D1145 | `verify-native-acquisition-interval.mjs` | Static inspection of the native presentation loop and source ordering | Retain the architecture diagnostic apart from behavioral unit counts. |
| D1146 | `verify-native-contracts.mjs` | Native component unit catalog with cross-component diagnostics | Classify the actual WOW/CCPU callback-abort chain as host integration. Require an explicit classification for every non-unit case. |
| D1147 | `verify-native-fixture-exceptions.mjs` | Baseline/candidate exception completion through a native observer | Retain the explicit diagnostic and repeated observed controls. |
| D1148 | `verify-native-frontend.mjs` | AMD64 controller, host input layout and private-desktop frame-failure composition | Preserve the maintained product/integration procedure. |
| D1149 | `verify-native-launcher-abi.mjs` | ABI and live native launcher/image comparison across architectures | Retain the opt-in comparison. Isolated Run16 admission is covered by P117. |
| D1150 | `verify-native-observers.mjs` | Current observer inputs and setup/Console API controls | Retain the independent observer exercise. |
| D1151 | `verify-native-payload-checks.mjs` | Native and selected guest inputs grouped by explicit suite | Preserve the focused integration driver. |
| D1152 | `verify-ntvdm-export-ordinals.mjs` | Published NTVDM export map compared to the ordinal manifest | Retain the binary identity gate. |
| D1153 | `verify-ntvwm-modern-edit-mouse.mjs` | Real native editor and mouse/menu witnesses | Preserve the host integration runner. |
| D1154 | `verify-oemuni-pif-caller.mjs` | Actual OEM code page and short-directory filesystem behavior, including the original 64-byte startup path limit | Keep the opt-in host comparison. Its normal and long-path runs need a suitably located directory and OEM 437. |
| D1155 | `verify-owned-guest-cleanup.mjs` | Real test-package process identity and scoped cleanup | Preserve the tooling integration checks and distinct refusal controls. |
| D1156 | `verify-package-resources.mjs` | Package layout and resource/shadow evidence | Preserve package verification. Existing firmware and environment units own the isolated cases. |
| D1157 | `verify-pe-bindings.mjs` | Exact named import/export checks against built images | Preserve binary composition verification. |
| D1158 | `verify-softpc-object-contract.mjs` | Optional ABI rejection and source/object identity checks for controlled SoftPC providers | Reuse the common build helper to build only named contracts. Keep the positive C cases in the shared unit catalog. |
| D1159 | `verify-startup-modal-observer.mjs` | Private-desktop modal discovery and watchdog ordering | Preserve actual observer integration. |
| D1160 | `verify-system32-package-staging.mjs` | Real package staging ownership and untouched unrelated settings | Preserve tooling integration. |
| D1161 | `verify-test-input-preparation.mjs` | Native helper, real input files, and preparation/refusal outcomes | Preserve tooling integration. |
| D1162 | `verify-twelve-chain-records.mjs` | DOS task identity, return and process observation receipt validation | Preserve the report verifier. |
| D1163 | `verify-win31-mouse-reports.mjs` | Parses paired actual mouse and allocation evidence | Preserve the diagnostic report reader. |
| D1164 | `verify-wow32-client-view-gap.mjs` | Static source and owner comparison for client views | Keep the original diagnostic basis outside unit counts. |
| D1165 | `verify-wow32-dynamic-host-surface.mjs` | Declared dynamic host API surface verification | Keep the source/binary architecture check. |
| D1166 | `verify-wow32-registration-surface.mjs` | Selected registration owners and interfaces | Keep the source architecture check. |
| D1167 | `verify-wow-cleanup-bounds.mjs` | Original baseline, bounded owner shape and selected cleanup diagnostics | Preserve the opt-in comparison with its external baseline. |
| D1168 | `verify-wow-client-view-translation-contract.mjs` | Arithmetic design reference with a source guard and documented historical use | Preserve as design evidence. Its JavaScript arithmetic is not execution coverage of the product. |
| D1169 | `verify-wow-control-boundaries.mjs` | Scoped original control fixtures and separately selected research targets | Preserve opt-in investigations and shared registrations for isolated providers. |
| D1170 | `verify-wow-creation-boundaries.mjs` | Combined original entry/provider checks and actual native creation integration | Preserve the selected integration driver and its bounded diagnostic mode. |
| D1171 | `verify-wow-diagnostic-stage.mjs` | Real isolated staging of diagnostic images with refusal checks | Preserve the staging tool integration. |
| D1172 | `verify-wow-message-capture.mjs` | Actual copy-in/copy-out and early-reply records | Preserve the runtime receipt verifier. |
| D1173 | `verify-wow-message-construction.mjs` | Original construction, transaction, hook and dialog paths with controlled services | Register only the complete transaction fixture in the common unit suite. Reuse the same output assertions and keep explicit construction-only runs. |
| D1174 | `verify-wow-native-query-contract.mjs` | Real native reference queries and object-link ownership proof | Preserve outside the unit catalog. |
| D1175 | `verify-wow-native-slot-group.mjs` | Dispatches selected native slot lifecycle cases and freezes their inputs | Keep the opt-in integration grouping. |
| D1176 | `verify-wow-output-composition.mjs` | Source/composition checks with optional registration evidence | Retain the architecture verifier. |
| D1177 | `verify-wow-print-provider.mjs` | Actual output and cancellation from the native print backend | Keep the isolated host integration. |
| D1178 | `verify-wow-receipts.mjs` | Captured worker/app identity and milestone consistency | Preserve the runtime receipt verifier. |
| D1179 | `verify-wow-recovered-owner-bodies.mjs` | Exact baseline owner/composition and separately selected provider probes | Preserve the opt-in comparison and probe. |
| D1180 | `verify-wow-reply-payload.mjs` | Native controls and recorded real message reply payload | Preserve the host-reference and integration checks. |
| D1181 | `verify-wow-selected-fixtures.mjs` | Dispatches actual WOW lifecycle and native-boundary integration groups | Keep targeted integration selection. |
| D1182 | `verify-wow-spool-profile.mjs` | Fixed guest manifest identity, NE module imports and spool dependency evidence | Keep the package/source check. |
| D1183 | `verify-wow-task-lifecycle.mjs` | Actual WOW, CCPU and host lifecycle effects across providers | Keep integration selectors and specialized diagnostics. |
| D1184 | `verify-wow-user-callback-abi.mjs` | Calls source, original header and linked symbol checks for WOW callback ABI | Preserve ABI composition verification. |
| D1185 | `vga-cursor-registers.asm` | Cursor register state and ordered result through the guest CPU | Keep the generated VGA API integration input. |
| D1186 | `video_direct_vram.asm` | Direct text VRAM writer independent of BIOS output | Keep the direct VRAM guest fixture. |
| D1187 | `video_frame_delivery.asm` | Standalone graphics-to-text guest payload supplied to the frame delivery runner | Preserve the explicitly supplied integration input. |
| D1188 | `video_graphics_vram.asm` | Actual graphics VRAM pixels and a separate window handshake mode | Keep both generated graphics integration profiles. |
| D1189 | `video_int10_writer.asm` | BIOS text writer used as a separate comparison with direct VRAM | Keep the actual guest BIOS workload. |
| D1190 | `video7_mode_flags.asm` | Guest Video7 BIOS and driver flags with default and all-mode builds | Keep both integration profiles. |
| D1191 | `win101_install_write_guard.c` | Win1.01 install guard and base input for the Win3.1 diagnostic variant | Preserve the existing diagnostic build and isolated setup scope. |
| D1192 | `win101_mouse_driver_guest.asm` | Assembled add-on test harness with controlled mouse services in DOS | Keep the actual guest integration input. |
| D1193 | `win101_mouse_driver_real.asm` | Real-mode mouse driver guest harness | Keep the distinct add-on integration input. |
| D1194 | `win101_mouse_window_probe.c` | Frontend-thread input and frame observations in a private runtime | Move to Win1.01 mouse integration and keep the native observer target. |
| D1195 | `win101_palette_trace.c` | Palette instrumentation built into the diagnostic worker and observer controls | Preserve both production-independent diagnostic consumers. |
| D1196 | `win101_repeat.bat` | Two Win1.01 starts and an actual DOS return in a prepared runtime | Move to Win1.01 mouse integration with the same bytes. |
| D1197 | `win101_return.bat` | Win1.01 return to an independent DOS command | Move beside the repeated-run workload with the same bytes. |
| D1198 | `win16_caret_probe.asm` | Actual Win16 caret state, position and cleanup | Keep the guest shell/hook integration input. |
| D1199 | `win16_clipboard_probe.asm` | Guest clipboard transfer and native peer observation | Keep the guest integration workload and stage requirements. |
| D1200 | `win16_clipreject_probe.asm` | Win16 clipboard format, rejection and ownership variants | Preserve the format-specific guest builds. |
| D1201 | `win16_common_dialog_probe.asm` | Actual common-dialog operations across normal and benchmark consumers | Preserve the shared guest integration input. |
| D1202 | `win16_controls_probe.asm` | Win16 control API smoke workload | Keep the generated guest API fixture. |
| D1203 | `win16_dc_probe.asm` | Actual Win16 GDI device-context transitions | Keep the integration workload and its host observations. |
| D1204 | `win16_ddeml_init_probe.asm` | Real Win16 DDEML initialization | Keep the Win16 fixture target. |
| D1205 | `win16_ddeml_register_probe.asm` | Win16 DDEML registration and self-callback comparison | Keep both declared guest targets. |
| D1206 | `win16_ddeml_window_word_probe.asm` | DDEML window word and callback comparison | Keep both declared guest targets. |
| D1207 | `win16_dialog_probe.asm` | Real Win16 dialog and owner witnesses | Preserve the live guest input. |
| D1208 | `win16_directory_probe.asm` | Manually assembled Win16 directory API probe received as an explicit fixture | Preserve the reproducible guest input. |
| D1209 | `win16_discovery_probe.asm` | Discovery of the real peer process from a Win16 fixture | Preserve the paired boundary workload. |
| D1210 | `win16_gdi_output.asm` | Guest GDI output fields and real host delivery | Preserve the guest output contract workload. |
| D1211 | `win16_generic_probe.asm` | Actual Win16 thunk calls and the FORCEDOS dual-image variants | Preserve the shared guest assembly. |
| D1212 | `win16_hook_probe.asm` | Hook entry and cleanup with a separate retained hook mode | Keep the live guest variants. |
| D1213 | `win16_idle_probe.asm` | Real guest idle and completion behavior | Keep the guest integration target. |
| D1214 | `win16_keyboard_probe.asm` | Historical keyboard workload selected by the current shell/hook runner | Keep the explicit guest integration case. |
| D1215 | `win16_media_probe.asm` | Actual Win16 media capability and guest audio output | Keep the selected guest audio input. |
| D1216 | `win16_message_probe.asm` | Guest/native message exchange and its paired host witness | Keep the actual interaction workload. |
| D1217 | `win16_multimedia_timer_library.asm` | Win16 callback library loaded by the native timer fixture | Preserve the paired guest input. |
| D1218 | `win16_multimedia_timer_probe.asm` | Real multimedia timer operations and separate load-only variants | Keep the declared guest timer profiles. |
| D1219 | `win16_native_launch_probe.asm` | Independently assembled Win16-to-native launch witness | Keep the explicit runtime input. |
| D1220 | `win16_native_modal_probe.asm` | Win16 half of the actual modal comparison | Keep the paired runtime input. |
| D1221 | `win16_optical_probe.asm` | Guest optical path with independently built drive choices | Preserve the actual device workloads. |
| D1222 | `win16_print_probe.asm` | Win16 printing API and host completion evidence | Keep the guest integration workload. |
| D1223 | `win16_printdlg_cancel_probe.asm` | Real cancellation branch selected by the print-dialog runner | Keep the distinct guest input. |
| D1224 | `win16_printdlg_default_probe.asm` | Print-dialog default path selected by the print-dialog runner | Keep the distinct guest input. |
| D1225 | `win16_raw_spool_probe.asm` | Guest spooler profile and expected OPENJOB failure | Keep the actual guest contract. |
| D1226 | `win16_shell_probe.asm` | Win16 shell open and companion child variants | Keep both real guest workloads. |
| D1227 | `win16_timer_probe.asm` | Win16 USER timer milestones with an actual guest exit | Keep separate from the multimedia timer workload. |
| D1228 | `win16_toolhelp_probe.asm` | ToolHelp enumeration and real callback witness | Keep the guest service workload. |
| D1229 | `win16_window_word_probe.asm` | Win16 window word read/write observations | Keep the actual guest integration input. |
| D1230 | `win16_winsock_async_probe.asm` | Guest asynchronous socket service and completion | Keep the guest service workload. |
| D1231 | `win16_winsock_probe.asm` | Synchronous guest socket service and cleanup | Keep separate from the asynchronous workload. |
| D1232 | `win31_audio.inc` | Shared WAV/MIDI handshake and guest result writer | Keep the startup probe's shared audio implementation. |
| D1233 | `win31_console_api_trace.c` | Observed native Console API calls and completion | Keep the actual Console diagnostic target. |
| D1234 | `win31_console_trace.c` | Win3.1 instrumented worker and native observer controls | Keep both diagnostic consumers. |
| D1235 | `win31_dos_pair.asm` | Two real DOS guests independently witness each other before exit | Preserve role-specific generated inputs. |
| D1236 | `win31_dosonly_contract.asm` | Guest-visible DOSONLY setting | Preserve the profile integration workload. |
| D1237 | `win31_fullscreen_key.asm` | Actual text screen and keyboard state for fullscreen transition | Preserve the live guest input. |
| D1238 | `win31_midi_warning.inc` | Controls acknowledgement of the matching guest MIDI warning | Keep the shared startup/audio input. |
| D1239 | `win31_mouse_callback_context.asm` | Real-mode/guest mouse register and callback context | Preserve the add-on integration workload. |
| D1240 | `win31_mouse_dosalloc_probe.asm` | Actual guest mouse allocation and free | Preserve the add-on integration workload. |
| D1241 | `win31_mouse_driver_guest.asm` | Guest driver with controlled services, including reentry and prior protected-mode owner profiles | Preserve the three guest fixture builds. |
| D1242 | `win31_mouse_driver_real.asm` | Actual mouse requests from a DOS guest | Preserve the separate real-mode workload. |
| D1243 | `win31_mouse_prior_owner_probe.asm` | Guest prior callback continues working after install and cleanup | Preserve the add-on integration workload. |
| D1244 | `win31_mouse_swap_probe.asm` | Guest mouse pointer and callback swap/restore | Preserve the add-on integration workload. |
| D1245 | `win31_mouse_vm_child.asm` | Guest child callback state and owner record | Preserve the paired add-on workload. |
| D1246 | `win31_mouse_windows_probe.asm` | Real Win3.1 mouse visibility and provider interaction | Preserve the add-on integration workload. |
| D1247 | `win31_probe_paths.c` | Native selected path fixture for Win3.1/Win95 preparation | Keep the diagnostic build target. |
| D1248 | `win31_setup_write_guard.c` | Win3.1 setup variant sharing the Win1.01 guard | Keep the explicit isolated diagnostic. |
| D1249 | `win31_startup_contract.asm` | Shared actual startup, fullscreen, input and audio guest probe | Preserve existing profiles and shared exit evidence. |
| D1250 | `win31_vm_input_child.c` | Manual Win3.1 native child and real-input receipt | Keep the independent input diagnostic. |
| D1251 | `win31_vm_input_route.asm` | Manual guest input provider boundary witness | Preserve the diagnostic replay input. |
| D1252 | `win31_vm_keyboard_decode.c` | Ordinary key, Pause and Break are already covered by lib-nxvm; native right Ctrl still needs a direct assertion | Move only the right-Ctrl transition check into project-owned x86/x64 lib-nxvm test registration. |
| D1253 | `win31_vm_paste_child.asm` | Manual guest paste-copy and completion witness | Preserve the diagnostic replay input. |
| D1254 | `win31_vm_paste_route.asm` | Independent manual guest VKD paste-ownership witness | Preserve the paired diagnostic input. |
| D1255 | `win31_vm_unread_input_child.c` | Documented manual child used to observe unread-input handback | Preserve the distinct private-runtime diagnostic. |
| D1256 | `win31_vxd_trace_probe.asm` | Guest route witness for the add-on trace build | Preserve the test target. |
| D1257 | `win95_bootlogo_probe.c` | Guest PE boot-logo display control built by the Win95 fixture family | Preserve the integration workload. |
| D1258 | `win95_bootlogo_snapshot.c` | Actual Win95 frame snapshot used by the native observer | Preserve the boot-animation witness. |
| D1259 | `win95_dos_restart_probe.c` | Guest PE restart outcome and actual volume reporting | Preserve the Win95 restart fixture. |
| D1260 | `win95_filetime_probe.asm` | Explicitly assembled timestamp comparison for Win95 LFN | Preserve the guest workload documented by the LFN suite. |
| D1261 | `win95_ios_device_probe.asm` | Manual guest device-control comparison | Preserve the investigation input outside the maintained unit count. |
| D1262 | `win95_ios_file_io.inc` | Independent manual file-I/O fragment for the Win95 setup diagnostic | Preserve the original reproduction input. |
| D1263 | `win95_loader_probe.c` | Guest loader phase workload built by the Win95 fixture family | Preserve the integration case. |
| D1264 | `win95_menu_probe.c` | Guest Start menu and response observations in the Win95 fixture family | Preserve the integration workload. |
| D1265 | `win95_mouse_click_probe.c` | Guest mouse click witness built by the Win95 fixture family | Preserve the integration workload. |
| D1266 | `win95_prompt_environment.asm` | Detached prompt probe hardcoded to a historic installation path | Remove the retired manual pair with no current runner. |
| D1267 | `win95_prompt_environment.inc` | Guest launch fragment used only with the retired prompt diagnostic | Remove with D1266. |
| D1268 | `win95-bootlogo-sampling.mjs` | Interprets actual worker frame samples and palette phases | Keep the actual Win95 boot-logo integration provider. |
| D1269 | `window_frame_observation.h` | Shared frame observation helper moved with P115 | Record its existing test-support location at this DIR position. |
| D1270 | `window_inspector.cs` | Native window observer consumed by the shared private-desktop helpers | Preserve its existing integration build. |
| D1271 | `window_run_notepad.c` | Real host window-input diagnostic with independent output evidence | Preserve the optional manual observation. |
| D1272 | `window_surface_snapshot.c` | Native surface sampling from a privately owned session | Preserve the integration observer target. |
| D1273 | `window_text_geometry_probe.c` | Manual text geometry reference used in independent observer comparisons | Preserve the explicit diagnostic, separate from guest screen assertions. |
| D1274 | `window-mouse.asm` | Actual guest pointer motion and release evidence selected by the window mouse suite | Preserve the generated guest integration input. |
| D1275 | `worker_exit_trace.h` | Shared provider for the explicit worker exit diagnostic build | Preserve the diagnostic input. |
| D1276 | `worker_memory_watch.c` | Exact worker-instance memory observation for archived studies | Preserve the manual diagnostic input outside default units. |
| D1277 | `worker_pdb_trace.h` | Shared provider for the explicit worker identity trace build | Preserve the diagnostic input. |
| D1278 | `worker_performance.c` | Archived worker measurement accumulator used by the recorded T491 study | Preserve the historical benchmark companion. The retired producer is not a delivery dependency. |
| D1279 | `worker_performance.h` | Interface shared by the archived recorder and its measurements | Preserve with the recorder. |
| D1280 | `worker_performance_test.c` | Manual measurement overhead, overflow and queue accounting controls | Preserve the archived benchmark workload. The maintained queue assertions run under compat independently. |
| D1281 | `worker_thread_snapshot.c` | Manual worker thread, wait chain and register receipt | Preserve historical diagnostic for explicit troubleshooting. |
| D1282 | `worker_window_snapshot.c` | Worker-owned windows plus live process identity | Keep native fixture build for host diagnostics. |
| D1283 | `wow_attach_failure_marker.inc` | Marks failure in controlled DLL attach image | Keep diagnostic input of the WOW32 attach-failure build. |
| D1284 | `wow_button_focus_service_probe.c` | Native focus and button service research executable | Keep explicit control-build diagnostic. |
| D1285 | `wow_callback_abort_provider.c` | Builds a controlled WOW DLL abort provider | Keep diagnostic DLL variant reused by the callback build path. |
| D1286 | `wow_callback_cost_data.h` | Callback-counter data shared by instrumentation and latency runner | Keep performance fixture ABI. |
| D1287 | `wow_callback_cost_dispatch.h` | Dispatch source for the instrumented callback build | Keep shared latency test input. |
| D1288 | `wow_callback_cost_fixture.c` | Guest runner collects callback timing | Keep performance fixture. |
| D1289 | `wow_callback_cost_instrument.h` | Timing hooks used by the real callback cost variant | Keep performance fixture. |
| D1290 | `wow_callback_cost_probe.h` | Probe-side callback snapshot reader | Keep shared reader in latency scenarios. |
| D1291 | `wow_caret_native_observer.c` | Reads caret state from the real host window | Keep shell-hook integration sidecar. |
| D1292 | `wow_clipboard_native_bridge.c` | Transfers data through the real Windows clipboard | Keep clipboard integration fixture. |
| D1293 | `wow_common_dialog_identity.c` | Observes native dialog lifetime through real GUI APIs | Keep message-fixture host control. |
| D1294 | `wow_common_dialog_identity_reuse.c` | Manual native dialog handle-reuse observation | Keep diagnostic with explicit live GUI scope. |
| D1295 | `wow_common_return_diagnostic.h` | Captures common dialog return path in debug build | Keep diagnostic CMake input. |
| D1296 | `wow_cross_worker_probe.c` | Coordinates a pair of installed WOW workers | Keep cross-worker message integration. |
| D1297 | `wow_dde_native_contract.c` | Exercises native DDE provider through paired host endpoints | Keep host reference in the message fixture build. |
| D1298 | `wow_discovery_peer.c` | Discovers a guest/host window owner | Keep Win16 boundary integration peer. |
| D1299 | `wow_exception_observer.c` | Reports actual fixture terminal and exception events | Keep shared integration observer. |
| D1300 | `wow_generic_callback_probe.c` | Win16 game path crosses the native generic thunk boundary | Keep live gameplay sidecar. |
| D1301 | `wow_generic_helper_test.c` | Original callpr32 cdecl, stdcall, register, nested call and exception behavior | Move to mvdm-host x86 and register default unit. |
| D1302 | `wow_generic_thunk_test.c` | Original WOW thunk argument count/order and call-frame handling | Move to mvdm-host and run with original function projection and assembly helper. |
| D1303 | `wow_graph_cost_fixture.c` | Measures actual WOW graph traversal cost | Keep performance fixture. |
| D1304 | `wow_graph_cost_instrument.h` | Builds the graph-only instrumentation control | Keep performance fixture. |
| D1305 | `wow_idle_tasks_probe.c` | Starts task pair on a real desktop | Keep dynamically referenced idle host integration fixture. |
| D1306 | `wow_idle_workers_probe.c` | Starts distinct WOW workers on a real desktop | Keep dynamically referenced idle host integration fixture. |
| D1307 | `wow_initial_environment_trace.c` | Alternate worker build observes initial environment | Keep product build diagnostics. |
| D1308 | `wow_message_capture_control.c` | Native capture behavior control for message tracing | Keep standalone diagnostic. |
| D1309 | `wow_message_construction_fixture.c` | Construction and transaction tests against original WOW program objects | Already moved into mvdm-host and adopted by default in P120. |
| D1310 | `wow_message_peer.c` | Native peer sends messages to guest windows | Keep message integration. |
| D1311 | `wow_message_transaction_provider.c` | Alternate WOW DLL records transactions | Keep diagnostic build provider. |
| D1312 | `wow_mine_gameplay_probe.c` | Real Win16 game window evidence | Keep integration fixture. |
| D1313 | `wow_mine_latency_probe.c` | Gameplay plus callback latency samples | Keep performance fixture. |
| D1314 | `wow_mine_native_cost_control.c` | Real native game-window timing baseline | Keep performance reference. |
| D1315 | `wow_multi_dialog_probe.c` | Observes multiple live host windows | Keep diagnostic UI fixture. |
| D1316 | `wow_native_capture_reacquire_fixture.c` | Native mouse capture transitions across actual windows | Keep host reference. |
| D1317 | `wow_native_chain_capture_fixture.c` | Native capture chaining across windows | Keep host reference. |
| D1318 | `wow_native_common_dialog_reference.c` | Native common-dialog reference behavior | Keep comparison outside the product unit gate. |
| D1319 | `wow_native_modal_probe.c` | Actual native modal-loop observations | Keep integration reference. |
| D1320 | `wow_native_pc_sample.c` | Samples live host execution for performance comparison | Keep diagnostic performance input. |
| D1321 | `wow_native_query_contract.c` | Current system query-service ABI control | Keep native reference outside the product unit gate. |
| D1322 | `wow_native_queue_order_reference.c` | Measures native message order in actual windows | Keep host reference. |
| D1323 | `wow_observer_cost.h` | Shared observer latency structures | Keep performance fixture header. |
| D1324 | `wow_observer_cost_fixture.c` | Real observation baseline with timing | Keep performance reference. |
| D1325 | `wow_ole_descriptor_roundtrip.c` | Actual shell/event probe roundtrip input | Keep Win16 shell integration helper. |
| D1326 | `wow_page_cost_data.h` | Shared page-operation evidence structure | Keep performance fixture. |
| D1327 | `wow_page_cost_fixture.c` | Records page cost from instrumented worker | Keep performance fixture. |
| D1328 | `wow_page_cost_instrument.h` | Worker variant records page operation time | Keep build-time performance instrumentation. |
| D1329 | `wow_page_cost_probe.h` | Shared page timing collection | Keep reader used by latency fixtures. |
| D1330 | `wow_pending_send_native_control.c` | Native outstanding-send reference with live HWNDs | Keep message test control. |
| D1331 | `wow_print_provider_probe.c` | Live WOW printing provider boundary | Keep targeted host integration. |
| D1332 | `wow_probe_thread_snapshot.h` | Thread observation shared with maintained WOW performance probe | Keep shared diagnostic header. |
| D1333 | `wow_reply_payload_control.c` | Live reply-payload lifetime reference | Keep targeted message diagnostic. |
| D1334 | `wow_reply_payload_lifetime.h` | Shared reply-payload wire structures | Keep message integration support. |
| D1335 | `wow_shared_launch_test.c` | Manual multi-worker Run16/WOW lifecycle experiment | Preserve historical diagnostic and keep outside default units. |
| D1336 | `wow_shell_callback_probe.c` | Host SHELL32 and WOW adapter comparison | Keep existing native contract classifications. |
| D1337 | `wow_shell_exception_provider.c` | Controlled DLL provider for native shell failure | Keep diagnostic provider. |
| D1338 | `wow_sol_gameplay_probe.c` | Actual Solitaire desktop interaction | Keep dynamically built game integration. |
| D1339 | `wow_sol_geometry.h` | Geometry scoring helper for the Solitaire probe | Keep in fixture support. |
| D1340 | `wow_sol_geometry_test.c` | Checks test-owned Solitaire observation scoring | Retain as a diagnostic self-check, outside component assertions. |
| D1341 | `wow_sol_options_probe.c` | Actual Solitaire options dialog observation | Keep guest integration called by Full. |
| D1342 | `wow_startup_failure_provider.c` | Controlled DLL startup failure provider | Keep diagnostic provider. |
| D1343 | `wow_startup_fault_test.c` | Manual WOW startup cleanup and relaunch experiment | Keep historical controlled scenario separate from default unit gate. |
| D1344 | `wow_thread_exit_trace.c` | Alternate worker image records thread-exit phases | Keep test product-build diagnostic. |
| D1345 | `wow_thread_snapshot_probe.c` | Reads live worker thread identity | Keep historical diagnostic and shared implementation consumer. |
| D1346 | `wow_unload_marker.inc` | Marks DLL unload in controlled build | Keep attach-failure diagnostic input. |
| D1347 | `wow_window_death_query_control.c` | Live window-lifetime comparison | Keep manual host reference outside default units. |
| D1348 | `wow_window_sizing_diagnostic.h` | Alternate DLL records actual window-sizing calls | Keep diagnostic build input. |
| D1349 | `wow_winsock_provider_probe.c` | Host socket outcome at WOW provider boundary | Keep standalone native boundary fixture. |
| D1350 | `wow_write_lifecycle_probe.c` | Actual guest Write open and close lifecycle | Keep dynamically built guest fixture. |
| D1351 | `wow-mine-session.mjs` | Shared game-launch/setup procedure | Keep common setup of existing integration entries. |
| D1352 | `xms_block_boundaries.asm` | Guest XMS block boundary workload | Keep test guest input. |
| D1353 | `xms_capability.asm` | Guest XMS capability and memory transition workload | Keep integration input. |
| D1354 | `xms_invalid_transport.asm` | Guest malformed transport control and result | Keep integration input. |
| D1355 | `xms_repeat.bat` | Repeats guest XMS workload in the same test session | Keep integration workload. |
| D1356 | `xms_umb_driver.asm` | Guest UMB test driver with selected build variants | Keep integration input. |
| D1357 | `xms_worker_reuse.c` | Manual worker-reuse comparison from XMS investigation | Keep historical integration diagnostic. |
| D1358 | `console_api_late_fixture.c` | Late console API fixture for observer contracts | Keep fixture tied to existing observer contract. |
| D1359 | `console_trace_fixture.c` | Native console trace marker fixture | Keep shared observer contract input. |
| D1360 | `install_guard_fixture.c` | Observes installation guard behavior through actual host objects | Keep observer contract input. |
| D1361 | `keyboard-profile.pif` | DOS keyboard profile used by preparation script | Keep guest integration data. |
| D1362 | `memory-profile.pif` | Shared memory and guest-drive launch profile | Keep guest integration data. |
| D1363 | `mouse_callback_reentry.c` | Mouse callback transition executed with fixture providers | Already moved under mvdm-host base/keymouse. |
| D1364 | `mouse_consume_reentry.c` | Host mouse consume path and reentry guard | Already moved under mvdm-host host/src. |
| D1365 | `nt31-profile.pif` | PIF data for native payload contract | Keep payload fixture. |
| D1366 | `palette_trace_fixture.c` | Palette trace expected by observer contracts | Keep observer contract input. |
| D1367 | `standard-profile.pif` | Shared PIF for the DOS payload and mixed batch paths | Keep guest integration data. |
| D1368 | `CMakeLists.txt` | Standalone VGA test graph duplicated maintained fixture graph | Replace with targets in the common build. |
| D1369 | `contract.c` | Original VGA mode choice, stride, wrapping and invalidation | Move under mvdm-host base/video and register both architectures. |
| D1370 | `run.cmd` | Standalone VGA build and test command | Remove after wiring the default fixtures. |
| D1371 | `tick.c` | Graphics cadence assertions against the same tick body | Keep missing cadence, palette, cursor and paint assertions in the maintained host fixture. |
| D1372 | `environment_projection_fixture.c` | Original BASE VDM environment construction, validation and release | Move to non-mvdm client and adopt default unit gate. Remove tests of lower-level PEB mechanics from this fixture. |
| D1373 | `ntuser_chartran_fixture.c` | Original character conversion allocation, truncation and codepage edges | Merge unique assertions into maintained non-mvdm RTL unit. |
| D1374 | `rtl_x86_fixture.c` | Original RTL geometry, arithmetic and environment entry points | Move under non-mvdm RTL and register complete original x86 profile. |
| D1375 | `user_declarations.c` | Compatibility header compiles with both include spellings and correct field shape | Move to compat with the existing compile-only guard. |
| D1376 | `broker_bootstrap_test.c` | Frontend bootstrap crosses broker/transport boundary | Keep fixture invoked by product integration lane. |
| D1377 | `frontend_request_client_test.c` | Client requests cross live server connection | Keep existing integration transport coverage. |
| D1378 | `run16_launch_options_test.c` | Run16 command-tail parsing and wait flags | Register default run16-exe unit. |
| D1379 | `guest_memory_provider.h` | Shared fixture data provider for guest address owners | Keep support under test/support. |
| D1380 | `verify-host-mirror-diffs.mjs` | Repository mirror conformance script | Keep repository governance target. |
| D1381 | `verify-library-build-boundary.mjs` | Checks cross-library build boundaries | Keep repository governance target. |
| D1382 | `verify-build-tools.mjs` | Deterministic build-tool and command invariants | Keep test tool scope. |
| D1383 | `worker_input_watch_test.c` | Worker input-watcher ownership and synchronization | Run through the default worker-base unit gate, with eight ownership cycles and one bounded stale-readiness check. |
| D1384 | `worker_task_observation_test.c` | Worker outbox and copied event order | Keep already registered worker-base unit. |
| D1385 | `wow_dll_entry_boolean_fixture.c` | WOW32 DLL entry reports correct Boolean result | Keep existing default ABI unit. |
| D1386 | `wow_dll_loader_fixture.c` | Load and unload controlled entry provider | Keep existing default ABI unit. |
| D1387 | `wow_dll_loader_provider.c` | Fixture DLL for loader attach state | Keep shared ABI fixture provider. |
| D1388 | `wow_control_fnid_fixture.c` | WOW32 control/client FNID binding behavior | Run through the default WOW32 unit gate using a controlled HWND provider. |
| D1389 | `wow_task_close_result_fixture.c` | Close ticket identity and cleanup error handling | Register controlled and ordinary outcomes in the default WOW32 unit suite. |
