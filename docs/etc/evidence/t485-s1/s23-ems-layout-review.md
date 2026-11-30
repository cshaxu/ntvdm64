# S23 P44 empty-floppy and EMS original layout

## Scope and original evidence

Files161-164 in existing DIR order; fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw blobs.
[Per-file identities and point dispositions](s23-ems-layout-points.json)
record the original object, before/after hashes and raw census.

|File under softpc.new/base|Before points/lines|After|Net points/lines|
|---|---|---|---|
|disks/gfi_mpty.c|12/12|0/0|-12/-12|
|disks/gfi_sflp.c|1/1|0/0|-1/-1|
|disks/gfi_test.c|2/2|0/0|-2/-2|
|dos/emm_mngr.c|25/27|1/3|-24/-24|

The three GFI files retain every original nonexcluded byte at its original
position. Existing12/1/2 error exclusions remain. No missing-device command,
drive-status or reset behavior changed. These were numeric line directives,
not functional repairs. Original excluded bodies retain their physical extent
with the same error and blank lines; none is newly admitted or excluded.

## EMS necessity and smallest retained boundary

X02032-X02056 reviewed as a complete file. Original XP ccpusas4.c:815 and873
calls LIM_b_write and LIM_w_write for SAS_MM_LIM in phy_w8/phy_w16.
The actual worker compile selects NTVDM, CCPU and LIM; build.ninja's
unit_obj_dos_emm_mngr_obj records the production compiler inputs. XP's
ifndef NTVDM would remove the original providers from this selected graph.
That is an actual original-provider/link boundary, not an adaptation depending
on itself. Preserve original patch_one_page_partial, patch_pages and the
LIM_b_write/LIM_w_write/LIM_str_write functions without new implementations.

Replace the expanded outer condition plus nested profile assertion with the
original ifndef NTVDM, the same unsupported-profile error, and elif
defined(CCPU). Non-NTVDM still errors, NTVDM+CCPU selects the original bodies,
NTVDM without CCPU excludes them. All24 preexisting error strings remain.
The one line1881 anchor preserves original logical positions after this
necessary insertion; line drift alone does not establish the boundary's need.
No queue, state, callback, dependency, function ABI or guest changed.

X02055 remains pending, minimized to1point/3added lines. X02054 and all other
38 fully restored register rows leave the active list; merging two old guard
fragments is not misreported as approving the remaining boundary.

## Measurement integrity

Move the inventory tool's existing nonexclusion recognition for this profile
assertion before conditional pairing. Its original function block is retained
under the elif, not removed: the assertion must not mask that original body.
An independent comparison using the previous23 fixed exclusion ranges also
measures exactly1point/3lines. The full census checks every other file has
unchanged hash, raw/nonerror counts and exclusion count; no metric scope changes.
The preliminary pre-adjustment inventory is diagnostic only, not acceptance.

Census1340non-guest/797byte-identical/903nonerror-identical/437different,
6722points/45089lines, deleted33275/added11814. Delta from P43:
files0,byte0,nonerror-identical+3,different-3,points-39,lines-39,
deleted0,added-39. Guest1746 byte-exact XP originals remain unchanged.
Audit164/429 files,2056 ordered initialpoints+5 coupled=2061/7321;
5260 initialpoints remain. Pending501; approved-retain0.
Cumulative audit reduction1573points/1990lines includes this delivered39/39 batch.

## Delivery status

Cached full build and dual publication passed. Final-package independent
INT67 Mapping and CallReturn probes passed with normal exit. All3086 source
hashes,1746 raw guest originals,26 publication hashes and13 UUID-only test
derivations passed. Governance and git diff --check passed; the commit containing this record
is the P44 delivery.
[Delivery receipt](s23-p44-result.json) preserves identities and actual results. Last Full checkpoint160; next170. P43 Full32 evidence
is retained but is not relabeled as this package's Full result.
