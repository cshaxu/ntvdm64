# S27 DIR83-87 complete-file read-only review

Recovery note: reconstructed from this agent's original apply_patch record
after another parallel agent accidentally overwrote the report. The original
byte identity is not asserted. No new evidence or result is introduced;
result.json, source snapshots and candidates were not modified by recovery.

Pinned XP SP1 object a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Only build-owned candidates/evidence written; no production, test, shared
register, archive, build or execution changes. result.json includes raw source
hashes and byte-sensitive non-error counts. measure.py reuses the maintained
census function definitions and pairs exact original conditional ancestry;
all 124 existing excluded arms pair without ambiguity. Original #error bodies
remain untouched. Original bytes are saved as *.xp.

| DIR | File | Stable point | Current | Proposed | Delta |
|---|---|---|---|---|---|
|83|cga.c|X03408|1/3|0/0|-1/-3|
|84|ega_prts.c|X03466|1/2|0/0|-1/-2|
|85|ega_read.c|X03567|1/8|1/3|0/-5|
|86|ega_vide.c|X03660|1/13|1/13|0/0|
|87|ega_writ.c|X03757|1/4|0/0|-1/-4|
|Total|||5/30|2/16|-3/-14|

These are proposed source outcomes, not delivery or build passes. Four
restoration candidates require the parent's actual product compiler check;
if it rejects old declarations, attribute that concrete rejection before
retaining the minimum declaration. No blanket warning-policy change proposed.

## 83 cga.c

The whole surviving difference adds declarations of setWritePointers and
setReadPointers plus diagnostic mapping. cga_init calls them at current
1436-1437 with no arguments / integer constant3 and discards both results.
egacpu.h maps Set* directly to these ev_glue.c functions. Actual IUH is
unsigned int (host/inc/insignia.h80); both definitions have normal C calling
convention and return void. On the selected x86 ABI, original implicit-int
calls pass the same argument slots and do not consume a return value.
There is no narrower argument, pointer conversion or variadic value to lose.
No original base/inc header provides those direct declarations; evidgen.h's
Video member declarations are different entities. Existing C4013 concern is
not evidence of runtime failure. Restore the whole insertion, including its
now-unneeded #line. No function body or vector routing changes.

## 84 ega_prts.c

Same reasoning, independently checked: sole SetMarkPointers(0) at current1918
discards result. IUH32 and promoted integer0 have the same x86 call shape.
Original dispatch remains egacpu.h454 -> ev_glue.c689. Restore the insertion
as a whole. This is not deletion of mapping from a retained functional patch.

## 85 ega_read.c

The existing surviving patch changes three external return types and adds
the void SetReadPointers declaration. Complete file has no direct calls to
read_byte_ev_glue/read_word_ev_glue/read_str_fwd_ev_glue: it puts their
addresses into original READ_POINTERS Glue_reads. The table's consumers use
IU32/IU32/void. Restoring implicit int declarations does create a source type
inconsistency with the provider, but it does not change any address or actual
x86 calling sequence: integer32 result bits use the same register, the string
return is ignored. SetReadPointers has the same discarded-return/simple
integer argument case as above. This is selected ABI reasoning, not a claim
that incompatible function declarations are valid portable ISO C. The old
review treated type mismatch itself as runtime evidence; that was too strong.
No direct integer-to-pointer conversion or different return register exists.
*.restore-candidate restores the complete old patch, reaching0/0.

The additional mode1 defect is independent and real in the admitted chain:
GC compare/dont-care handlers call ega_read_routines_update. UNCHAINED sets
the four expanded Video mask bytes; CHAIN4 sets its scalar masks. CHAIN2 only
sets legacy comp0..3 and dont_care0..3, then selects generated S2099/S2100,
whose data source is Video's mask fields, not those legacy globals. Thus its
result can depend on the previous chain/masks rather than the current GC
registers. The original rdm1_byte_ch2 / rdm1_word_ch2 express the required
per-plane operation: even offset pairs planes0/2, odd pairs1/3, each with
its own compare and care byte. Full current src search finds those legacy
readers only defined, not called: they are semantic source evidence, not
asserted modern production consumers.

The parallel-video-a producer candidate adds the same two sr_lookup-based
setters as UNCHAINED inside the already selected CPU40 CHAIN2 arm. Retain
that narrow change and #line898; pair it with the same agent's S2099/S2100
per-plane mask consumer correction. The combined candidate here additionally
restores the unnecessary declaration patch:1/8 ->1/3. Existing124 exclusions
remain, no new condition/state/helper. mode1-only candidate is2/11 if a real
compiler obstacle requires retaining declarations; no build has been run.

Use parallel-video-a/fixture-candidate.md's actual register/updater/SAS chain,
with all compare/care masks, odd/even lanes and previous-chain transitions.
Do not use the earlier direct raw-mask fixture as correctness authority.

## 86 ega_vide.c

Retain the entire sole adaptation (12 code lines + existing mapping).
Original get_screen_height in gvi.h482 reads physical PCDisplay and physical
multiply_vert_by_two. The function updates guest BIOS rows/character height,
which must describe the current virtual VGA, not whichever physical display
currently hosts its window. Selected ios.c inb/outb passes VIRTUALISATION
through IOVirtualised before its physical adapter fallback. Existing patch
reads current guest VID_INDEX CRTC port, saves/restores selected index, reads
VDE/overflow/multiply bits, and preserves original final +1 rounding. getVM
and VGA constrain this to the virtualized VGA case; original EGA low-res and
other cases still run untouched. This is an explicit guest-VM/host-display
integration boundary, not a system-name condition.

S23 source-linked scanline292/294 evidence (c3df64bdf...) records wrong
physical481 causing guest399->479 versus correct399->399 after this boundary
read. It is historical evidence, not current package validation. Replacing
global get_screen_height would change other physical display consumers;
moving the identical sequence to a shim only hides the same complexity.
No demonstrated smaller equivalent current provider exists. Current
functional adaptation and mapping stay unchanged1/13.

## 87 ega_writ.c

The old justification overstated the actual local type: Glue_writes is
MEM_HANDLERS from gmi.h, whose w_fill field is an unprototyped void pointer;
it is not the cpu_vid.h EVID_WRT_POINTERS w_fill declaration. The only local
use of fill_word_ev_glue is storing its address in that table. Restoring its
original IU8 external declaration does not narrow an actual call argument
here. The eventual caller's promoted slot reaches the unchanged IU16
provider; the restored declaration does not generate an intermediate thunk.
setWritePointers calls likewise discard result and pass no parameters.
Restore complete patch including now-unneeded mapping,1/4->0/0, subject to
parent's real compiler check. Do not remove any function or change storage.

## Verification handoff

Parent owns any compilation, publication, tests and ledger update. Suggested
minimum: compile these actual product objects with real parameters, inspect
any returned warnings/errors rather than assuming either outcome; existing
video/SAS vector fixture with coupled mode1 changes and original declarations;
existing guest fullscreen/font transition gates when required by batch.
No guest change. No new runtime claim. All five static reviews complete;
production counts remain5/30 until parent applies and validates candidates.
