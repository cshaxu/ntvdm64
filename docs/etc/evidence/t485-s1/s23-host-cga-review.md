# S23 P59 host CGA complete-file review

Ordered file280/429: softpc.new/host/src/nt_cga.c, X05148-X05181.
Pinned XP SP1 object760859e5773c729db81ef64a2ffffed5dfd8f34f, original
SHA256 d98affe6ba6deab2741fb6caaca8068d89eb0ab6ce07ee8dda008272ca60b668.
[Point record](s23-host-cga-points.json) preserves initial IDs and current hashes.

## Whole-file disposition

Before34points/70lines (30removed+40added), after6points/33lines
(20removed+13added): -28points/-37lines. Ten proved original error exclusions
are unchanged. Their original extents are padded with blank lines to restore
physical layout, eliminating independent line fragments. Raw unmasked diff
32points/2004lines becomes129/3629; this includes those excluded body slots
and is not the primary nonexcluded metric. No new exclusion condition exists.

X05148-X05167,X05174-X05175,X05178-X05181: restore original physical layout
and remove external numeric line fragments. No runtime responsibility requires
those differences. X05170/X05171: restore original comments and blank lines.
These28 original point IDs are fully restored locally, awaiting delivery.

X05168: retain get_chain2_screen_ptr at text entry. The selected CCPU C-VID
CHAIN2 store exposes adjacent character/attribute lanes with successive text
cells eight bytes apart. base/inc/gvi.h expresses the address mapping; the
actual base/cvidc/ev_glue.c selects chain2_evid, not a contiguous host text
array. Original get_screen_ptr with the logical offset selects the wrong
cell at nonzero starts. Existing actual CCPU plane fixtures establish backing
layout independently of this painter.

X05169: original80-column contiguous copy shortcut cannot gather eight-byte
source cells into four-byte output cells. Retain removal of XP424-435, but
restore the original compound block at436, its comments and closing brace471.
This removes the obsolete second algorithm without inventing a condition or
helper. Prior omission through441 was unnecessarily broad and is reduced.

X05172: preserve now_width destination stride. host/src/nt_graph.c textResize
sets now_width from actual PC width and calls resizeWindow; the registered
modern buffer uses that geometry. Original fixed80 destination addressing
misplaces rows in40/132-column modes. No independent buffer width is added.

X05173: retain one cell gather, source row stride get_offset_per_line()*4,
and destination row stride now_width*TEXT_INCVAL. Restore original inner and
outer closing braces and all harmless surrounding original text. A contiguous
RtlCopyMemory cannot perform the required lane selection. The diagnostic
line reset follows the necessary expanded loop; line numbers are not the
reason to retain the functional change.

X05176/X05177: standard CGA medium graphics consumes the same CHAIN2 lanes:
alternate byte steps1/7 and XOR6, rather than original1/3 and XOR2. This maps
odd/even packed logical bytes into the actual CCPU plane store. Scaled painters
retain their original packed-view code; no unsupported generalization is made.

Historical independent control in
docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r1015-r1020-nt-cga-review.json
records54 text cases (40/80/132 columns and nonzero starts): original399 wrong
cells, adapted0. It explicitly stubs display invalidation, so it is memory
layout evidence rather than live frontend acceptance. The maintained
test/mvdm-host/planar_painter_object_fixture.c exercises actual CGA/EGA
objects, standard CHAIN2 and original scaled paths with independent pixels,
guard bytes, invalidation ordering and mutex release checks. These establish
the necessity of lane/stride conversion, not an architectural waiver.

All six minimal residuals remain pending owner decision, not approved.
No omitted function or table is added; no guest binary/source is changed.
The only executable structural restoration is the original compound scope
around the existing single gather loop. No new state, callback or shim.

## Progress and verification

Source audit complete280/429;5181ordered+7coupled=5188/7321initialpoints,
2133unreviewed. Pending714audit+12audio=726; approved0.
P58 delivered cumulative4447points/5111lines; P59 local28/37;
combined4475/5148. Current non-guest1340files:797byte-identical,
989nonerror-identical,351different,3820points/41931lines.
Final cached build, dual publication, Full checkpoint280 and commit/push are
pending. Historical tests do not substitute for this final package's evidence.

## Checkpoint execution

