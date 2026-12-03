# T485 S26 closure readiness

Source audit and final P47 build/publication/Full are complete; owner residual
disposition remains pending. This document is not approval to retain the residuals or a claim
that S26 is closed.

## Scope and accounting

- Frozen DIR-ordered scope:99 differing non-mvdm files;881 original point rows
  plus39 replacement rows. No original row remains unreviewed.
- [Per-file closure table](closure-files.csv): original/current scale, deltas,
  source identity and existing residual review links. Evidence paths all exist.
- Current non-mvdm population:334 files,228 byte-identical,272 identical after
  matched original #error exclusions,62 differing;435 points/26637 lines.
- Full non-guest population:1407 files,869 byte-identical,1170 identical after
  exclusions,237 differing;1809 points/33096 lines (26740 removed/6356 added).
- Actual S26 source reduction:443 points/6271 lines after final delivery.
  Separate historical excluded-arm measurement correction:3 points/12 lines.
  Against the original frozen non-mvdm population, net scale changes are
  -446 points/-6283 lines. The additional67 files are recorded source/material
  admissions, not deleted files counted as restorations.
- 437 decision rows describe435 live residual points. X07661/X07671 are retained
  historical clres associations with zero remaining points and lines. P47
  reconciled their formerly split line allocations into X07660 (502 lines)
  and X07670 (53 lines), matching the actual blocks; global scale is unchanged. The live census comes from actual
  files, not sums of historical decision text.

Main measurement remains raw-byte-sensitive, including line endings, EOF and
numeric #line. Only evidence-backed matching original excluded branches are
removed from that comparison. Auxiliary descriptions never replace this total.

## Final-file result and failed alternative

[exports.c](exports-review.md):2 points/24 lines ->2 points/11 lines.
Original comments, hdrstop and excluded-arm extent are restored. The original
token-query body is untouched. Trying to restore the complete SoundSentry
wrapper failed the actual native-service link on NtUserSoundSentry despite
function COMDAT packaging and /OPT:REF. The declaration/packaging experiment
was reverted; no empty provider or false-success path was introduced. The two
remaining differences are the finite native interface include and the eight-line
private-service wrapper omission. This is a supported residual, not a failed
experiment counted as restoration.

## Verification and provenance

All334 current non-mvdm original blobs were rechecked against fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89 with zero mismatches. Current registered
source hashes and CSV contracts were checked;1746 guest source files remain
unchanged. Original guest binaries were neither modified nor rebuilt.

P47 cached product build and dual publication passed. The related original
BaseSrv lifecycle test passed using owned immutable media copies. Full passed on the final package; a previous batch's Full was not substituted
for it.
Evidence is under build/t485-s26/p47; [final receipt](p47-result.json) records all gate results.

The integrated branch f57030b94 is an ancestor of main. [P22 receipt](p22-result.json)
records preservation of9167 independent-worktree evidence files and its safe
removal. Current git worktree list confirms that the S26 worktree is absent;
unrelated worktrees and the remote S26 branch are retained.

## Remaining closure actions

1. P47 Full complete; retain its final-package evidence.
2. Commit/push the final batch and synchronized registers; Git history records delivery.
3. Obtain owner disposition of the435 remaining points/26637 lines. Test success
   and source review do not themselves approve residual differences.
4. Close S26 under the single CURRENT packet; S27 admission follows the approved
   queue and owner disposition. Unrelated sessions' work is preserved separately.
