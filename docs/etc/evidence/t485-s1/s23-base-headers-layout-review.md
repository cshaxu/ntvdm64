# S23 P45 base header original layout

## Scope and original evidence

Files165-170, X02057-X02096, existing DIR order. Read the fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
[Per-file identities and restored points](s23-base-headers-layout-points.json)
record original blobs/hashes, source preimages and final raw census.

|File under softpc.new/base|Before points/lines|After|Existing error exclusions|
|---|---|---|---|
|inc/base_def.h|3/3|0/0|3|
|inc/bios.h|23/23|0/0|23|
|inc/cga.h|4/4|0/0|4|
|inc/cntlbop.h|3/3|0/0|3|
|inc/config.h|3/3|0/0|3|
|inc/cpu4.h|4/4|0/0|4|

All40 points are inserted numeric line directives,40added/0deleted lines.
They do not fix behavior or a modern-host integration boundary. Retain the
physical extent of each existing excluded original branch with its original
error followed by blank lines, then remove unnecessary line directives.
Every nonexcluded byte and original physical position now matches the pinned
original, including newline/EOF. Comparing all nonblank, non-line-directive
text before and after also proves no macro, continuation, declaration,
function ABI, constant, condition or selected implementation changed.

The retained units are base_def's type/storage/ANSI macros; bios constants
and BOP/service declarations; CGA declarations; control-BOP constants and
declarations; config constants/structures/interfaces; CPU register/interrupt
interfaces. None was newly omitted. Existing40 errors remain, with the same
conditional framework. No new exclusions, adapters, dependencies, callback,
queue or state machine. Existing excluded bodies are not re-audited here.

## Accounting

Six files40points/40lines to0/0. All40 main-register rows restored, no pending
rows added or removed; pending501 and approved-retain0. Other census rows
retain their source hash, raw/nonerror counts and exclusion counts.
Audit170/429 files,2096ordered initialpoints+5coupled=2101/7321;
5220 initialpoints remain. Cumulative reduction1613points/2030lines includes
this local40/40 batch, separate from unrelated product-repair increments.

Non-guest1340files/797byte-identical/909nonerror-identical/431different,
6682points/45049lines, deleted33275/added11774. Delta versus P44:
files0,byte0,nonerror-identical+6,different-6,points-40,lines-40,
deleted0,added-40. Original guest1746 remain byte-exact XP.

## Delivery

This is the170-file Full checkpoint. Cached full build, dual-location
publication/hash checks, final-package Full32, governance, commit and push
must complete. Publication precedes tests so owner acceptance can run in
parallel. Final tests use an independent package UUID; verify the13-image
UUID-only derivation and all26 published hashes. Actual Win95 installation
with RMM/SB/MIDI stays selected; preserve existing DOS/WOW audio and real
Win31/Win95 WAV/MIDI gates. Win95 exit1 remains the accepted boundary, not
normal0. Tests are pending; P43 Full is not this package's acceptance.

## Final checkpoint

[P45 receipt](s23-p45-result.json) records cached full build0, dual26 hashes, source3086/guest1746 identities, UUID-only isolated test derivation and Full32/32. The six-file restoration at the ten-file checkpoint is delivered by the commit containing that receipt. Earlier pending wording above is the pre-validation checkpoint; no test failure is hidden or counted as success.
