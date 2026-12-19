# T503 WOW window publication review

[Plan](../../proposals/proposal-wow-window-refresh-001.md) and
[pre-study](wow-window-refresh-prestudy.md). Admission af239b89d,
release 801d2add7. SHA256 of the installed and released WOW32.DLL
827C22083E28AC2DB8B784336859CEA4DA936238CA71A39C0A234C9CCD4E28A6.
The archive digest and 123 member checks passed. The B patch still applies.
C assumes prior local counters, so isolated experiments used current code.

## Owners and invariants

The pre-implementation owner reviews were recorded under
build/t503-{capture,local,words}/owner.md. x86 WOW32 selects the
wuwind.c, wuclass.c, wudlg.c, wumsg.c and wmdisp32.c guest thunks
and dispatches through the existing WOW callback and task scope.
The selected USER taskman.c keeps scheduling and yield. Host USER32 owns
PeekMessage, window identity, geometry, links, styles and class information.
The x86 worker owns the page-domain view. Its ordinals 147 and 198 and the
guest window ABI are unchanged. Modern USER cannot provide a Win16 WND
pointer or WW. Compat publishes those fields under the existing lifetime
and transaction locks. No new map, pending state, timer, or per-app path.

## Findings

* P1 uses one GetWindowInfo per successful full sample and shares the
  link reader. Keep the standalone check, saved error, identity recheck,
  reference validation and single reacquisition on a raced snapshot.
  The native fixture also covers a destroyed window and standalone use.
* P2 keeps live class queries. On CPU 14, 13 child controls, six orderings
  repeated twice, 6500 warm-up and 260000 measured calls per trial, P1
  reduced paired median wall by 5.46% (10/12) and thread CPU by 7.41%
  (12/12). Adding conditional class-name reuse then won only 6/12, paired
  median wall 0.14%. Do not retain extra identity checks and a stale-name
  path for that result. Both alternatives passed chain, required-root and
  15 reacquisition cases. See t503-capture/times.json under build.
* P3/P4 keep an array of at most 64 slot/record pairs on the stack.
  Under the existing owner the capacity pass also orders these pairs and
  the copy does not reread metadata. More rows use the original large
  copy and sort path. An insufficient buffer still reports the count and
  does not touch output. Field update and relation merge require increasing
  slots. Owned roots are traversed in order and matched by full HWND.
  Callback and payload roots can be out of order and need exact searches.
  A direct slot lookup cannot exclude stale generations or foreign owners.
* P5 combines row and field scratch, pins each property and samples its
  client state under one shared lock, and keeps the precommit identity
  check. Name retirement runs for actual tickets and old names.
* P6 requires the current property again after reentrant menu preparation.
  The graph publishes the required receiver before callback dispatch.
  The standalone refresh remains for a missing object owner or inactive
  domain. Preserve menu refresh, callback cache restoration and pin release.
* P7 keeps the two real peeks and taskman receive calls. A separate
  diagnostic stack run with frame pointers grouped all 714 refreshes in
  the 1–14 second interval after SOL visibility. Fifty-one cycles each had
  five lifecycle peeks, four bridge receives inside xxxUserYield, one
  SendMessage, one pre-dispatch publication, one scheduled return from
  WaitMessage, one CallMsgFilterW and one DispatchMessageW. Those last
  three account for the old unexplained three per cycle. The scheduler
  return discharges actual wait debt. The filter and dispatch can call out.
  An empty filtered peek can dispatch a synchronous send and nested yield.
  The task lifecycle fixture now requires both that send and the empty
  result. No suppressed native call or guessed return.
* P8 keeps full observation. The callback and explicit payload do not
  bound sibling order, implicit owner/layout effects or the effects of
  synchronous calls. Existing local field and relation commits already
  specialize the transaction when topology permits. The original full
  acquisition remains necessary on misses.