Cached build and dual publication finished0. Independent census reconciled
all3086 source hashes, zero unresolved mappings and1746 exact guest files.
The first Full passed guest-media, Win31-standard, Win31-enhanced, Win95 and
guest-lfn. At guest-audio the same-token native prerequisite reported
wave-devices=0, compatible-wave-devices=0, midi-devices=1 and private-desktop=1.
An immediate native recheck confirmed the missing WAV endpoint. Earlier
desktop preflights had an output endpoint; connection state alone is not proof
of continuing audio availability. No driver or product source was changed.

This is environment-blocked, not a product regression or successful audio
acceptance. Original attempt and recheck remain under build/t485-s23/p59.
The build-owned remaining runner differs from the maintained Full entrypoint
only in its explicit repository root and gate-selection guard. It preserves
the five passes, defers the five audio gates and runs the22 unexecuted remaining
gates. Skipped entries are not recorded as passes; final consolidation must
prove all32 gate names on this package before delivery.

Owner restored RDP audio. The immediate native recheck records one compatible
WAV device, one MIDI device and missing=0. Five audio gates resume in a separate
physical package with fresh identity, its own runtime/cache and private desktop;
the source publication hashes remain identical. This avoids sharing a broker
or cleanup scope with the22 remaining gates. Audio preflight is prerequisite
evidence, not a passing playback result. Original failed attempt is retained.

The nonaudio resume completed22/22, including actual NESticle graphics.
Audio resume passed guest-audio and Win31 WAV. Win31 MIDI completed both
open/play/close rounds and normal guest exit, but the render capture failed
the required500/1000Hz sequence: peaks were predominantly390/780/1170Hz,
with first-windows=0 and second-windows=0. Native endpoint checks remained
ready. This is a failed endpoint assertion, not a proven RDP failure or
product root cause; shared endpoint capture is not process-exclusive.
Preserve the operation timing and spectrum logs, finish the unexecuted Win95
gates, then retry only Win31 MIDI with the same input/package semantics.

Both Win95 audio gates passed, bringing the unchanged-input Full results to31/32.
The second Win31 MIDI attempt also failed the frequency assertion despite
successful MCI operations and normal exit. It is not attributed to missing RDP.
Comparison with P57 found changed installation inputs: current W31 SYSTEM.INI
and SYSTEM/MIDIMAP.CFG differ. Their counterparts under O:/w31-o exactly match
the P57 hashes (3e302e4e... and a4fcee7d..., respectively).

The same published P59 binaries and maintained MIDI gate were then run with
InstallSource O:/w31-o, default mapper (MidiPort=-1), and a fresh owned copy.
build/t485-s23/p59/midi-source-control/result.json reports pass: eight MCI
operations, two reopen rounds, actual500Hz then1000Hz, normal exit. Probe and
media hashes match P57 and both failed attempts. Neither real installation was
changed. This establishes success with the previous installation configuration;
it does not isolate MIDIMAP.CFG alone or prove current W31 configuration fixed.
An earlier control launch used legacy PowerShell and failed during fixture
setup; it is retained as runner failure, not product evidence. The successful
modern pwsh background run records its PID and command in the process receipt.
Full consolidation must explicitly identify this installation-input change.

## Final package acceptance

Cached full build0, dual publication0 and26 matching hashes; final-package
consolidated Full32/32; original environment failure and gate resumes retained. This includes Win31 standard/enhanced and Win95 desktop,
DOS window/fullscreen return witnesses, Win31/Win95 WAV/MIDI and DOS/WOW
audio, SOL Options and actual NESticle graphics. Win95 exit1 remains its
accepted boundary, not normal0. The earlier pending-delivery wording records
the audit stage; this section supersedes delivery status, not owner decisions.
No original guest changed;1746 originals remain exact. Independent census
verified3086 file identities and zero unresolved exclusions/mappings.

Final non-guest1340files,797byte-identical,989nonerror-identical,351different,
3820points/41931lines (33230removed+8701added). P59 delta: files0,
byte-identical0,nonerror-identical0,different0,points-28,lines-37;
removed-10,added-27. Cumulative delivered reduction4475points/5148lines.
Checkpoint280 is complete; next290. Six residual points remain pending.
[P59 receipt](s23-p59-result.json) identifies the package and all gate results.
