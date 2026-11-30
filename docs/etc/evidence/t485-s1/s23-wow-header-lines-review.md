# S23 P20 WOW shared-header original-line recovery

DIR files51-60. The fixed XP SP1 raw Git objects are the reference. All140
remaining points were inserted numeric line directives; there are no added
algorithms, changed ABI declarations or omitted unconditional source units.

| File | XP blob | Before points/lines | After |
| --- | --- | --- | --- |
| inc/wow.h | 59426a2d2dad14dcb7c0c2280abcff2431479b2d | 22/22 | 0/0 |
| inc/wowcomm.h | 0490fef9117fec328e0f088e6bcce0dae65f3da1 | 1/1 | 0/0 |
| inc/wowfax.h | 4a2d8c4219928a51b8332dfdfc3a7e9d19966963 | 3/3 | 0/0 |
| inc/wowinfo.h | c26196a4f88ca82782f3b191cdb8e7176a2e560e | 1/1 | 0/0 |
| inc/wowkbd.h | 45f0c51a28b89185c3a80c4f571e4f4fd3d47ff3 | 1/1 | 0/0 |
| inc/wowkrn.h | 56e0b6a47ab06fddd63fdb6f61c5486684c55069 | 13/13 | 0/0 |
| inc/wowmmcb.h | b270d4c2404a4467b05fd0680ee1c6b2c1f08ca5 | 1/1 | 0/0 |
| inc/wowmmed.h | bc26f71ed89b52791425922258df986d717162b9 | 9/9 | 0/0 |
| inc/wowsnd.h | d1a3768b76b68804e3f20242dd2d73ca6bb307b6 | 7/7 | 0/0 |
| inc/wowusr.h | 0396ec944eeb468252b419449d1fae36bf685edd | 82/82 | 0/0 |

## Evidence and decision

X00342-X00481 are fully restored, not retained or pending. Former line markers
compensated for compressed original excluded branch bodies; diagnostic drift
alone does not establish necessity. Each file now retains the exact original
nonexcluded bytes and physical line positions, with only existing original
excluded bodies replaced by the same error markers and original line extent.
No new condition was introduced and no original text was deleted to merge blocks.

build/t485-s23/p20/*proof.json records original blob, before/after hashes,
meaningful-content equality after removing only blank lines and numeric line
directives, and exact preservation of error markers. Full census rechecks all
3086 current source hashes. Original guest1746 remain unchanged. The seven
supported header families and all current consumers retain the same declarations;
actual cached product compile and package runtime verification are recorded in
the final receipt. Source comparisons alone are not runtime acceptance.

## Checkpoint

Files60/429;481 ordered initial points plus5 associated points =486/7321,
6835 remaining. Pending227audit+12audio=239; approved retention0.
Delivered reduction140points/140lines; cumulative delivered through P20 is259/518.
Cached full build0, dual26 hashes and60-file Full28/28 pass. No product
queue, callback, state machine, ownership change or guest rebuild was added.

Final delivery: [P20 receipt](s23-p20-result.json).
The first Windows PowerShell preparation failed before guest copy or product
gates. PowerShell7 retry passed; no passed gate repeated.