* P9/P10 keep WND to WW state, state2 and fnid and reverse hMod16
  synchronization on unchanged observations. A caption can change alone.
  Existing publication exclusivity protects the current name comparison.
  Writers still use the name lock and borrowed buffers retire after readers.
  The creation fixture mutates only the destinations, then changes to a
  long and an empty title without changing the sampled row.
* P11 skips only blocks of eight empty HWNDs, preserving the slot owner,
  menu distinction and creation/retirement window states. A short local
  array handles up to 32 roots. No persistent live count or second index.
  Total scan remains linear in the high-water mark. The extracted x86
  benchmark with simulated native and guest reads measured 13 live slots
  at high-water 64 and 60000, alternating four rounds, medians in µs
  7.627 → 4.070 and 119.037 → 26.988. With 32 and 65 live slots the
  medians were 18.895 → 7.680 and 61.872 → 38.384. For 13 rows, metadata
  reads fell from 39 to 26 and root/row/field heap blocks from 3 to 1.
  Requested bytes fell from 5468 and 245212 to 5200. These are isolated
  costs. See t503-local/b6 under build.

## Matched replay

Real applications, private desktop, serial short staging, release CPU profile.
Two fresh processes per variant per application, two openings per process.
The uninstrumented order was A B B A. A is T502 and B the joint candidate.
Full 15 second observations were retained. Entries are medians of two runs,
in ms. Open is command to visible. Paint is elapsed to last changed frame
in the capture samples, a stabilization proxy, not exact display latency.
Steady CPU is the game thread between the second and last visual CPU
samples. Close is command to disappearance. Recovery is the subsequent
parent ping interval. Each wall/CPU pair uses thread CPU, not process CPU.

| Case | Round | Version | Open wall / CPU | Open wall range | Paint | Steady CPU | Close wall / CPU | Recovery wall / CPU |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sol | 1 | A | 317.6 / 211.0 | 303.1–332.1 | 351.5 | 297.0 | 32.7 / 31.0 | 10.9 / 8.0 |
| sol | 1 | B | 293.2 / 203.0 | 276.6–309.7 | 328.5 | 258.0 | 35.4 / 31.0 | 6.6 / 8.0 |
| sol | 2 | A | 67.2 / 62.5 | 64.8–69.6 | 101.5 | 234.5 | 33.7 / 31.5 | 6.9 / 7.5 |
| sol | 2 | B | 70.6 / 62.5 | 69.2–72.0 | 109.5 | 109.5 | 33.9 / 23.0 | 9.0 / 0.0 |
| custom | 1 | A | 100.8 / 85.5 | 93.7–108.0 | 133.0 | 47.0 | 36.0 / 31.0 | 12.9 / 16.0 |
| custom | 1 | B | 101.0 / 93.5 | 96.7–105.4 | 140.5 | 70.5 | 31.8 / 31.0 | 7.6 / 8.0 |
| custom | 2 | A | 66.5 / 54.5 | 56.9–76.0 | 93.5 | 55.0 | 32.2 / 31.0 | 6.4 / 7.5 |
| custom | 2 | B | 70.5 / 62.5 | 64.1–76.9 | 117.5 | 39.0 | 34.4 / 23.0 | 7.1 / 8.0 |
| scores | 1 | A | 76.8 / 70.5 | 75.8–77.9 | 132.5 | 62.5 | 34.9 / 23.0 | 9.2 / 16.0 |
| scores | 1 | B | 74.1 / 55.0 | 66.7–81.6 | 132.5 | 109.5 | 33.8 / 32.0 | 5.6 / 7.5 |
| scores | 2 | A | 69.3 / 62.0 | 67.4–71.2 | 85.5 | 86.0 | 31.3 / 23.5 | 9.6 / 8.0 |
| scores | 2 | B | 71.6 / 47.0 | 68.4–74.9 | 117.0 | 46.5 | 32.2 / 23.5 | 11.7 / 8.0 |

