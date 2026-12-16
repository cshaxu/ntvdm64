# M0 T498 closure — Windows 9x drivers

The owner closed T498 on 2026-12-16 after S1 through S13. The main-tree
delivery below covers eight driver images and the [S12 execution review](../etc/evidence/t498-s12-costs.md).
[S13](m0-t498-s13-full-stability.md) completed the Full stability work.
Its [receipts](../etc/evidence/t498-s13-results.json) record 1,076 selected
unit runs across both CPU profiles and three consecutive first-pass Full
runs (qC1, qC2, qC3), each with the same 37 passing gates. The acceptance
limits and earlier failures recorded below and in S13 still apply.

## Independent checkpoint

The owner requested independent completion of the [eleven-stage plan](../proposals/proposal-win9x-driver-consolidation-001.md).
The [admission](../etc/evidence/t498-s1-admission.md) reserved T497 for
main. That independent checkpoint did not integrate or deploy to shared installations.
The S10 checkpoint fac0b1b5b was pushed and verified before rebasing
onto main 0cb59013c. The resulting cutover is ab1031af1. The overlap
was limited to Current and the evidence index. Preserved main's T497
evidence and product package. Earlier hashes refer to checkpoint branches.

## Architecture

The [protected-mode prototype](../etc/evidence/t498-s4-core.md) preserves
PDB real-mode reservation. One W9XCORE descriptor dispatches critical
initialization directly to RMM, IOS and PDB in that order. The diagnostic
entry distinguishes 7FE1h and 7FE2h selectors and falls through to PDB.
Multiple registration and standalone entry paths are gone. The resident
SYS still owns DOS startup and JFT lifetime. FAT remains usable before VMM.
LFN and timer retain separate host providers, ownership and release rules.
The [Me investigation](../etc/evidence/t498-s10-me-cds.md) traced the 0E
to IFSMGR walking the NTDOS directory table with an 88-byte stride
instead of 71. A temporary startup view serves the two client forms and
restores the owned slot. The prototype and separate implementation both
passed the six DOS pair and six diagnostic runs after the repair.
The withdrawn DOSMGR size experiment leaves a separate 442-byte excess
in native instancing. No general fix for all consumers is claimed.

## Complexity

| Family | Result and measurement boundary |
| --- | --- |
| [DOS JFT](../etc/evidence/t498-s3-jft.md) | Resize cyclomatic complexity 35 to 15. Identity and DOS checks each score 10. |
| [Startup](../etc/evidence/t498-s3-p2.md) | IOS validation peak 35 to 10. Sum of M minus one 34 to 32. |
| [FAT](../etc/evidence/t498-s5-fat.md) | Dispatch 46 to 15. Family peak 19. Aggregate decision count still 180. |
| [LFN assembly](../etc/evidence/t498-s7-execution.md) | Shared completion, one unlock route. Conditional jumps 90 to 89, largest named block 13. One request graph. |
| [LFN VDD](../etc/evidence/t498-s8-namespace.md) | Namespace 59 to 17, open 37 to 25, path 29 to 11. Sum of M minus one 357 to 339. |

A named block or conditional jump count is not a whole-function CFG score.
Counting conditional jump and loop mnemonics between nonlocal labels
in the final core gives six in control and two in diagnostic. Review
hotspots remain in IOS observe (28), PDB page_io (20) and RMM exec_int
(18). The added cds_query has 13. These sections depend on shared
registers and flags. Splitting them just to lower local counts would
obscure the live-state contract. No project-wide complexity percentage is inferred.

## Defensive code

Preserved bounds, predecessor and ownership checks. Retained separate
[timer failure and shutdown paths](../etc/evidence/t498-s9-timer.md)
after the smaller candidate failed Me. Kept negative cases for failed
unlink, duplicate loads, stale publication, destination conflicts and
rollback. Setup checks previous addon identities before replacement,
stages pairs together and refuses incomplete launch. Original Windows
kernels and runtime instructions remain unchanged. See the
[cutover tests and hashes](../etc/evidence/t498-s10-cutover.md).

## File reorganization

Four component directories own eight images. W9XCORE and W9XFAT each
supply a SYS. W9XCORE, W9XLFN and W9XTIMER supply 386 files. W9XFAT,
W9XLFN and W9XTIMER supply DLLs. One build wrapper per component.
The [LFN module split](../etc/evidence/t498-s6-lfn.md) separated routing,
classic requests, memory and wire handling without an extra runtime layer.
Test payload offsets live in fixtures. No standalone RMM, IOS or PDB
producer or legacy driver directory remains. Eight output digests and
46 source entries matched the addon manifest after rebase.

