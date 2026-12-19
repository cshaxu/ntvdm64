# T504 production mirror review

Baseline 898fd3a15, XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
The [main register](t485-s1/s22-points.csv) and [live differences](t485-s1/s22-pending-decisions.csv)
remain the only two registration tables. Local work files under build/t504
use census-local IDs. Reconcile by full path and original start before
using a permanent ID. Criteria are in the [plan](../../proposals/proposal-mirror-diff-necessity-001.md).

## Inventory and method

Run tools/audit/inventory-host-mirror-diffs.mjs against the pinned blobs
and the T501 S13 exclusion witnesses (0611139e2). Opening m0 includes
2984 tracked inputs including two README files. For closing m2, take
keyba.c out of the reference input alone. The older witness transport
could not disambiguate a repeated guard after a single #line deletion.
Recompute that file directly against XP. All 82 masks (81 logical anchors
and the exact arm at XP 2884–2890) match. The complete 3634 path, original
range and error-location tuples match after shifting subsequent keyba.c
physical positions one line. Zero unresolved. No baseline masking change.

| Scope | Physical files | Text lines | Working bytes | Charged points | Charged lines |
| --- | ---: | ---: | ---: | ---: | ---: |
| B | 411 | 39767 | 1730818 | outside | outside |
| C1 | 197 | 54601 → 54504 | 1773477 → 1772065 | 208 → 201 | 993 → 982 |
| C2 host | 1039 | 411350 → 411349 | 10512100 → 10512089 | 2707 → 2706 | 7123 → 7122 |
| C-VID selected | 37 | 127339 | 6123713 | 70 | 281 |
| C-VID pinned | 37 | 127490 | 6131817 | reference | reference |
| Guest | 1746 | 780825 | 26960114 | 0 | 0 |

Text counts exclude NUL-bearing inputs and README metadata. Bytes include
binary inputs. Guest identity only, 1746 byte matches. Host 621 identical,
773 identical after exclusions, 266 changed. Host +5513/-1610 → +5512/-1610.
C1 identical 56, omission-only 87 → 89, charged files 54 → 52. C1 lexical
2242 / 87395 → 2227 / 87470, omitted side 86402 → 86488. Fixed alignment
preserves all apparent replacements. In nine C1 headers an independent
ordered-subsequence check finds 15 points / 38 lines of repeated XP text
without any new behavior. Four more positions in mixed files align with
XP. They stay in the totals. No alternate matcher or credit for omissions.

The combined 2985 points / 8397 lines fell by 8 / 12 to 2977 / 8385.
No new site, callback, adapter, definition or build substitution. Recheck
all 2915 physical points in the admission inventory against the three
owner analyses (build/t504-c1, t504-c2, t504-wow review.csv) and compare
all 37 template pairs with the same editBlocks. The older backlog had
3158 entries. Retire or consolidate 285 stale coordinates and register
104 missing current coordinates, including the T500 cross-page JFT and
T501 WinMM boundaries. Audit confirmed equality of keys in both directions,
one active ID per point and remaining widths summing to 8385. Historical
IDs and evidence remain. The 59 approved repairs with current retain decisions
and two retained sites with bug-repair direction have distinct status and
authorization fields. The stale COMMAND description on X05126 was corrected.

## Necessity and minimality

* C1 covers 52 ABI and 129 product boundaries plus 27 omission or residue
  findings. The six-file cleanup removes abandoned comments, blank remnants
  and the unreferenced DBGPRINT macro in shimdb.h. Restore the original
  netlib include line with its XP comment. Do not bring back the unused
  helper. In clres.c upOldIcoCur aliases upbih, so reversing the assignments
  would expose the stack Fake object. The selected Edit GDI offset and
  CRT paste calls keep one signed calculation and one CR scan, preserving
  overhang and bare LF semantics ([A/W coverage](t501-s10.md)).
  WOW shim database consumers need eight arguments and the matching
  72-byte data contract. BaseCheckVDM and GetNextVDMCommand reach the
  common service via the XP caller, including reentry completion. The WOW
  aliases, callbacks and dialog, class, edit, task and menu contracts are
  still required in the x86 worker even with native x64 launchers.
* C2 WOW32 covers 40 ABI and 370 product sites in 42 of 201 files.
  Reconciled 408 functional groups / 1583 lines to the
  [prior scope](t495-s17-p192-scope.csv), plus 262 lines of diagnostic
  compensation including two standalone FASTBOPPING sites in wcall16 and
  wkman. Local excluded-arm guards are mandatory. Removing just the
  resets moves SaveIp or subsequent locations. WU32SetWindowText had
  already retired its redundant LastError handling. AddParamMap and
  ParamMapUpdateNode still require acquisition before fault-capable
  mapping and balanced rollback on reentry ([fixture rationale](t495-s17-p122.md)).
* Other host sites cover 1681 build and diagnostic, 569 product, 37 hardware
  and ten reproduced runtime cases. 1429 single-line insertions were
  checked along predecessor branches. 1328 immediately shift every modeled
  path and 100 have mixed paths. This is structural evidence, not an
  assertion that every possible configuration ran. X11372 alone restates
  the existing location. Remove keyba.c physical 2570, XP 3080.
  Real SPC386 and SPC486 compiles passed. Before and after /E yields 45345
  nonempty logical rows with identical SHA256
  0d7ca33fc5f9d43758082e30887c25ee3d15a6ad7b5d6d9829251989b1ce8bd7.
  The isolated !NTVDM branch still reports C1189 at 3081. Other retained
  differences include [JFT handling](t500-s16.md), interrupt and DMA
  timing, VGA addressing and [WinMM header ownership](t501-s2.md).
  No new performance-only exception was inferred from a microbenchmark.
* tools/build/worker/generated.cmake selects new/cvidc and renders private
  rule bodies using the shared renderer. CPU binding inputs in native/cvidc.cmake
  include the CPU register and video declarations. The frame, enter and
  leave templates provide per-invocation storage with continuation reuse.
  Generated reads, CHAIN2 markers and CHAIN4 selected-plane rules preserve
  width, lane and dispatch ([C-VID](t495-s16-cvid.md)). The 70 surviving
  template anchors, coordinates and widths all match. Do not count
  generated C twice. Exit-trace and page-cost diagnostic projections have
  separate targets. No production change there.
* Five tests passed via node --test test/support/cvid-templates.test.mjs
  test/support/cvid-local-storage.test.mjs. Existing independent evidence
  was reused for unchanged contracts. No claim of rerunning historical
  failures on every supported combination.

Large from C1 t504s1a passed 607 unit runs and 43 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 37s / 28s / 9s / 6s / 634s.
Package manifest SHA256 3893d7e4b30967a514473e8bd401d7e07718a3103598fe1e28aac5f483bbac3c.