Focus probe on a separate full round, initial to WM_NEXTDLGCTL. All focus targets belonged to the dialog.

* sol 300 → 302.
* custom 1 → 141.
* scores 1 → 777.

## Diagnostic samples

Separately built counters, no latency claims. Opening uses before to visible,
steady uses the second through last visual snapshot, close uses painted to
closed. Report local captures, total window-info and class queries, heap
allocation/free calls in the two publication units, local field/relation
commits, and retirement sweeps. Other modules and native USER allocations
are outside these counts. A preliminary diagnostic shared a legacy counter
and was discarded. A dedicated set of slots was used below.

| Case | Round | Phase | Variant | Local calls | Captures | Info / class | Alloc / free | Field / relation | Sweeps |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sol | 1 | opening | A | 135 | 2297 | 4632 / 2316 | 762 / 730 | 4 / 14 | 135 |
| sol | 1 | opening | B | 138 | 2891 | 2920 / 2920 | 512 / 474 | 4 / 14 | 138 |
| sol | 1 | steady | A | 778 | 16338 | 32676 / 16338 | 3890 / 3887 | 0 / 0 | 778 |
| sol | 1 | steady | B | 784 | 20384 | 20384 / 20384 | 2352 / 2352 | 0 / 0 | 784 |
| sol | 1 | close | A | 96 | 1880 | 3760 / 1880 | 483 / 527 | 2 / 3 | 96 |
| sol | 1 | close | B | 98 | 2384 | 2384 / 2384 | 297 / 341 | 2 / 3 | 98 |
| sol | 2 | opening | A | 147 | 2614 | 5228 / 2613 | 805 / 786 | 4 / 16 | 147 |
| sol | 2 | opening | B | 133 | 2990 | 2990 / 2990 | 471 / 455 | 4 / 16 | 133 |
| sol | 2 | steady | A | 798 | 16758 | 33516 / 16758 | 3990 / 3990 | 0 / 0 | 798 |
| sol | 2 | steady | B | 770 | 20020 | 20020 / 20020 | 2310 / 2310 | 0 / 0 | 770 |
| sol | 2 | close | A | 96 | 1880 | 3760 / 1880 | 483 / 527 | 2 / 3 | 96 |
| sol | 2 | close | B | 96 | 2360 | 2360 / 2360 | 291 / 335 | 2 / 3 | 96 |
| custom | 1 | opening | A | 193 | 2584 | 5246 / 2623 | 1026 / 1001 | 12 / 10 | 193 |
| custom | 1 | opening | B | 168 | 2207 | 2246 / 2246 | 566 / 545 | 12 / 10 | 168 |
| custom | 1 | steady | A | 210 | 3150 | 6300 / 3150 | 1050 / 1050 | 0 / 0 | 210 |
| custom | 1 | steady | B | 210 | 3150 | 3150 / 3150 | 630 / 630 | 0 / 0 | 210 |
| custom | 1 | close | A | 108 | 1447 | 2894 / 1447 | 545 / 572 | 2 / 5 | 108 |
| custom | 1 | close | B | 107 | 1441 | 1441 / 1441 | 326 / 353 | 2 / 5 | 107 |
| custom | 2 | opening | A | 166 | 2185 | 4370 / 2185 | 872 / 863 | 12 / 14 | 166 |
| custom | 2 | opening | B | 209 | 2830 | 2830 / 2830 | 669 / 657 | 12 / 14 | 209 |
| custom | 2 | steady | A | 225 | 3375 | 6750 / 3375 | 1125 / 1125 | 0 / 0 | 225 |
| custom | 2 | steady | B | 217 | 3255 | 3255 / 3255 | 651 / 654 | 0 / 0 | 217 |
| custom | 2 | close | A | 114 | 1483 | 2966 / 1483 | 575 / 602 | 2 / 5 | 114 |
| custom | 2 | close | B | 108 | 1447 | 1447 / 1447 | 329 / 356 | 2 / 5 | 108 |
| scores | 1 | opening | A | 114 | 1752 | 3560 / 1780 | 653 / 616 | 5 / 12 | 114 |
| scores | 1 | opening | B | 142 | 2279 | 2307 / 2307 | 509 / 469 | 5 / 12 | 142 |
| scores | 1 | steady | A | 210 | 3990 | 7980 / 3990 | 1050 / 1050 | 0 / 0 | 210 |
| scores | 1 | steady | B | 210 | 3990 | 3990 / 3990 | 630 / 630 | 0 / 0 | 210 |
| scores | 1 | close | A | 94 | 1660 | 3320 / 1660 | 473 / 524 | 2 / 3 | 94 |
| scores | 1 | close | B | 94 | 1660 | 1660 / 1660 | 285 / 336 | 2 / 3 | 94 |
| scores | 2 | opening | A | 169 | 2802 | 5604 / 2802 | 910 / 885 | 5 / 15 | 169 |
| scores | 2 | opening | B | 118 | 1833 | 1833 / 1833 | 419 / 394 | 5 / 15 | 118 |
| scores | 2 | steady | A | 210 | 3990 | 7980 / 3990 | 1050 / 1050 | 0 / 0 | 210 |
| scores | 2 | steady | B | 210 | 3990 | 3990 / 3990 | 630 / 630 | 0 / 0 | 210 |
| scores | 2 | close | A | 98 | 1684 | 3368 / 1684 | 493 / 544 | 2 / 3 | 98 |
| scores | 2 | close | B | 94 | 1660 | 1660 / 1660 | 285 / 336 | 2 / 3 | 94 |

