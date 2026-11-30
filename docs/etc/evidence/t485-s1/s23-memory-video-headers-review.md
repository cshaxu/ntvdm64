# S23 P47 memory and video header review

## Scope and procedure

Ordered files181-190, X02134-X02195. P46 a0c69e162 is the delivery base.
Read pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
[File identities and point dispositions](s23-memory-video-headers-points.json)
contain raw blobs, before/after hashes, raw/excluded counts and original IDs.

|File in softpc.new/base/inc|Before points/lines|After|Existing error bodies|
|---|---|---|---|
|emm.h|6/6|0/0|6|
|equip.h|2/2|0/0|2|
|error.h|1/1|0/0|1|
|floppy.h|6/6|0/0|6|
|gendrvr.h|2/2|0/0|2|
|gfx_upd.h|9/9|0/0|9|
|gisp_sas.h|1/1|0/0|1|
|gispsvga.h|1/1|0/0|1|
|gmi.h|2/2|0/0|2|
|gvi.h|32/33|1/2|13|

The nine pure-layout files restore original selected declarations, constants,
macros and positions. Their30 numeric line additions have no functional or
modern-host boundary purpose. Existing excluded bodies keep their error text
and original extent using blank lines. Nonexcluded bytes/positions match XP;
all nonblank/non-line text is unchanged. Existing exclusions are not reopened.
The same procedure removes31 standalone anchors from gvi.h, preserving13
original exclusions and selected logical line mapping. No new conditions,
interfaces, dependencies, state machine, queue or helper implementation.

## X02193: actual chain and minimal residual

Responsibility: CPU-written CHAIN2 text/video bytes must be read from their
actual plane backing. The selected original C-VID layout is not compact text:
guest byte address a maps to4*(a&~1)+(a&1). Actual original rule entrypoints
are selected through chain2_evid and ev_glue write_bios_byte/write_bios_word.
The existing cvidc_vector_binding_fixture.c:270-285 writes guest0x100..107
through those rules and asserts characters/attributes at physical0x400/401,
0x408/409 etc, with the intervening font planes untouched. This is independent
physical-buffer evidence, not merely a test of the new macro.

Original limitation: gvi.h get_screen_ptr only adds an offset. Existing
gfx_updt text/scroll/cursor consumers pass doubled logical text offsets;
nt_cga paint/scroll consumes the same backing. For the next text cell,
logical4 needs physical8; the original linear accessor yields4, the wrong
plane/cell. Deleting the macro breaks callers; substituting the linear
accessor does not reproduce the C-VID storage contract. Changing global
get_screen_ptr would also change other modes. Copying conversion into each
caller adds repeated complexity. Keep one shared expression preserving low
two bits and doubling the rest, plus its original-line anchor:1point/2lines.
The line anchor alone is not a functional-retention justification. No
algorithm or caller changed in this batch. Earlier source evidence is
[S10 review](../t485-h-repair/s10-p2-gvi.md); this review rechecks current
callers and the independent writer/reader contract rather than treating old
retention as approval. Residual remains pending, not approved permanent.

## Accounting and verification

62initialpoints/63lines become1point/2lines:61points/61lines removed.
Nine files become nonerror-identical; gvi.h remains different. Main register
removes only61 fully restored IDs; X02193 remains with current line/size.
Pending501 becomes502, approved0, unfinished0. Ordered review190/429files,
2195ordered initialpoints+5coupled=2200/7321;5121 remain.
Delivered reduction stays1650points/2067lines until this batch passes delivery;
local61/61 would make1711/2128. Audit completion is not delivery completion.

Recomputed non-guest1340files,797byte-identical,928nonerror-identical,
412different,6584points/44951lines (deleted33275,added11676).
Delta against P46:files0,byte0,nonerror-identical+9,different-9,
points-61,lines-61,deleted0,added-61. Other source hashes and all per-file
measurements unchanged. Guest1746 remain byte-exact XP. Raw byte counts and
each exclusion/line disposition are in the linked proof, not hidden by
newline normalization.

This190-file checkpoint requires cached full build, dual publication,
C-VID targeted fixture, Full32, governance, commit and push. Those remain
pending at this source-review checkpoint; P46 results are not new-package
acceptance. Actual Win95 RMM/SB/MIDI and all DOS/WOW/Win31/Win95 audio gates
remain selected. No original guest changes or rebuilds.

## Running delivery checkpoint

Cached full build PID9932 exited0; dual publication PID26420 exited0. All26 published hashes,3086 source hashes and1746 exact guest identities verified. Isolated13 images differ only in package UUID. CVIDC fixture passed including physical CHAIN2 reads/writes and512 CHAIN4 word comparisons with zero mismatches. Full32 continues in owned checkpoint PID19192, start2026-11-30T04:50:17-08:00; no Full pass or Git delivery claimed yet. Logs are build/t485-s23/p47/{build.log,publish.log,cvidc.log,full.log}; final receipt follows actual completion.

## Final checkpoint

[P47 receipt](s23-p47-result.json) records cached full build0, dual26 hashes, source3086/guest1746 identities, UUID-only isolated test derivation and Full32/32. The ten-file restoration at the ten-file checkpoint is delivered by the commit containing that receipt. Earlier pending wording above is the pre-validation checkpoint; no test failure is hidden or counted as success.
