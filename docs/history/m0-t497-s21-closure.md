# M0 T497 S21 closure

[Review](../etc/evidence/t497-s21-p1.md) and [receipt](../etc/evidence/t497-s21-p1-result.json)
cover wow32-dll, its tests and Full.
## T497 group one review

All sixteen assigned components have their own closure record. This
closes the component pass only. The next scope is the layer review,
starting at S22. No layer-wide or integrated speedup is implied.

| Review | Change or retained boundary |
| --- | --- |
| [S1 common](m0-t497-s1-closure.md) | One reply lifetime, one rollback owner, unused search pair retired |
| [S2 Compat](m0-t497-s2-closure.md) | 22 repeated implementations consolidated across 23 tables. Preserve null and conflicting registration failures |
| [S3 frontend-base](m0-t497-s3-closure.md) | Keep copied stack-owned tables and cancellation ordering. Remove one allocation and 15 presence checks |
| [S5 lib-win32](m0-t497-s5-closure.md) | Remove unused command line pair. Keep path origins and cursor contracts distinct |
| [S10 NTCON](m0-t497-s10-closure.md) | One returned-input allocation instead of three |
| [S11 nthook](m0-t497-s11-closure.md) | Retire unused forwarding, preserve public entry points |
| [S12 ntmon](m0-t497-s12-closure.md) | Format visible rows once |
| [S13 ntsrv](m0-t497-s13-closure.md) | Sort the private snapshot outside the lock. Sorted case slightly slower |
| [S14 ntvdm](m0-t497-s14-closure.md) | One retirement path, final-user notification and three inactive monitor files removed |
| [S15 ntvdmd](m0-t497-s15-closure.md) | Keep debugger image contract, check full-length module name |
| [S16 ntvwm](m0-t497-s16-closure.md) | No retained allocation on a repeated complete sample |
| [S17 Run16](m0-t497-s17-closure.md) | Remove one prefix call and combine two native launch sequences |
| [S18 vdmredir](m0-t497-s18-closure.md) | Preserve loader adapter, separate test data from case order |
| [S19 vjoy](m0-t497-s19-closure.md) | Preserve gameport image, cover simultaneous expiry |
| [S20 worker-base](m0-t497-s20-closure.md) | Fixed wait prefix, one rebind cleanup. Separate NTCON chord audit |
| S21 WOW32 | One serial flag instead of an initializer, lock and second identity |

### Reconciled scope

Compare 40a633e0d through this patch with Git numstat and no rename
inference. Exclude unrelated DEM work 7e41d40e2 and a796605a8.
For the optimization-only column use the parent of a36615dae for
the overlapping frontend_session.c and omit its four other files.
For the second column include that owner-requested companion audit,
measuring the shared file once against its actual final bytes.
Exclude docs and stamped releases from both. See the group counts
and per-file deltas in the S21 receipt.

| Category | Optimization only | Including NTCON chord correction |
| --- | --- | --- |
| Source | 117 files +1065/-2324, net -1259 | 119 files +1171/-2375, net -1204 |
| Tests | 83 files +1351/-954, net +397 | 85 files +1443/-992, net +451 |
| Build | 6 files +9/-14, net -5 | Same |
| Combined | 206 files, net -867 | 210 files, net -758 |
| Source complexity | 9025 to 8334 | 9180 to 8507 |
| Test complexity | 8137 to 8276 | 8929 to 9075 |

Use [the same C source estimate](../etc/evidence/t497-s1-p5.md#self-review-method)
over the changed files only. Count one per recognized definition plus
branches, case labels, ternaries and short-circuit operators. No macro
expansion. Counts include the inactive files removed from the tree.
In the optimization set, 91 matched source functions decreased, 16
increased and 32 changed length or nesting without changing complexity.
55 names disappeared and 16 appeared, including renames. Source peak
260 to 186. In tests 14 fell and 46 rose, peak 599 to 590. A larger
assertion matrix is a real maintenance cost. Peak nesting remained six
and eight respectively. Revisit the longest shared fixtures separately.

No component layer was deleted. One unused search dependency and three
source/header pairs disappeared, plus three unbuilt monitor files.
One private immutable binding header was added and one test file retired.
No component split. Local calls and ownership were consolidated, including
the worker retirement and native launch paths. Do not count unused
wrappers as shallower live calls. The directly counted guard removals
include 199 fixed fields in Compat, 15 callback slots in frontend-base
and 12 redundant checks in common. These 226 checks are a lower bound
and exclude the separate 13-entry loop. They overlap complexity changes.

### Effects and limitations

Local median milliseconds, control to candidate, with inputs, ranges and
limits in the component receipts. Compat paired configuration reads
53.815 to 16.060, directory candidate construction 127.958 to 55.141,
NTCON callbacks 60.308 to 53.015 and monitor formatting 335.696 to
251.411. At 64 roots the reverse sort improved 42.890 to 21.584 but
the sorted case regressed 0.0776 to 0.0955. Native capture removed
300 retained allocations in 300 repeats with overlapping timing ranges.
Worker input timings were also inconclusive. No aggregate application,
resident memory or end-to-end latency gain established. Component Full
receipts distinguish first passes, repeats and isolated identities.
The sixteen closing checkpoints represent 17212 unit executions and
592 passing gate slots across repeated suites, not distinct test counts.
Nine closing packages reached both destinations. Seven used assets/release
only under the live broker exception. The S21 receipt records the previous
fifteen result digests and initial pass counts.
The following layer reviews must not treat a passing component gate as
a proof of ownership across components.