## Decision and limits

All 24 uninstrumented modal intervals had matching class, control ID,
visibility and text sets, final image hash prefixes 26badd96 (SOL),
1e339913 (Custom), 3b6f929d (Scores), close and parent ping. The six
additional focus runs changed focus after the observation period.
Native creation and unwind passed the create group under build/t503/ft0.
The task-lifecycle and graph-snapshot cases passed under ft1 and ft2.

Steady local attempts used five allocation calls before and three after.
Each sampled row needed two window-info calls before and one after.
Custom and Scores retained 15 and 19 steady rows per call respectively.
SOL measured 21 and 26. These are process observations including
non-dialog windows. Both dialogs had the same 13 visible children.
The extra five observed identities were not individually identified.
Normalize counts per row and attempt. No steady field or relation commit
or fallback explains the difference. Even with more sampled rows,
SOL's second steady window-info count fell from 33516 to 20020.
Neither the 50% repeat nor the 90% steady **capture** target was reached.

Repeat visibility medians grew by 3.4, 4.0 and 2.3 ms. All repeat ranges
overlap. Repeat thread CPU changed by 0, +8 and -15 ms, and stabilization
by +8, +24 and +31.5 ms. CPU ticks are about 15.6 ms and the observer's
visibility interval is 25 ms. The second opening of SOL made 147 vs 133
local calls, with equal field and relation work. No extra submission,
retry or wait was added. A small end-to-end slowdown cannot be excluded
with two runs. Retain the measured reductions in native calls and scratch
allocation without claiming faster interaction across applications.

## Physical and mirror budget

B remains 411 files. Working text moved from 39708 lines / 1728620 bytes
to 39767 / 1730818. Capture +5 / +96, domain +21 / +730, object bindings
+24 / +1151 and words +9 / +221. C1 remains 197 files, 54601 lines,
1773477 bytes. XP counted points / lines remain C1 208 / 993 and C2
2707 / 7123. Guest 1746 unchanged. No mirror or interface changes.
No benchmark counter or special compiler profile was shipped.

Large from B t503s1a passed 826 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 78s / 26s / 9s / 6s / 586s.
Package manifest SHA256 7db43fe70688a420c44b748404396c99a49f040fcf637775dd6a784828e60c8f.
