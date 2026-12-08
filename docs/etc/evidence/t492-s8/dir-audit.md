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
| D0006 | `adapter-mvdm-host-out/thread_start_session_fixture.c` | `thread-lifecycle / thread-start-session-fixture` uses the NTVDM session, original host thread exit, and redirector DLL | Move to `integration/thread_start_session_fixture.c`. Follow-up remains to extract the generic thread-wrapper assertions while keeping the native join, DLL and original-exit handoffs here. |
| D0007 | `adapter-mvdm-host-out/basesrv/t394_s4_command_scalar_state_fixture.c` | `command-directory / ntvdm-command-directory-test`, mvdm-host DEM | Move to `mvdm-host/dos/dem/command_directory_test.c`. Use inward Compat context with a bounded copy seam. Preserve live far-pointer reads, invalid reads, owner isolation and epoch invalidation. |
| D0008 | `adapter-mvdm-host-out/monitor/t291_s3_wow_task_frame_fixture.c` | `wow-task-frame` only built a test-only link of the unused `mvdm_wow_task_frame.c` | Delete the fixture and target. Original `wcall16.c` frame behavior remains covered by `wow-extension-contracts`. |
| D0009 | `adapter-mvdm-host-out/softpc/t365_s2_dem_file_lifecycle_lease_fixture.c` | `dem-file-lifecycle` called fixture-owned Windows file APIs and common memory leases | Delete the fixture and target. There was no DEM call. `guest-memory` keeps address translation, bounds and lease commit/discard coverage. |
| D0010 | `adapter-mvdm-host-out/win32/t280_s9_dem_declaration_fixture.c` | `dem-declarations`, mvdm-host DOS data declarations | Move to `mvdm-host/dos/dem/dem_declarations_test.c`. Correct the obsolete DOSWOWDATA size assertion using the current host declaration and guest initializer, and check field offsets. Track as compile-only. |
