# S23 host memory, mouse and startup layout review

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw objects.
[Point proof](s23-host-memory-mouse-points.json) retains object and file hashes,
each original register row, residual and restored point. Original guest unchanged.

| File | Nonerror before | After | Raw before | After | Exclusions | Original mapped lines |
| --- | --- | --- | --- | --- | --- | --- |
| nt_mem.c | 21/26 | 3/9 | 47/157 | 40/187 | 26 | 1158 |
| nt_mouse.c | 45/97 | 7/61 | 45/831 | 103/1323 | 18 | 1694 |
| nt_msscs.c | 11/88 | 5/83 | 21/145 | 21/165 | 10 | 1195 |
| nt_nls.c | 2/2 | 0/0 | 4/11 | 2/14 | 2 | 110 |

## Complete-file disposition

Restored original physical layout and removed redundant numeric mappings.
Selected meaningful source and existing original branch guards/error exclusions
are unchanged. Original empty extent inside exclusions increases some raw
line totals; it is not hidden from the table. No code unit is moved or newly
omitted. The one existing whole-function omission is identified below.
Line mapping is an outcome to repair, never evidence to retain an adaptation.

- X05884: Physical mapping declarations supply the selected original allocator and original VdmSetPhysRecStructs callers. Pinned XP MVDM has declarations/callers but no selected CCPU implementation of that setter; modern per-context backing storage is in B.
- X05887: Initialize the mapping slots before the original void VdmSetPhysRecStructs can publish mappings. Allocation failure must roll back Intel memory, not silently fail later in a void setter. Actual WOW shared-clock allocation uses VdmAddVirtualMemory and this mapping.
- X05888: FreeIntelMemory follows sas_term during config.c resize before sas_init. Release removes mappings and aliases for the old allocation; context teardown alone leaves stale records and causes subsequent initialize to reject the same context.
- X05904: B relative mouse input and WOW cursor projection declarations plus the C cursor-route function prototype. Actual input thread to CPU handoff and selected original geometry consumers require these interfaces.
- X05913: Software-window reset clears original confinement and establishes original reset-position semantics. The excluded hardware graphics branch cannot perform this selected software route reset.
- X05918: Original ScreenState/bPointerOff alone do not identify the relative KVM route. Set-position must update that route as well; it reuses original mouse position semantics.
- X05919: Explicit guest F4 position overrides reset-origin initialization; otherwise the first route event overwrites the guest-selected location.
- X05926: Consume validated relative events through existing B bridge; use original absolute console input only when that route is inactive. Feeding relative data to original absolute transform would apply the wrong coordinate contract.
- X05929: Close the relative-route fallback and publish the committed cursor to the active WOW page domain. Original standalone guest reads this projection; the original kernel USER producer is not present.
- X05948: The C helper applies existing INT33 geometry, reset/F4 synchronization, bounded relative deltas and ENTER/LEAVE cursor restoration. It invokes original mouse_pointer_route_changed after route/position commit, preserving button state. B does not own original private geometry.
- X05949: NtvdmGetSystemDirectoryA selects the portable package NTIO; wow_registry binds all VDD queries and close to the existing configured overlay/host projection. Native APIs would instead use modern system32 and bypass product VDD configuration.
- X05953: InitialiseDosEmulation immediately appends ntio.sys and opens it. The selected package owns XP guest media; modern native system32 is not that directory. Preserve original load/read/SAS algorithm.
- X05954: scs_init calls AddSystemFiles on its first command. The entire original body creates hidden/system/read-only C:/MSDOS.SYS and C:/IO.SYS if absent, solely for the documented Brief installer heuristic. This is an unconditional host-boot-volume write outside the portable runtime boundary. Keep the empty entrypoint; no artificial exclusion guard or substitute algorithm.
- X05957: Capture the VDD key open result in the existing dwType local so absence can be distinguished from other errors. No new state or second registry path.
- X05958: Only ERROR_FILE_NOT_FOUND bypasses the original ED_REGVDD dialog; other open errors retain it. An absent optional modern-host VDD configuration is supported. All query/allocation errors and loading remain original.

## Evidence and limits

Current consumers: compat/physical_mapping.c, mvdm_softpc_wow_page_domain.c,
mvdm_softpc_mouse_guest.c, mvdm_softpc_mouse_bridge.c and system_root.c;
C config.c sas_term/sas_init, sim32.c host_sas_term, ccpusas4.c physical mapping,
mouse_io.c mouse_pointer_route_changed; F mvdm_dpmi_binding.c binds the original
C VdmAddVirtualMemory implementation. No new outward dependency is introduced.

nt_msscs SetupInstallableVDD and compat/mvdm_shadow_registry.c open_section
were followed through the actual current provider. Missing sections return
ERROR_FILE_NOT_FOUND; other returned failures still enter the original dialog.
This review does not claim that the underlying registry provider propagates
every native snapshot error: it currently folds snapshot failure into absence,
a separate existing behavior not altered by this source-layout batch.
Historical r1173-r1175 and r1184-r1195 records corroborate, not replace,
the current-source review. Runtime tests pending; source checks are not passes.

Local batch79/213 to15/153, net-64points/-60lines. Reviewed300/429 files,
5968/7321 initial points,1353unreviewed. Delivered296 until P68 finishes.
Pending822, approved0. Global1340/797/997/343 files,3136points/41163lines;
33223deleted/7940added. Cumulative reduction5159points/5916lines.
Full checkpoint300 pending; last completed checkpoint290.

## P68 verification in progress

Cached build0 and dual26 hashes completed. Initial Full passed guest media,
Win31 standard/enhanced, Win95 and LFN. guest-audio failed expected sequence:
its capture already shows a sustained approximately900Hz peak before the
500/1000Hz guest tones. Native endpoints remained ready after failure. The
source of that signal is unconfirmed; do not classify it as repaired product
or accept the failed audio test. Initial logs remain under build/t485-s23/p68/full.
The remaining-runner skips those five prior passes and all five audio gates;
it runs only outstanding nonaudio gates. Governance retry passed after the
first restricted background process disappeared without an exit receipt.
No code or thresholds changed for either retry. Commit/push pending tests.

## Final delivery

[Receipt](s23-p68-result.json): cached build0, dual26 hashes and Full32/32
on the recorded installations. Source3086 hashes reconcile, guest1746 exact.
Delivered300/429;5968/7321 points reviewed; pending822,approved0.
Non-guest1340,byte797,nonerror-identical997,different343,3136/41163;
deleted33223/added7940. Batch-64points/-60lines; cumulative-5159/-5916.
Checkpoint300 completed; next310.
