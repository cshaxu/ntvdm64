# M0 T519 closure

The owner closed T519 after [S24 P14](../etc/evidence/t519-s24.md#p14-large-acceptance)
at 7dce08bac2. [Scope](m0-t519-integration-suites.md) and
[execution plan](../etc/operations/t519-integration-suites.md) retain the
decision history. The owner cancelled S25–S29 after the A and B reviews.

The P13 candidate t519s24p13 was published to both destinations.
The final code at c5a0a3929b passed 23/23 on cold entry in 220.131 s
with 18 L0 proof hits. Hot Large passed 23/23 in 227.933 s with
13 matching package files after revising L2 to 15 s and hot L4 to 45 s.
Only documentation changed after the tested revision. No runtime or
build inputs changed at closure. Reuse these results. The original
Windows 9x installation flow remains [queued](../states/QUEUE.md).
Keep unresolved intermittent causes in the [debt ledger](../states/TODO.md).

The project cleanup tool removed the published staging copy, seven
failed suite workspaces and transient installation proofs after all
test owners exited. Including the parked T519 workspaces, the two
inventories accounted for 49,060 files and 5,216,087,514 logical bytes.
Clear-BuildOutput --check-residual passed with only persistent locks
in current. Build retained .ccache and .ninja. Reusable guest inputs
remain outside current. No active rollback or pending retry remains.

## Earlier failed closure attempt

Closure at 87873a1624 was premature. Both initial attempts below failed.
The later qualification above supersedes the original disposition.

## S24 failed acceptance

[Review through P8](../etc/evidence/t519-s24.md) and
[historical scope](../etc/operations/t519-integration-suites.md).
Use 78d28046fa as the starting revision for the final two runs.
Keep the 23 registered groups, four shared slots, one slot per job,
dependency dispatch, isolated desktops and unmodified test.ini limits.
Run tools/build-test-inputs.cmd large separately from tools/test.cmd large.
Both runs use assets/release. No host build, dual host publication,
new host release qualification or original Win9x installation is claimed.

### Input and execution findings

- The first Large preparation rejected a stale addon manifest. S24
  8b0ddf3035 removed a CMake version guard in BuildTree.cmake.
  The tracked inputs still described the previous file. Regenerated
  using tools/publish-addons.cmd. The publisher verified 16 drivers and
  12 utilities. VDMFAT, W9XFAT, W9XLFN and W9XTIMER DLLs differ only
  at their two PE timestamps. No driver code or baseline assertion changed.
- The cold entry used an empty current with prior outputs parked and
  existing Ninja/ccache, media, private disks and build proofs retained.
  Preparation succeeded in 26.037 s. The four-slot run executed 22 of
  23 groups successfully. Only basic-tools failed. The first uncached
  request used roots.length outside its try block in tool-proof.mjs.
  Move the single map lookup into function scope for both dependency
  collection and batch ordering. No fallback or manufactured proof.
- Warm preparation first stopped at the 30 s keyboard boundary. A
  temporary diagnostic saw both Tab results and successful window
  destruction but no completed thread join. Changing the activation
  target did not establish a fix. Removed experiments and tracing.
  Use the existing keyboard and button executables on their primary
  threads. Each retains the private desktop check and its own input
  queue. Two process boundaries replace two DLL entries during platform
  qualification. The real two-thread focus control separately hit its
  12 s wait. A wait chain showed the test thread waiting on the peer.
  Exclude IME activation on both private threads. This preserves real
  focus, capture, caret, attach, detach, callback and exit checks.
  Preparation then passed in 36.141 s. No proof of the exact internal
  USER wait or of long-term stability. Preparatory failures did not
  start additional Large runs.
- The two test executions straddle those test-only fixes. Do not use
  the difference as a controlled speed comparison. No retiming, skipped
  assertions or additional suite runs. No final cold pass on the new
  harness. Retain independent failure evidence.

### Measurement boundary

Use the L0 checkpoint and the other tiers' active intervals. Slot seconds
are scheduler leases including overlap. Count outer wall time by the
calling stopwatch, from invoking test.cmd through its exit. A failure
before timing qualification omits the official budget verdict. The
separate verifier preparation field is narrower than entry to queue.
Do not substitute it for Base. Do not infer a working hot speed from
failed groups or add up overlapping intervals.

Cold reference: package E3954D58FBF31AEF704C5FEC0286D51E62052B436F8A1F0EDF794339384715A1.
Foundation 122 selected, 25 reused. L0 1504 selected, 1481 executed
and 23 reused, hence L0 used the warm profile in the cold command.
L4 installed all three systems. Windows Me, 95 and 98 ran for
171.067, 106.406 and 83.171 s respectively. Shared scheduling and
separate audio acquisition allow overlap. 2799 processes. The cold
clock line was not retained. Verifier preparation took 1.199 s, lease
union 259.709 s and external wall less union 4.555 s.


| Seconds | Cold active | Cold slot s | Warm observed | Warm slot s |
| --- | ---: | ---: | ---: | ---: |
| Base | unavailable | | 4.212 | |
| L0 | 6.840 | 25.912 | 66.856 | 184.092 |
| L1 | 7.996 | 24.600 | 24.445 | 67.470 |
| L2 | 10.210 | 31.266 | 190.927 | 331.498 |
| L3 | 16.703 | 41.758 | 250.808 | 502.700 |
| L4 | 95.283 | 295.184 | 434.274 partial | 626.761 |
| L5 | 194.225 | 426.055 | 350.865 | 465.987 |
| Command | 264.264 | | 691.979 interrupted | |

Both commands exited 1. On the warm run six groups passed including
basic-tools, 16 failed and win3-vdmboot-modes had no terminal row.
The native L0 lifecycle DLL timed out. Concurrent observers saw writes
to Full/unit-tests. MEM output was incomplete. WOW failures included
input, document startup, media and control timeouts. The early Windows
observer reported 0x53504354. DOS MINI-EXIT and Me failed. An NTCON
without a worker and a running Windows 98 worker required stopping two
test trees. Windows 95 rejected an abandoned BOOT entry. No single
cause for the workload stalls is established. Preserve both timing
reports under t519close/failed-test-WX1PTI and failed-test-nmtA0v
in the configured root. Verified directory identities before retiring
slots 0 and 3 to the latter and restoring the prior current directory.

### Hard deadline correction

The old execution rule deferred verdicts until cleanup. DeliveryEvidence
only qualified successful standalone runs, so a blocked verifier could
run indefinitely. Use the CMD entry clock, an independent watchdog thread
and the isolated supervisor's kill-on-close Job. Stop on Base or tier
expiry and bound the Large launcher at 480 seconds. Count the union of
overlapping active leases within a tier. Quarantine interrupted runtime
slots after Job exit using a per-run token, exclusive claim and directory
identity. Never reclaim another batch by executable path.

A blocked leader with an independently live descendant exited in
0.877 s with about 0.850 s left. The descendant was gone. An isolated
regression also covers an expired entry. The timer model covers overlap,
idle gaps and a real-install profile change. A synthetic abandoned BOOT
directory survived a foreign token and was recovered by its own token.
These checks postdate both failed commands. No further Large run.
The small, medium and large plans contain 1, 19 and 23 groups and match
the disjoint tier unions. Nine architecture boundary scans passed.
The reviewed cleanup removed 670 generated files (30,801,407 bytes).
Preserved prior failed runs and io40 under t519close/prior (147 files,
14,601,955 bytes). The residual check found only current/locks. The
repository build directory contains only .ccache and .ninja.

## S23 Closure Record

Owner accepted the [bounded result](../etc/evidence/t519-s23.md).
All 23 groups passed functionally. No timing qualification. Carry L0, L1, L2 and L5 debt.

## S22 Closure Record

Owner closed after [P68](../etc/evidence/t519-s22.md).
Functional passes carry timing debt. No Full qualification. [S24](../etc/operations/t519-integration-suites.md#s24-assertion-review) follows S23.

## S21 Closure Record

[Verified flows and residual timing](../etc/evidence/t519-s21.md). L2 exceeded the joint limit by 307 ms.

## S20 Closure Record

[Owner closure after P22](../etc/evidence/t519-s20.md). Joint L0–L2
8.407 / 9.362 / 9.785 s. L5 performance remains open.

## S19 Closure Record

[P5 joint qualification](../etc/evidence/t519-s19.md). Cold and hot L1
9.997 and 7.470 s. All seven infrastructure checks ran then hit.
L0 8.463 and 9.306 s. Cold margin 3 ms.

## S18 Closure Record

[Owner closure after P36](../etc/evidence/t519-s18.md). The revised L0 limit is
10 s active. Real OS dependencies remain documented. S19 owns L1 overruns.

## S17 Closure Record

[Owner closure after P37](../etc/evidence/t519-s17.md). Keep the later joint L4 timing miss open.

## S16 Closure Record

[Dynamic Large](../etc/evidence/t519-s16.md) passed 21 groups and
all six hot budgets in 427.932 s including build and publication.
[Open issues](../states/TODO.md) include original Windows 95 prompt retirement.

## S15 Closure Record

[Windows 9x](../etc/evidence/t519-s15.md) passed independently and in
t519s15n. Original Win95 A-first retirement remains in [TODO](../states/TODO.md).

## S14 Closure Record

[VDMBOOT](../etc/evidence/t519-s14.md) qualified independent L4 at
107.529 s active and 111.198 s complete. Prefix passed. t519s14k
Large passed 21 groups including all Windows 9x versions.

## S13 Closure Record

[Early Windows](../etc/evidence/t519-s13.md) covers the shipped launchers,
isolated tiers, P9 warm prefix and Large t519s13k including Win98 retry.
L3 independent 19.591 s active and 23.951 s complete. Joint overhead
4.847 s. No production change since that Large.

## S12 Closure Record

[WOW evidence](../etc/evidence/t519-s12.md) reconciles 19 groups and the
eight quality rules. P24 isolates task-loss DDE. Standalone L2 took
19.713 s including 15.096 s active. The hot prefix took 53.673 s.
Reviewed Win95 retry passed. Large covers 21 groups including 20 prior
passes. Both intermittent observations are tracked in [TODO](../states/TODO.md).

## S11 Closure Record

[Eight journeys](../etc/evidence/t519-s11.md) passed in 26.700 s. Full L0 took 22.601 s and the joint prefix 47.696 s. Host names retain system OEM semantics. No equivalence claim for the archived GU edge cases.

## S10 Closure Record

S10 closed under the owner's full command limit. [Full L0](../etc/evidence/t519-s10.md)
passed three times in 26.349–28.076 s. S11 owns the L1 share of the
[17 groups](../etc/operations/t519-integration-suites.md#s10-shared-host-coverage).
Apply the current [tier budgets](../rules/EXECUTION.md) and preserve
the earlier prefix and return to the first regression before advancing.
The current status exceeds the normal size target while retaining earlier closure records.

## S9 Closure Record

[Owner closed S9](../etc/evidence/t519-s9.md) with defects at 4e9e910946.
Large passed
67/68 in 646.770 s. L4 took 141.625 s. L5 took 260.880 s and failed
Win95 Prompt B on EXIT, also reproduced alone. The publication was
rolled back. Neither the failure nor the timing overruns are waived
for future acceptance.

## S8 Closure Record

[Owner closed S8](../etc/evidence/t519-s8.md) at e4f8206dd4.
Medium passed 64/64 in 473.237 s, 1,518 L0 cases and four slots.
Verified origin/main and clean worktree after delivery.

## S7 Closure Record

[Owner closed S7](../etc/evidence/t519-s7.md) after P25. L1 passed
19/19 in 102.309 s and L4 passed 6/6 in 123.425 s including fresh
installations. The 120 s goal was reached once at P21 and remains
unproven as a sustained result. The P25 fix concerns test focus and
does not certify arbitrary user input across rapid focus changes.

## S6 Closure Record

[P14](../etc/evidence/t519-s6.md) closed. NTDOS installs and desktop
checks passed 2/2. Standalone 52.698 s, above the 30 s goal.

## S5 Closure Record

[L2 and L1](../etc/evidence/t519-s5.md) closed. Both passed 19/19.
P6 L2 141.710 s. P18 L1 106.676 s with 129 roots, above the 90 s goal.

## S4 Closure Record

[L0](../etc/evidence/t519-s4-medium.md) closed at P59, four slots,
median 35.165 s. [L1](../etc/evidence/t519-s4-l1.md) passed 19/19.

## S3 Closure Record

[Small](../etc/evidence/t519-s3-units.md).

## S2 Closure Record

[Plan](../etc/evidence/t519-s2.md).

## S1 Closure Record

[Inventory](../etc/evidence/t519-s1.md) and [storage](../etc/evidence/t519-s1-storage.md)
closed at fe9c5acb87.

## S24 Closure Record

The owner stopped the component census after B and accepted a final
Large run with revised time limits. [P14 results](../etc/evidence/t519-s24.md#p14-large-acceptance)
follow the [published candidate](../etc/evidence/t519-s24.md#p13-published-candidate).
No change to guest assertions, the four-slot queue or desktop isolation.

## S23 Closure Record

Owner accepted the [bounded result](../etc/evidence/t519-s23.md).
All 23 groups passed functionally. No timing qualification. Carry L0, L1, L2 and L5 debt.

## S22 Closure Record

Owner closed after [P68](../etc/evidence/t519-s22.md).
Functional passes carry timing debt. No Full qualification. [S24](../etc/operations/t519-integration-suites.md#s24-assertion-review) follows S23.

## S21 Closure Record

[Verified flows and residual timing](../etc/evidence/t519-s21.md). L2 exceeded the joint limit by 307 ms.

## S20 Closure Record

[Owner closure after P22](../etc/evidence/t519-s20.md). Joint L0–L2
8.407 / 9.362 / 9.785 s. L5 performance remains open.

## S19 Closure Record

[P5 joint qualification](../etc/evidence/t519-s19.md). Cold and hot L1
9.997 and 7.470 s. All seven infrastructure checks ran then hit.
L0 8.463 and 9.306 s. Cold margin 3 ms.

## S18 Closure Record

[Owner closure after P36](../etc/evidence/t519-s18.md). The revised L0 limit is
10 s active. Real OS dependencies remain documented. S19 owns L1 overruns.

## S17 Closure Record

[Owner closure after P37](../etc/evidence/t519-s17.md). Keep the later joint L4 timing miss open.

## S16 Closure Record

[Dynamic Large](../etc/evidence/t519-s16.md) passed 21 groups and
all six hot budgets in 427.932 s including build and publication.
[Open issues](../states/TODO.md) include original Windows 95 prompt retirement.

## S15 Closure Record

[Windows 9x](../etc/evidence/t519-s15.md) passed independently and in
t519s15n. Original Win95 A-first retirement remains in [TODO](../states/TODO.md).

## S14 Closure Record

[VDMBOOT](../etc/evidence/t519-s14.md) qualified independent L4 at
107.529 s active and 111.198 s complete. Prefix passed. t519s14k
Large passed 21 groups including all Windows 9x versions.

## S13 Closure Record

[Early Windows](../etc/evidence/t519-s13.md) covers the shipped launchers,
isolated tiers, P9 warm prefix and Large t519s13k including Win98 retry.
L3 independent 19.591 s active and 23.951 s complete. Joint overhead
4.847 s. No production change since that Large.

## S12 Closure Record

[WOW evidence](../etc/evidence/t519-s12.md) reconciles 19 groups and the
eight quality rules. P24 isolates task-loss DDE. Standalone L2 took
19.713 s including 15.096 s active. The hot prefix took 53.673 s.
Reviewed Win95 retry passed. Large covers 21 groups including 20 prior
passes. Both intermittent observations are tracked in [TODO](../states/TODO.md).

## S11 Closure Record

[Eight journeys](../etc/evidence/t519-s11.md) passed in 26.700 s. Full L0 took 22.601 s and the joint prefix 47.696 s. Host names retain system OEM semantics. No equivalence claim for the archived GU edge cases.

## S10 Closure Record

S10 closed under the owner's full command limit. [Full L0](../etc/evidence/t519-s10.md)
passed three times in 26.349–28.076 s. S11 owns the L1 share of the
[17 groups](../etc/operations/t519-integration-suites.md#s10-shared-host-coverage).
Apply the current [tier budgets](../rules/EXECUTION.md) and preserve
the earlier prefix and return to the first regression before advancing.
The current status exceeds the normal size target while retaining earlier closure records.

## S9 Closure Record

[Owner closed S9](../etc/evidence/t519-s9.md) with defects at 4e9e910946.
Large passed
67/68 in 646.770 s. L4 took 141.625 s. L5 took 260.880 s and failed
Win95 Prompt B on EXIT, also reproduced alone. The publication was
rolled back. Neither the failure nor the timing overruns are waived
for future acceptance.

## S8 Closure Record

[Owner closed S8](../etc/evidence/t519-s8.md) at e4f8206dd4.
Medium passed 64/64 in 473.237 s, 1,518 L0 cases and four slots.
Verified origin/main and clean worktree after delivery.

## S7 Closure Record

[Owner closed S7](../etc/evidence/t519-s7.md) after P25. L1 passed
19/19 in 102.309 s and L4 passed 6/6 in 123.425 s including fresh
installations. The 120 s goal was reached once at P21 and remains
unproven as a sustained result. The P25 fix concerns test focus and
does not certify arbitrary user input across rapid focus changes.

## S6 Closure Record

[P14](../etc/evidence/t519-s6.md) closed. NTDOS installs and desktop
checks passed 2/2. Standalone 52.698 s, above the 30 s goal.

## S5 Closure Record

[L2 and L1](../etc/evidence/t519-s5.md) closed. Both passed 19/19.
P6 L2 141.710 s. P18 L1 106.676 s with 129 roots, above the 90 s goal.

## S4 Closure Record

[L0](../etc/evidence/t519-s4-medium.md) closed at P59, four slots,
median 35.165 s. [L1](../etc/evidence/t519-s4-l1.md) passed 19/19.

## S3 Closure Record

[Small](../etc/evidence/t519-s3-units.md).

## S2 Closure Record

[Plan](../etc/evidence/t519-s2.md).

## S1 Closure Record

[Inventory](../etc/evidence/t519-s1.md) and [storage](../etc/evidence/t519-s1-storage.md)
closed at fe9c5acb87.
