# P22 main integration

The owner requests integrating the complete S26 branch into main, a new full
five-step delivery, preservation of untracked evidence and removal of the
independent worktree, then continuation from file55. This is not S26 closure.

## Inputs and merge decisions

- Main:4a71661c70955f278d462aef3ceb570be8f57528 (S25 P63 closure).
- S26:f57030b94bb1c7262443d1e4626d5d6927d7c614, verified on origin.
- Both histories remain intact through a two-parent merge. S25 P63 changed no
  production source; all production integration is the delivered S26 source.
- No production or test source conflicts occurred. Release images/manifests
  are rebuilt from main rather than selected from either parent's binaries.
- CURRENT retains one active S26 packet and the completed S25 closure. P22 is
  the owner's explicit Full checkpoint; later ordinary batches remain targeted.
- Preserve the P21 identity mapping X08290-X08294 to X08303-X08307 for S25.
  Do not renumber S26 or replace either historical delivery receipt.
- The concurrent WOW performance proposal, evidence, screenshots and shared
  index addition are preserved separately, not included in this delivery.

## Evidence preservation

The independent session confirmed it stopped and had no remaining build/test
processes; ignored files were confined to build. Its build/t485-s26 investigation
scripts, original logs, comparisons and test evidence are copied to the same
relative main-tree path. Persistent .ninja/.ccache and reproducible .tools caches
are not migration inputs. Copy forbids overwriting existing files; all9167 source evidence files match SHA256 (648396711 bytes).
Detailed manifests and process records live in build/t485-s26-handoff.
The initial restricted copy stopped after61 files; the resumed no-overwrite
copy completed the rest. After merge fd6871d65 was pushed, both copies were
rehashed and the reviewed old build directory was removed. Non-force
git worktree remove completed; other worktrees and the remote S26 branch
remain. See removal-result.json in the handoff evidence directory.

[Integration receipt](p22-result.json).

## Verification state

Cached full build and dual publication passed. Published package is
9F7DE1EB-FED7-4F23-8A01-78AC205BEDE2;26 hashes match. Full passed33/33, exit0.
The42 native WOW control cases also passed, exit0. The isolated Full images
differ only by their single package identity; all13 equivalences were checked.
Win95 exit1 remains its approved boundary, not a claimed normal exit0.
Merge fd6871d65 is pushed. Independent-worktree retirement is complete.
P21 targeted successes and S25 Full33/33 are historical evidence only; neither
is acceptance of the new integrated package.
S26 progress remains54/99files, actual reduction165points/4118lines. File55
has not started. Remaining45 files continue in the frozen order after delivery.

## Mirror accounting

The unchanged scanner remeasured all3101 mirrors against pinned raw XP objects:
1355non-guest files,816byte-identical,1108identical after proved exclusions,
247different,2087points/35236lines (28453removed/6783added),0unresolved masks.
Main P63 was1340/798/1066/274 and2255points/39366lines (32350/7016).
Delta:+15files,+18byte-identical,+42exclusion-identical,-27different,
-168points/-4130lines (-3897removed/-233added). Newly imported original files
are population additions, not deletion of mirrors. S26 actual reductions
165/4118 remain separate from the three-point/twelve-line mask correction.
All production source bytes equal f57030b94; integration itself adds no
production change on top of S26. Original guest1746 files remain exact.
