# S23 P85 GDI layout and kerning review

Files356-358 continue the fixed DIR sequence. No original guest changes.

| File | XP blob | Nonerror before/after | Raw before/after | Exclusions | Original mappings checked |
| --- | --- | --- | --- | ---: | ---: |
| wow32/wgdi.c | fdc34b30e646285a7bfe18d9cc5431843c2ea85f | 2/2 to0/0 | 4/8 to2/8 | 2 | 2830 |
| wow32/wgdi31.c | d16f66ffb1e430b36567e48eed5be4eb8e497dd9 | 3/7 to1/5 | 3/14 to3/13 | 1 | 719 |
| wow32/wgmeta.c | a9d2af3340ee0650a446e8064e61d6bd2feb47ad | 2/2 to0/0 | 4/36 to10/48 | 2 | 406 |

Counts are difference points/changed lines. Restore original excluded-body
extents and remove redundant line directives. Raw alignment may split the
replaced excluded text (wgmeta); the nonexcluded byte comparison includes
every remaining newline, EOF and line directive. No selected meaningful line
changed. All existing error markers and original selected alternatives remain.
Both wgdi.c and wgmeta.c are now byte-identical outside the excluded bodies.
Build-owned exact originals/before/proofs: build/t485-s23/p85/*-proof.json.

## Complete-file point decisions

X06570/X06571: the only two nonexcluded wgdi differences are diagnostic
directives adjoining original literal #if0 bodies. Restore them; no GDI
algorithm, declaration or unselected nonexcluded helper is removed.

X06573/X06574: restore original extent of wgdi31's literal #if0 metafile
wrapper and remove its redundant line directives. No functional edit.

X06575/X06576: restore original extents of wgmeta's existing
PARAMETER_VALIDATION_16_RE_ENABLED and literal #if0 excluded bodies. Delete
both external line directives; the selected validation and metafile algorithms
match XP. These excluded bodies were already disabled by the supported build.

X06572 remains one point/five lines pending owner decision. The original
WG32GetKerningPairs allocates for requested capacity, calls native GDI, then
copies capacity entries regardless of actual return. Native GDI may return
fewer pairs or zero; untouched native buffer tail must not overwrite guest
output. The retained patch copies actual ul entries only on nonzero result.
The original putkerningpairs16 in wstruc.c always maps and flushes one guest
record even when count is zero, so merely changing its count does not replace
the zero-result guard without additional guest-memory activity on failure.
Keep the original allocation, conversion helper, free and return behavior;
the one guarded conversion is smaller than changing the shared helper's
semantics or moving original code to an adapter.

Concrete evidence is test/integration/wow_font_output_test.c: it compares the
actual native count with capacity count+3, checks untouched tail sentinels,
and verifies zero-return failure performs no output copy. The separate original
guest kerning test checks the same short-return boundary. Existing tests are
source evidence here, not a claim of a new final-code test run. This point is
a functional output-boundary repair, not a retained diff for line numbering.

## Source identities and delivery

| File | Before SHA256 | After SHA256 |
| --- | --- | --- |
| wgdi.c | faa4abdcb1a5a2eee0a73f6200d9b2e0cf5097cb78d1f844882efc116eabe12e | 5cf2b9e7c3770ba3c380aa74bd9c78d122e25d760128e05f97c3775e4feb5684 |
| wgdi31.c | b3130e99403ee3dfeb7ea49a0e98bdf735f017fc39f589b92b07a4b37e519e5a | 5d6ad909b4843b540c3e561d632e5e6a243a23297a66fde2ba70d451e5dd2fb1 |
| wgmeta.c | 62155b98ddb36df2f9a86d8c7f51e5036c7071591e1ac113f1383d0e681e9f98 | 6c6cbe7c12af7b85e4577b8dfdfcd62600cd89fec162241bd5d908132ea24c5c |

Six complete format points restored locally; one semantic residual pending.
All three entire files reviewed, no unresolved investigation assigned as a
pending decision. Format changes accumulate with P85; cached build, dual
publication, final-code tests and commit/push remain outstanding.

## Printing and GDI table follow-through (files359-360)

- `wgprnset.c` XP object `42cb4ca24ad6218eea386b7c27862982202130f9`: raw 2/32 -> 5/52; nonerror 1/1 -> 0/0. Before `9ab1bb5fa566df607fcc6472a4bfda1e17782eb370d9948cfd928f5a01477902`, after `e8b3dd0988e9749a6a80b19c0ee985fc3f37cd0bff14b9f1a51ae960b5987b86`. Preserved 1 original excluded arm, checked 436 matched nonblank diagnostic lines without mismatch. Meaningful source unchanged. X06577 restored locally; final delivery pending.
- `wgtbl.h` XP object `1e4db113547d18f23028676421289127d57e3476`: raw 2/3 -> 1/2; nonerror 1/1 -> 0/0. Before `f056b56ea8d078bc0dbef0ea4851dfec664ef5f6dca2b1d7ff6a1982b1cd1af5`, after `ab1275723ae504a98f55fab7291dc4f459281f84db9535f16ce40d05886213ae`. Preserved 1 original excluded arm, checked 17 matched nonblank diagnostic lines without mismatch. Meaningful source unchanged. X06578 restored locally; final delivery pending.

The printing conversion code and aw32GDI declaration retain their original bodies. wow32.c includes wgtbl.h. Its trailing #line had no following code and is removed; wgprnset restores the original excluded-body extent instead of retaining a selected-line marker. Raw excluded-body alignment is reported separately, not hidden in the nonerror total. No function, ABI, callback, resource lifetime or build selection changes.

## P85 delivery

Cached full build0, dual26 hashes, eight core cases and Full32/32 passed.
[Receipt](s23-p85-result.json) supersedes local delivery status above.
360/429 delivered; batch -18points/-20lines;43 residual rows pending.
