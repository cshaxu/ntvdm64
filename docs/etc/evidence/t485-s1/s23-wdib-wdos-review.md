# S23 P85 DIB and DOS boundary review

Files354-355 continue DIR order. All source references are pinned XP raw Git
objects; no original guest changes. Formatting only changed locally.

| File | XP blob | Nonerror before/after | Raw before/after | Checked original mappings |
| --- | --- | --- | --- | ---: |
| wow32/wdib.c | 272feb1cd56e1b1d41e1f1be205b603cd8d77c70 | 5/6 to1/2 | 5/10 to3/6 | 683 |
| wow32/wdos.c | b41d2dd22846a314e60d4126eb89d967a5eb7be3 | 4/6 to2/4 | 4/36 to7/54 | 955 |

Counts are points/changed lines. The wdos raw increase reflects restoration of
the original excluded-body extent, splitting byte alignment, not added behavior.
wdib's two original i386 alternatives and wdos's literal #if0 remain #error
excluded. Meaningful source lines are identical before/after. Proofs and raw
before/original bytes are in build/t485-s23/p85/{wdib.c,wdos.c}-proof.json.

## DIB complete-file decisions

X06557/X06558/X06560/X06561 are redundant diagnostic directives around
already one-line original branch bodies. Restore physical extent and remove
all four. No selected code or excluded-configuration behavior changes.

X06559 remains one point/two lines pending owner decision. W32HandleDibDrv
creates hbm with CreateDIBSection, may select it into hdcMem, and can fail later
in mapping, guest callback or W32AddDibInfo. Its finally deletes hdcMem before
handling hbm. Thus DeleteObject releases this native GDI bitmap; CloseHandle
is the wrong resource-family release and cannot substitute for it. Files and
sections still use CloseHandle. Original normal success ownership is untouched.
This is a concrete resource-API defect in the original failure path, not
diagnostic drift or an adapter dependency. Changing a single call is smaller
than introducing a resource wrapper or rewriting the original cleanup.

Existing test/integration/wow_dib_failure_cleanup_test.c obtains real native
DC/file/section/bitmap resources and inserts the exact production finally
body. It checks success/failure at five acquisition prefixes, invalid-handle
exceptions, GDI resource count and kernel-handle lifetime. The original faulty
call would leave the bitmap count elevated or report invalid-handle exception.
tools/build/fixtures/wow-dib-contracts.cmake extracts that exact body and also
provides the separate retirement contract; neither is whole-guest proof.

wdib SHA256 before0f16698b4ebba8a6fb298c9e6c650eef4fce8230fe53021dab72307b6c9279bf,
afterb0ec201e050c2c437c1f48487312d92f81232d60d2011a01c5ebf828f07c7381.

## DOS complete-file decisions

X06567/X06568: restore original #if0 body extent and remove redundant line
directives. The excluded time algorithm is not newly compiled or deleted.

X06562 (one point/two lines) uses existing demexp.h instead of a conflicting
local declaration. X06566 (one point/two lines) makes the other DEM call cdecl.
Actual final worker map binds _demClientErrorEx to demerror.obj and
_demSetCurrentDirectoryLCDS to demlfn.obj in original-mvdm-dem. Final WOW32 map
imports the same cdecl names (__imp__demClientErrorEx and
__imp__demSetCurrentDirectoryLCDS). WOW profiles.cmake supplies /Gz. The
unqualified XP local declarations would request stdcall decorated functions
and disagree about argument cleanup, even if an alias hid the linker failure.
Both have actual calls in wdos.c (error handling and current-directory update).

The earlier [export ABI review](s23-export-headers-review.md) independently
records the original DEM provider/default mismatch; current P84 map symbols
were rechecked. Keep one shared error-function declaration and the existing
local directory declaration. Changing all DEM or WOW defaults affects other
exports/callbacks; forwarding thunks or duplicated headers add complexity.
These two minimal ABI residuals remain pending owner decision. No function
body, unselected-but-retained helper or original unconditional declaration
group was removed. This is direct provider ABI evidence, not circular use of
the current adapter as its own justification.

wdos SHA256 before19f307e106be3138c4366bdabd47c46f74fed38d29559e370a6e408626aba245,
aftercda779b0d128004849fe1595e89af8410a74e4e9227a338e643d4e79893f1e76.

## Delivery status

Both whole files are reviewed locally. Six whole format points restored;
three semantic residuals pending. Format-only work joins the existing P85
batch; build, dual publication and final-code targeted tests are not yet run.
Do not count these files or their restorations as delivered until that batch
completes. Source mapping/token checks are separate from runtime acceptance.

## P85 delivery

Cached full build0, dual26 hashes, eight core cases and Full32/32 passed.
[Receipt](s23-p85-result.json) supersedes local delivery status above.
360/429 delivered; batch -18points/-20lines;43 residual rows pending.
