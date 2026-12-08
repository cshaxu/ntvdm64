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
| D0003 | `adapter-basesrv/verify-original-guest-contracts.mjs` | Explicit classifier and lifecycle controls with verified guest archive inputs | Retain as media-dependent integration. Both use the existing shared archive helper. |
| D0004 | `adapter-mvdm-host-out/nt_thread_alert_compat_fixture.c` | `thread-lifecycle / nt-thread-alert-fixture` uses Windows NTDLL | Host reference moved to `observation/nt_thread_alert_compat_fixture.c`. |
| D0005 | `adapter-mvdm-host-out/thread_start_module_fixture.c` | DLL input of D0006, checks native DLL startup and ownership inheritance | Move to `integration/thread_start_module_fixture.c`. No separate case added. |
| D0006 | `adapter-mvdm-host-out/thread_start_session_fixture.c` | `thread-lifecycle / thread-start-session-fixture` uses the NTVDM session, original host thread exit, and redirector DLL | Move to `integration/thread_start_session_fixture.c`. D0006a extracts generic initialization and argument rules. The session test keeps ownership handoff, rollback, native join, DLL and original-exit behavior. |
| D0006a | D0006 split | Compat thread startup over lib-win32 | `compat/thread_start_test.c` verifies uninitialized state, repeated initialization and invalid argument precedence. |
| D0007 | `adapter-mvdm-host-out/basesrv/t394_s4_command_scalar_state_fixture.c` | `command-directory / ntvdm-command-directory-test`, mvdm-host DEM | Move to `mvdm-host/dos/dem/command_directory_test.c`. Use inward Compat context with a bounded copy seam. Preserve live far-pointer reads, invalid reads, owner isolation and epoch invalidation. |
| D0008 | `adapter-mvdm-host-out/monitor/t291_s3_wow_task_frame_fixture.c` | `wow-task-frame` only built a test-only link of the unused `mvdm_wow_task_frame.c` | Delete the fixture and target. Original `wcall16.c` frame behavior remains covered by `wow-extension-contracts`. |
| D0009 | `adapter-mvdm-host-out/softpc/t365_s2_dem_file_lifecycle_lease_fixture.c` | `dem-file-lifecycle` called fixture-owned Windows file APIs and common memory leases | Delete the fixture and target. There was no DEM call. `guest-memory` keeps address translation, bounds and lease commit/discard coverage. |
| D0010 | `adapter-mvdm-host-out/win32/t280_s9_dem_declaration_fixture.c` | `dem-declarations`, mvdm-host DOS data declarations | Move to `mvdm-host/dos/dem/dem_declarations_test.c`. Correct the obsolete DOSWOWDATA size assertion using the current host declaration and guest initializer, and check field offsets. Track as compile-only. |
| D0011 | `adapter-mvdm-host-out/wow/bitmap-native-fixture.h` | Overrides allocation and native resource lookup for the selected `clres.c` conversion code in D0017 | Move alongside D0017 under `integration/wow-bitmap`. Shared input, no separate case. |
| D0012 | `adapter-mvdm-host-out/wow/draw-state-failure.h` | Redirects three GDI providers in the original draw-state composition | Keep its selection-failure seam for scratch bitmap replacement requested by original DrawState and its allocation counters for the benchmark. D0012a owns initial Compat allocation failure. |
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
