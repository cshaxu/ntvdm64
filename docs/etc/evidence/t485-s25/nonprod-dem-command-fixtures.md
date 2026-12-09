# S25 retired DEM and COMMAND fixtures

The 25 files below were tracked under `test/integration/fixtures` at
`e88c90e96`. No CMake target, test or build script, workflow, or production
consumer refers to them by their source or historical executable names.
Every file depends on at least one removed private header. The exact include
spellings yield 17 absent paths across the set, including four old
COMMAND/session/CPU seams. Historical T230–T236 receipts still describe the
old harnesses at their recorded revisions.

The replacement column identifies current entrypoints or retained evidence.
A related test does not imply an identical assertion or a new run. Old
callback state, shim identity, and no-WOW policy checks have no current XP
equivalent. Remaining narrow guest behavior gaps are identified explicitly.

| Retired fixture | Former assertion | Current XP owner and evidence |
| --- | --- | --- |
| `t230_s10_demdisp_direct_import_fixture.c` | 73 non-null DEM slots, V86 kernel address registration, old no-op slots | The linked `demdisp.obj` table now has 75 slots. The existing DEM directory fixture checks every populated slot, V86 address registration, the fast-I/O fallback, and the XP LFN and DOS-variable handlers. |
| `t230_s2_demhndl_direct_import_fixture.c` | Handled file read/write/seek, time, commit, bad handles, pipe behavior and old fast-I/O buffer seam | `guest-dem` builds real DOS D33 for read/write/seek/commit. The current Full COMMAND stream/EOF cases exercise real pipes. The imported-monitor fast read route is superseded by the selected XP fallback. Exact extended-error registers for this old fake host-handle context are not replicated. |
| `t230_s3_demfile_direct_import_fixture.c` | DEM create/open/chmod/path check/rename/delete/new and carry | Real DOS D33 checks create/open/chmod/rename/delete and error translation. The Full LFN gate additionally checks real DOS/WOW create/open/rename/delete and missing entries. Stubbed host-handle-token expectations retire with the shim. |
| `t230_s4_demdir_direct_import_fixture.c` | DEM directory create/change/current query/remove | Real DOS D33 checks directory create/remove. The current projected directory test checks guest CDS lookup, ownership and lifetime. These tests do not exercise the old fixture's current-directory BOP input bytes directly. |
| `t230_s5_demsrch_fcb_direct_import_fixture.c` | Handle and FCB search, FCB create/open/read/write/rename/delete | `verify-dem-fcb-guest.ps1` owns real FCB first/next/exhaustion/missing, `verify-dem-directory-reset.ps1` owns original search/resume, and real D33 owns FCB open/read/close. FCB-specific write/rename/delete result cases are distinct and are not asserted by these replacements. |
| `t230_s6_demgset_direct_import_fixture.c` | Drive, date/time, DTA, DPB and enumeration through mock providers | The FCB guest probe sets DTA and reads actual results; current directory/reset tests and OEM file witnesses cover wildcard search and host-volume naming. Simulated date/time writes and exact DPB return cells are not covered by those witnesses. |
| `t230_s7_demdasd_ioctl_direct_import_fixture.c` | Legacy direct CPU shape, IOCTL result, no attached absolute-media error | The project retains the original no-attached-media capability boundary in the [disk closure](../m0-t420-s28-disks-capability-closure.md). The test's old CPU bridge shape is retired. This does not assert raw-volume success, or a new no-media execution. |
| `t230_s8_demerror_lock_direct_import_fixture.c` | Old Unicode facade, saved hard-error registers, retry, lock/unlock | `rtl-counted-oem` checks current RTL string behavior and D33 checks actual lock/unlock. Exact DOS hard-error register save/restore/retry is separate from a host dialog test and is not asserted by these witnesses. |
| `t230_s9_demmisc_direct_import_fixture.c` | Dummy DOS payload load, host adapter trace/debug/SCS event and error-dialog seams | Full `guest-media` and real COMMAND startup use the original archive, with real DOS and WOW launch in the current package. Dummy DOS bytes and the removed mock debug/host event counters are not transferred. |
| `t231_s10_command_native_session_fixture.c` | Private v2 COMMAND BOP session entry, event recognition and old fallback exclusion | `cmd-svc-probe` links original `cmddisp.obj` and exercises the 17 selected entrypoints. Full `Console-17` and `Window-17` exercise real COMMAND. The old v1/v2 machine bridge ownership assertion no longer applies. |
| `t231_s2_command_misc_direct_import_fixture.c` | COMSPEC, directory and old dialog return adapter | `test/ntvdm-exe/command/verify-commands.ps1` covers current COMSPEC and guest-launch bindings. The current command-directory test covers live CDS resolution. The old direct COMSPEC/DIR BOP register shape is narrower than those two boundary tests. |
| `t231_s3_command_misc_registration_fixture.c` | Mock CMDINFO/session registration and SaveWorld no-op | `cmd-svc-probe` checks real dispatcher routing. `test/ntvdm-exe/command/verify-commands.ps1` and the current command-directory test exercise production guest scalar/pointer bindings and owner retirement. The dead mock session struct is not an XP ABI contract. |
| `t231_s4_command_console_keyboard_direct_fixture.c` | Console setup, standard output/pipe ownership and private keyboard registry | `verify-commands.ps1` and Full real COMMAND stream/EOF tests cover standard-handle propagation. The Keyboard case in the current shadow-reader runner and Full `keyb-tsr-exit` exercise keyboard provisioning and guest retirement. |
| `t231_s5_command_config_direct_fixture.c` | Legacy start configuration/autoexec and staged bootstrap rejection | Current `oemuni-config-path-fixture`, `verify-oemuni-pif-caller.ps1`, and Windows profile-generation/startup tests cover the actual config providers. The old adapter's 64-byte bootstrap setter and injected terminal branch have no current consumer. |
| `t231_s5_command_init_environment_direct_fixture.c` | Guest init environment capacity, exclusions and repeat/no-op | `command_environment_trace.c` instruments actual `cmdGetInitEnvironment`. Current command capture and launch checks prove guest/host environment transport and invalid exits. Exact old staged probe contents are not inferred from Full startup. |
| `t231_s5_command_start_info_direct_fixture.c` | DOS session ID in AL, preserving AH | `cmd-svc-probe` verifies real dispatcher ownership for GetStartInfo. It does not verify the two AL/AH register values explicitly. |
| `t231_s6_command_check_binary_direct_fixture.c` | NTSTATUS/OEM conversion and SCS register/tail projection | Current RTL and OEM fixtures plus `cmd-tail-fixture` cover conversions and command tails. Full native/external/wrong-version cases check actual routing. Exact old SCS shape is not inferred from that coverage. |
| `t231_s7_command_get_next_direct_fixture.c` | COM/BAT/PIF metadata, capacity retry and expected WOW unavailable stop | BaseClient RPC fixture covers GetNext capacity/receipt; real COMMAND, mixed-batch, PIF and WOW tests prove execution. WOW unavailable is superseded by the supported WOW path. |
| `t231_s8_command_lifecycle_direct_fixture.c` | Mock local EXEC completion and environment, return to owner | Real Full COMMAND cases cover normal guest/native children, return codes and scope retirement. Native fixture verifies child state and ambient-handle isolation. Mock completion generations retire with the old adapter. |
| `t231_s9_command_exit_direct_fixture.c` | Old CPU-wrapper STOP disposition | The real Full COMMAND cases verify status and normal launcher/worker exit. The earlier synthetic CPU result shape does not apply to real execution. |
| `t234_s2_command_dynamic_environment_fixture.c` | Injected large PATH, environment rebuilding, alternate COMSPEC | Current command capture/launch and counted RTL fixtures cover bounded environment conversion and host COMSPEC selection. The old fake block's precise long-PATH reconstruction was not rerun. |
| `t234_s2_command_pif_direct_fixture.c` | PIF parse/extension, config and autoexec, mock parser button choice | Current OEM PIF parser/caller fixtures cover selected PIF data and INI path conversion. Full real PIF startups validate execution. The removed private dialog facade's canned selection is not an XP parser requirement. |
| `t234_s2_command_set_directories_fixture.c` | Host CWD and inherited drive-specific environment propagation | Real nested COMMAND and current CDS tests cover return and directory lifetime. This does not assert host `=drive:` environment propagation across two volumes. |
| `t236_s1_command_local_child_fixture.c` | Native child completion, COMSPEC, redirection, host event and one-time launch | `verify-commands.ps1` checks actual native launch/return, streams, handle isolation, and rejected duplicate start. Real Full visible and cooked COMMAND exercise parent return. Mock generation, callback counters and old CPU register structure retire. |
| `t236_s4_ntfdisk_readonly_fixture.c` | Raw-volume read/verify then write/readback/restore on supplied drive | The current original selected no-attached-media profile does not select this earlier optional raw-volume surface. Keep [disk closure](../m0-t420-s28-disks-capability-closure.md); do not move the host-drive mutation fixture into current acceptance. |

There is no mirror, guest-image or production binary change. The cleanup
does not waive any capability's existing negative tests or treat unrelated
Full gates as replacements for the case-specific gaps listed above.

## Focused validation

Run `pwsh -NoProfile -File test/integration/observation/verify-dem-directory-reset.ps1
-OutputRoot build/t485-s25/reopened-dem-directory-r3` from the repository.
The runner rebuilt the existing x86 fixture and checked link ownership.
The linked `_apfnSVC` resolved to `original-mvdm-dem:demdisp.obj`; the
directory access, reset and FCB projection resolved to the fixture that
includes original `demsrch.c`. The fixture exited 0 with **119 assertions,
zero failures**, including four new XP dispatch assertions and owned-directory
cleanup. The executable SHA-256 is
`f82d3be0f21f7a70e11559a7da34600638c3653c2efe95f9f48caedc1974b1bd`.
Raw link map and results remain under that output root.

The first build exposed the original unguarded `dossvc.h` already included by
`demsrch.c`; the redundant include was removed. The second reached the link
and exposed the fixture's missing `ole32.lib` once the real dispatch table
pulled the PCM host paths. The final fixture links the SDK import already used
by the shared worker test graph's sound fixture. No product link changed.