## Code size

Count production asm, inc, c and h files under the dedicated driver
directory, newline count and lines excluding blanks and whole-line
semicolon or // comments. Bytes sum the actual released driver files.

| Revision | Files | Lines | Filtered lines | Image bytes |
| --- | ---: | ---: | ---: | ---: |
| [S2 baseline](../etc/evidence/t498-s2-baseline.md) 74b0655812 | 24 | 8433 | 8045 | 365515 |
| Repaired ten 9f893ec91d | 35 | 8766 | 8331 | 366335 |
| Eight ab1031af1 | 35 | 8591 | 8161 | 356820 |

The new set costs 158 additional physical lines over baseline and saves
8695 image bytes. Cutover alone removed 175 lines and 9515 image bytes.
The three repaired VxDs totaled 19366 bytes. The merged VxD is 9855.
DOS resident storage dropped 382 bytes from S2 to 11602.

## Measured performance

On host 941D68F4-B17E-4B60-9F0B-92CA5DE22E29 the [exit comparison](../etc/evidence/t498-s10-core-exit.md)
was repeated after the repair. Wall time from creation of run.json to the
observation.json write includes boot, prompt responses, witness and stop.
One paired observation per guest is insufficient to establish a speedup.

| Guest | Separate seconds | Merged seconds |
| --- | ---: | ---: |
| 95 | 43.53 | 43.62 |
| 98 | 40.34 | 39.36 |
| Me | 81.99 | 85.43 |

## S11 acceptance

The installed-copy matrix used W95C, W98C and WMEC and host 941D68F4.
All JFT stress receipts completed 80 children and 2240 opens, normal
and forced exits 37 and 42, zero faults. The earlier S3 Win98 sharing
failure remains unexplained. Each mixed run used the unmodified PDB pair,
CLASSIC.EXE and the timer witness via the private WIN.INI run list.
On this host all three produced both RUN, PRG and END markers and
3,0,0,0,0,0 from BOXTEST. Classic reads returned 24 bytes, the expected
16-byte prefix and short alias. The decoy stayed untouched. End of search
18, duplicate 80, opened 1 and missing 2 matched. OpenFile on the long
spelling returned error 2, the converted short spelling opened as handle 6.
This does not certify arbitrary legacy OpenFile long strings.

| Guest | Win32 Unicode API request/success deltas | Shutdown |
| --- | --- | --- |
| 95 | 16/13, digest prefix 802B1415 | Complete OBS95.LOG and accepted exit 1, observer 0 |
| 98 | 21/18, 0BD77FC0 | Guest safe-to-power-off frame, host deadline |
| Me | 31/28, FB4E2A36 | Guest safe-to-power-off frame, host deadline |

These are dispatch counters. Me matched the earlier 5A161983 receipt
when only the two counters were normalized to 21/18 in memory. The
initial Me staging command had a quotation error and did not run.
Win95 required the two S2 display responses. The shutdown harness
initially required zero and was checked against the maintained boot-logo
test's accepted exit codes. In 98 and Me both repaired ten and eight
produced frame 7BCF9272D24A9C02A443152E6E678B7401C1D7E6AEB38AFDDD3905B5D1DF56FF.
The observer ended each at 180 seconds with 53504354h. No natural host
exit is claimed for those systems.

## Rebase check

The host input package changed to 5CED035E-6A21-4705-B215-B0A0949AFB78.
Verified all thirteen files before private staging with fresh package
identities. The [per-run receipts](../etc/evidence/t498-s11-results.json)
list source and private package IDs. Installed-copy inputs and the
driver digests were checked for each run. The mixed workload runs
CLASSIC.EXE, BOXTEST.EXE and TIMER.EXE together. The timer probe samples
40 intervals around 4000 BSF iterations each. It calls Sleep(1) after
alternate intervals. At 1193180 Hz all measured deltas were nonnegative,
the service reached phase four and reported zero provider failures.

| Eight-file guest run | Median ticks | DOS exit |
| --- | ---: | --- |
| Windows 95 | 421.5 | Both completed |
| Windows 98 trial 1 | 622 | Timed out |
| Windows 98 trial 2 | 517 | Both completed |
| Windows 98 trial 3 | 501 | Timed out |
| Windows Me | 311.5 | Both completed |

On 98 both failed launches returned BOX words 3,0,0,258,259,259.
Both CreateProcess calls succeeded. Only A.RUN was present after
the 65-second wait. No paired progress or completion markers arrived.
The file and timer checks passed independently in both failed runs.

