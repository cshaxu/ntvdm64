# P21 main baseline integration

Owner requested the latest committed main worktree baseline in the independent
S26 tree. Main was pinned at `80586402bc015ab3812fb0701f6aad8fa8a8eac9`
(S25 P62); S26 parent is `5f127ec8cb3db6d46b0ca49dab4776a9bab9a4c9`
(P20). Use a two-parent merge, without rewriting either history. Main's
uncommitted changes are excluded. This does not merge S26 back into main.

## Conflict decisions

- Preserve S26's scoped targeted-test policy and main's updated generic
  production-file Full checkpoint. The S26 override continues to apply.
- Keep S26's active packet and audit pause at54/99; import S25 supporting
  evidence without introducing a second active packet.
- Combine the bitmap fixture's two initialization states and restored clres
  source projection with main's real WU32LoadBitmap thunk integration.
- Preserve native-controls linkage for the original default-window fixture
  while importing main's additional native default-window test target.
- Preserve P20's strong native USER32 test imports while importing main's
  native dialog creation fixture. These are test-only combined-image bindings.
- Rebuild publication assets from the merged source. Neither parent's binaries
  are evidence for the merged product.

## Ledger identity reconciliation

Both branches independently allocated five matching identifiers to different
source points. S26 identifiers are preserved. Main's records are retained with
this exact mapping, applied to both the primary and pending-decision registers:

| Main historical ID | Merged ID | Source |
| --- | --- | --- |
| X08290 | X08303 | dpmi32/int31.c watchpoint return |
| X08291 | X08304 | dpmi32/dpmi32.h width context |
| X08292 | X08305 | dpmi32/int31.c exception context |
| X08293 | X08306 | dpmi32/stack.c frame return |
| X08294 | X08307 | dpmi32/stack.c flag width |

Historical receipts retain their original time-local evidence. The S25 audit
reference uses the reconciled identifiers. All other rows were merged by
three-way record comparison; no conflicting same-identity decisions remained.
Fully restored pending rows were not resurrected.

## Source accounting

All3101 mirror source hashes match the merged file ledger. Non-mvdm remains
713points/28790lines across72 differing files of282. Mvdm-host becomes
1374points/6446lines across175 differing files of1073. Non-guest total is
2087points/35236lines across247 differing files of1355. Guest1746 files remain
byte-identical. Relative to P20, the +5points/+21lines are imported main DPMI
changes, not new S26 adaptations or a reversal of S26 reductions. S26's
historical delivered reduction remains165points/4118lines.

Validation and publication are recorded in the delivery receipt after running
on the final merged source. No Full run or next audit file is authorized here.

## Delivery verification

[Receipt](p21-result.json): cached full build exit0;13images published to this
worktree assets and O:/tmp/n821 with26matching hashes. Native control suite,
real Win16 control phases, bitmap thunk/conversion/failure cases, window-borrow
lifecycle, native dialog creation, template parsing and native default-window
checks pass. No Full run.

Initial native fixture build failed because main's new template fixture selected
all of clres.c under its former dialog-only compile environment. The test now
projects the exact current template walker and modal entry through the existing
source-projection facility; product code is unchanged. The final native suite
was rerun after replacing a hardcoded main-tree fixture include with NTVDM_REPO.
Neither parent's test evidence was substituted for final merged-code results.
