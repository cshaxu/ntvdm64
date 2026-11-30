# S23 P41: withdraw bulk-only retention and restore original calls

## Corrected conclusion

The initial sevid016/017/018 reviews incorrectly treated a direct generated
bulk-entry allocation failure as sufficient production necessity. The later
sevid019 counter-review supplied an overlooked reachability constraint.
This record supersedes those eight provisional conclusions, retaining the
original negative diagnostics as historical evidence only.

## Current full call chain

`ega_writ.c` registers Glue_writes through gmi_define_mem. That function in
ccpusas4.c stores both scalar and bulk callbacks, but read_b_move_ptrs,
read_w_move_ptrs, read_b_fill_ptrs and read_w_fill_ptrs have no consumers.
The selected sascdef.c vector dispatches fills and forward moves to original
CCPU loops in ccpusas4.c, which call scalar store/storew/storedw. The glue
bulk wrappers have definitions and table registrations, not another direct
production caller. Generated move helpers are called only by their bulk
wrapper/decomposition families; scalar write cases do not enter them.
The existing real-provider fixture already exercises those actual SAS loops
for all five CHAIN2 table choices, parity and byte/word/dword widths.

Therefore the old direct-call leak is real but does not establish a needed
adaptation for modern product access. Original unused code is preserved,
not deleted. Scalar byte/word cleanup still executes and its separate
allocation/correctness evidence remains valid.

## Exact restoration

| File | Point and original line | Nonexcluded diff before/after |
| --- | --- | --- |
|sevid016.c|X01850:4421|4points/12lines to3points/8lines|
|sevid017.c|X01852:1234; X01856:2168; X01858:2708|11points/36lines to8points/24lines|
|sevid018.c|X01862:1172; X01864:1712; X01868:2659; X01870:3199|9points/32lines to5points/16lines|

Each goto/blank pair is replaced with the exact two original XP lines.
All physical line positions stay identical; no#error or#line change.
Total delta minus8points/minus32diff lines (minus16deleted/minus16added).
No new provider, algorithm, ABI, condition, shim, queue or state is added.
Source before/after hashes and exact ranges are recorded in
`build/t485-s23/p41/bulk-restoration.json`.

Eight restored IDs are removed from both active difference and pending
decision registers; this record preserves their disposition. Other points
retain their individual identity and minimality evidence. Original guest
is untouched. Source closure is evidence for the restoration; final cached
build, dual publication and actual SAS regression are still required for
delivery. Prior P40 Full is not reported as testing this changed source.

## Delivery outcome

[P41 receipt](s23-p41-result.json) closes the delivery requirement: cached build, dual26 hashes, real CCPU SAS regression and final-package Win31 roundtrip/normal exit passed. All8restorations are delivered; no Full rerun is claimed.
