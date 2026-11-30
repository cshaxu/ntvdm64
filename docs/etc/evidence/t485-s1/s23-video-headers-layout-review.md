# S23 P46 DMA and video header original layout

## Scope and original evidence

Files171-180, X02097-X02133, existing DIR order. Read the fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
[Per-file identities and restored points](s23-video-headers-layout-points.json)
record original blobs/hashes, source preimages and final raw census.

|File under softpc.new/base|Before points/lines|After|Existing error exclusions|
|---|---|---|---|
|inc/cpu_vid.h|1/1|0/0|1|
|inc/debug.h|3/3|0/0|3|
|inc/dma.h|8/8|0/0|8|
|inc/dsktrace.h|2/2|0/0|2|
|inc/egacpu.h|10/10|0/0|10|
|inc/egagraph.h|5/5|0/0|5|
|inc/egamode.h|1/1|0/0|1|
|inc/egaports.h|3/3|0/0|3|
|inc/egaread.h|1/1|0/0|1|
|inc/egavideo.h|3/3|0/0|3|

All37 points are inserted numeric line directives,37added/0deleted lines.
They do not fix behavior or a modern-host integration boundary. Retain the
physical extent of each existing excluded original branch with its original
error followed by blank lines, then remove unnecessary line directives.
Every nonexcluded byte and original physical position now matches the pinned
original, including newline/EOF. Comparing all nonblank, non-line-directive
text before and after also proves no macro, continuation, declaration,
function ABI, constant, condition or selected implementation changed.

The retained units are cpu_vid read/write interfaces; debug and disk-trace
macros; DMA controller/channel definitions; EGA CPU, graphics, mode, port,
read and video declarations and structures. None was newly omitted.
Existing37 errors remain, with the same conditional framework.
No new exclusions, adapters, dependencies, callback,
queue or state machine. Existing excluded bodies are not re-audited here.

## Accounting

Ten files37points/37lines to0/0. All37 main-register rows restored, no pending
rows added or removed; pending501 and approved-retain0. Other census rows
retain their source hash, raw/nonerror counts and exclusion counts.
Audit180/429 files,2133ordered initialpoints+5coupled=2138/7321;
5183 initialpoints remain. Cumulative reduction1650points/2067lines includes
this local37/37 batch, separate from unrelated product-repair increments.

Non-guest1340files/797byte-identical/919nonerror-identical/421different,
6645points/45012lines, deleted33275/added11737. Delta versus P45:
files0,byte0,nonerror-identical+10,different-10,points-37,lines-37,
deleted0,added-37. Original guest1746 remain byte-exact XP.

## Delivery

This is the180-file Full checkpoint. Cached full build, dual-location
publication/hash checks, final-package Full32, governance, commit and push
must complete. Publication precedes tests so owner acceptance can run in
parallel. Final tests use an independent package UUID; verify the13-image
UUID-only derivation and all26 published hashes. Actual Win95 installation
with RMM/SB/MIDI stays selected; preserve existing DOS/WOW audio and real
Win31/Win95 WAV/MIDI gates. Win95 exit1 remains the accepted boundary, not
normal0. Cached full build and dual26 publication hashes passed. Source3086,
guest1746 and13 UUID-only test derivations passed. Full is running;
P45 Full is not this package's acceptance. Commit and push remain pending.

## Final checkpoint

[P46 receipt](s23-p46-result.json) records cached full build0, dual26 hashes, source3086/guest1746 identities, UUID-only isolated test derivation and Full32/32. The ten-file restoration at the ten-file checkpoint is delivered by the commit containing that receipt. Earlier pending wording above is the pre-validation checkpoint; no test failure is hidden or counted as success.
