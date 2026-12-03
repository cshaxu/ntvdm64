# T485 S26 closure

Owner approved the P47 residual ledger and S26 closure on 2026-12-03.
This closes the ordered non-mvdm mirror audit, not the whole T485.

## Result and disposition

All 99 frozen DIR-ordered files are reviewed and delivered. Actual source
reduction is 443 non-excluded points / 6271 lines; the separate historical
measurement correction remains 3 points / 12 lines. The current non-mvdm
population is 334 files, 228 byte-identical, 272 identical after evidenced
original #error exclusions, and 62 differing: 435 points / 26637 lines.
Raw-byte-sensitive metrics still include line endings, EOF and #line.

The owner approval covers exactly the P47 snapshot bfd82cade:
[437 archived decision rows](approved-residuals.csv), representing 435 live
points and two zero-point historical aliases. These rows are removed from
the active pending list; main point records are approved-retain, while the
two merged aliases stay merged. Five unrelated pending rows are preserved.
Approval does not authorize future growth or newly discovered adaptations.

## Verification and delivery

[P47](p47-result.json) records cached full build, dual publication with 26
matching hashes, original BaseSrv lifecycle verification and final Full 33/33.
Product delivery bfd82cade is pushed. Closure rechecked all 3153 registered
source hashes and 26 published component hashes, with no mismatches; all
1746 guest sources remain unchanged and original guest binaries were neither
modified nor rebuilt. No source or test-input changes require a repeated Full.

[P22](p22-result.json) records integration of the independent branch, preserved
9167 evidence files under build/t485-s26, and safe removal of its worktree.
The remote branch and unrelated worktrees remain. Unrelated addon/tools and
performance changes in the shared worktree are outside this closure.

[Closure receipt](closure-result.json), [file table](closure-files.csv) and
[review report](closure-readiness.md) preserve scope, identities and evidence.

## Next stage

S27 remains the planned guest-original and final XP source/package/ledger
reconciliation in the existing T485 plan. This approval closes S26; it does
not silently admit S27 or close T485. No M/T/S packet is active between stages.
