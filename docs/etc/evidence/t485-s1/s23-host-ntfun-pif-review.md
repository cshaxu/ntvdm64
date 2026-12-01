# S23 NT host functions and PIF review

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
[Per-point proof](s23-host-ntfun-pif-points.json) records original objects,
byte hashes, initial rows, removals and remaining source differences.

| File | Nonerror before | After | Raw before | After | Exclusions | Original mapped lines |
| --- | --- | --- | --- | --- | --- | --- |
| nt_ntfun.c | 10/10 | 0/0 | 20/57 | 13/68 | 10 | 431 |
| nt_pif.c | 8/33 | 5/17 | 12/60 | 9/63 | 4 | 459 |

## Restored units and retained boundaries

nt_ntfun restores physical layout only: selected meaningful source is unchanged.
nt_pif restores original pif.h include, the complete default-file existence
check and original fallback structure. Actual profile_1 searches mvdm-host/inc
before any competing pif.h; no explicit relative-path override is needed.
Both original Windows-directory APIs remain bound to the existing portable
package root; this does not implement native terminal-services virtualization.
All four NEC_98 exclusions and their original conditions remain unchanged.
No function is moved or newly omitted. Original line mapping is verified as
a consequence of layout restoration, never a reason to retain source changes.

- X05974: The caller immediately appends config.nt/autoexec.nt. Native system32 is not the portable guest-media package. The existing directory provider returns zero with an empty destination on failure; original append-on-zero would create a root-relative name. Keep only its zero-result guard; the fixed MAX_PATH provider buffer proves the additional upper-bound test unreachable. Actual consumers cmdconf.c ExpandConfigFiles and nt_msscs.c init_lim_configuration_data use the result.
- X05975: Original ExpandEnvironmentStringsOem produces OEM bytes; downstream CreateFileA consumers require ACP bytes. CP1252/437 pound-sign conversion and bounded failure fixture verify the existing single conversion boundary. No duplicate conversion algorithm.
- X05977: Restore original first default-PIF lookup, attribute check and fallback structure. Bind only GetWindowsDirectory to the existing portable package provider; native host Windows directory is outside the admitted guest package.
- X08229: Split from X05977 after restoring original intervening code. The original GetSystemWindowsDirectory fallback also uses the existing portable package root. No new directory provider, state, or lookup route; terminal-services virtualization is not provided by this standalone host.
- X05978: A valid PIF extension chain may contain two WNT records before GetPIFConfigFiles consumes either path. Without the two existing frees, assigning the second allocation loses the first pair. The focused real-TU allocator-count test covers this replacement, then original XP consumption/free. No change to allocation/failure algorithm.

## Tests and evidence limits

The old parser fixture asserted repeated retained reads from the OpenNT-era
adaptation. Current XP GetPIFConfigFiles frees each selected path after reading.
The fixture now verifies original one-shot consumption, ignored selection,
default fallback, and a fresh later selection. A second case in the existing
real-TU fault fixture checks two WNT records before consumption: four successful
allocations, two live after replacement, zero after consuming both paths.
The root fixture uses an owned relocated executable/package and checks present
and absent _default.pif; config-path fixture checks actual OEM/ACP conversion.
No test-only implementation is substituted for the production parser.
Source review and delivery complete; see final delivery below.

Local batch18/43 to5/17, net-13points/-26lines. Reviewed and delivered302/429.
5986/7321 initial points reviewed,1335unreviewed; pending827,approved0.
Global nonguest1340,byte797,nonerror-identical998,different342,3123/41137.
Deleted33211/added7926; cumulative reduction5172points/5942lines.
Checkpoint300 Full remains valid for its recorded package; next310.

Additional current-source verification removed that redundant upper-bound
clause without changing point/line counts. Initial tests exposed stale Shell
type names and the old priority formula: fixtures now use actual XP MVDM types
and verify (100 - sensitivity) * 2, giving50 for75. Initial broad OEM build
also exposed unrelated cmd-svc/cmd-temp/DEM fixture failures; these remain
recorded in build/t485-s23/p70/unit-initial, not reported as passing.
Only the five directly affected PIF/encoding fixtures are the P70 unit scope.

## Local validation, not delivery

Final cached full build passed. Five affected native fixtures passed: original
PIF parser, real package default discovery, actual COMMAND PIF caller,
fault/duplicate-allocation/consumption/directory-failure cases and OEM/ACP
conversion. Current3086 mirror source hashes reconcile;1746 guest files remain
original. The proof stores binary and source hashes. Publication failed while
addon source directories were being moved; the owner confirmed that work is
still in progress. No final-package runtime pass or commit is claimed here.
Prior Full32/32 belongs to P68 and is preserved, not assigned to P70.

## Final delivery

[Receipt](s23-p70-result.json): final cached build0, dual26 hashes, Product8/8
and five PIF core fixtures passed. Addon source/release/consumer audit and
nine groups of targeted checks passed. Initial attempts above are historical,
not the final state. All3086 mirror hashes reconcile; guest1746 exact.
Batch-13points/-26lines; cumulative-5172/-5942. Pending827,approved0.
Global1340/797/998/342,3123points/41137lines,deleted33211/added7926.
Next DIR file nt_reset.c; Full remains scheduled at310.