The same 98 host and launcher on two private copies with the repaired
ten-file release reproduced the same timeout once, then passed once.
Both mixed controls passed the classic and timer checks. The timeout
therefore predates the merger. The sample cannot determine whether the
merger changes its frequency. Preserve this as an open DOS scheduling
investigation alongside the S3 sharing failure. Do not extend the
deadline, alter the peer loop or infer a timer defect from these runs.

With only BOXTEST in the run list, the two orders were ten then eight
and eight then ten. The ten-file runs both completed. The first eight-file
run timed out in the same A-only state, the second passed. Both successful
roles had PSP 3606 and DTA 3607 with different VM IDs. The additional
mixed workload is therefore unnecessary to reproduce the symptom. It
remains intermittent on the delivered branch. No claim of stable Win98
parallel DOS startup or evidence of equal failure rates.

## Delivery scope

Addon-only verification applied. No T498 change to the thirteen host
products, no host Full, fresh interactive installation, physical disk,
Win98 SE run or shared-system deployment. The receipt is scoped to the
S11 rebase checkpoint. Main subsequently advanced independently to
88c7d2fcb, including a new T497-only checkpoint cadence and host build.
Those later host bytes are outside this acceptance. Recheck the pair
before integrating with a subsequent host. The branch retains the
eight-image set and records the intermittent failure for owner review.

## Cleanup and review

All 25 recorded private stages were removed. Protected input hashes
matched. The final cleanup batches reclaimed 10196765228 logical bytes
from disposable copies and test outputs. Clear-BuildOutput --check-residual
passed with only .ccache, .ninja and .tools. The configured diagnostic
Ninja tree remains in the protected cache. Documentation governance,
relative links and diff whitespace checks passed.

## S12 and main integration

The [execution review](../etc/evidence/t498-s12-costs.md) covers the build,
unit and integration tooling. The owner requested main-tree integration
and closure on 2026-12-15. Rebased all sixteen commits from bdaa9e857 onto
6bb8f8773 and fast-forwarded main to 588440791. Only the evidence index,
queue and current state overlapped. Preserved the T497 closure, host package
and unadmitted whole-system candidate. Reviewed the pending six-area coding
rules and linked them to the execution record to avoid duplicate reviews.

### Main verification

The [main receipt](../etc/evidence/t498-main-results.json) records the
tested inputs, per-lane counts, gate results and API witnesses. Use
tools/build.cmd, bootstrap.cmd and the x64 observation-tools target.
Stage assets/winnt.zip and the selected native and worker images using
stage-system32.cmd. Verify against the published ID first, then use the
fresh C7FA8276-7A25-4D64-A379-0253C05C4DE0 package for all tests.
The 13 release images still matched both publication destinations.
The same-ID comparison differed only at the COFF and debug timestamps
of nthook64.dll. The eight new drivers matched their release manifest
and source inputs. The five SYS and 386 rebuilds matched exactly and
the three DLL rebuilds differed only at the same two PE timestamp fields.
No host release refresh or writes to installed guest profiles.

Run the audited unit checkpoint followed by Invoke-ProductVerification.mjs
with Full, SkipUnitTests 1, XpGuestMedia 1, FullDeadlines 1 and
WindowOwnedConsole 0, the native inputs and default installation sources.
Both CPU profiles passed, 1076 runs with 200 outside selection. Full
passed 36 gates on the first attempt. The Sol options stage refused
an existing broker at O:/tmp/n33C. It passed alone on the same package
after other branches exited. This provides 37 distinct passing gates
without waiving process ownership or claiming the collision was fixed.

Run test/integration/lfncmp95/verify-win9x-api.mjs serially against
O:/W95C, O:/W98C and O:/WMEC with assets/release as the addon input.
All three private copies passed with eight verified drivers. Source
registry and configuration hashes remained unchanged. The probes check
API behavior and stop after collecting a receipt. They do not establish
normal shutdown, a new installation, or resolution of the historical
Windows 98 DOS pair waits. Windows 98 SE was excluded by the owner.

The T498 cleanup scope covers build/t498-final and the three new
private-drives FAT artifacts only. The shared main tree had twelve
non-cache entries before integration. The global residual check remains
blocked by earlier Me experiments, private-drives, T495 and T496 evidence,
S17 handoff and audit materials, the JFT review patch and volme. They are
outside this run's ownership. Preserve their contents separately from
the Git cleanliness and test verdicts.
