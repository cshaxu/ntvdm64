# S23 P43 debug and disk diagnostic layout

## Complete-file audit

Files151-160, in existing DIR order. X01882-X02016 are135 inserted numeric
#line directives,135 added lines and no original deleted lines after the
proved error bodies are excluded. Diagnostic line drift is not a functional
or modern-host boundary; no residual deviation is justified here.

|File under softpc.new/base|Before points/lines|After|Original error exclusions|
|---|---|---|---|
|debug/profile.c|1/1|0/0|1|
|debug/trace.c|7/7|0/0|7|
|debug/yoda.c|4/4|0/0|4|
|disks/diskbios.c|27/27|0/0|27|
|disks/fdisk.c|20/20|0/0|20|
|disks/fla.c|8/8|0/0|8|
|disks/floppy.c|33/33|0/0|33|
|disks/floppy_i.c|20/20|0/0|20|
|disks/gfi.c|14/14|0/0|14|
|disks/gfi_ibm.c|1/1|0/0|1|

Read raw blobs from pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
[Identities, restored points and per-file census](s23-debug-disk-layout-points.json)
record original blobs, hashes, before/after and selected-code proof.

Restore the original physical extent of each already excluded branch using
its existing #error followed by blank lines. Original conditional skeleton
and error diagnostics stay unchanged. Every byte outside those spans matches
the pinned original at its original physical position, including line endings
and EOF. Comparing nonblank text after removing only numeric #line directives
also proves no selected source, declaration, function, data or condition changed.
No excluded implementation was re-admitted; no new exclusion or adapter was
created. No algorithm, ABI, component dependency, queue or callback changed.
The whole file is checked before building; not one point at a time.

## Current accounting and delivery

All10 files now have no nonexcluded difference, but remain byte-different
because of the proved original conditional exclusions. Local reduction:
135points/135lines, all removed added lines. Pending500 unchanged; no new
retention decision. Audit160/429 files,2016 ordered initialpoints plus5 coupled
=2021/7321;5300 initialpoints remain.

Census1340 non-guest files,797 byte-identical,900 nonerror-identical,
440 different,6761points/45128lines (deleted33275,added11853).
Delta versus P42: files0,byte-identical0,nonerror-identical+10,different-10,
points-135,lines-135 (deleted0,added-135). Guest1746 raw XP originals unchanged.
Audit cumulative reduction including this local batch1534points/1951lines;
P42 MIDI's separate net0/+4 is not counted as audit restoration.

Cached full build and dual publication passed. Full is running from
build/t485-s23/p43/full-process.json (owned PID10292); commit/push are pending.
This160-file checkpoint requires Full32 gates, including Win31/Win95 WAV/MIDI
and the existing DOS/WOW audio cases. Use the latest actual Win95 installation
with the approved RMM binding, not the superseded sealed hive substitution.
The test package uses the existing independent-UUID isolation; record the
resource-only derivation from the final published images. Preserve failures
and retry only failed/unexecuted gates if source stays unchanged.

## Final checkpoint

[P43 receipt](s23-p43-result.json) records cached full build0, dual26 hashes, source3086/guest1746 identities, UUID-only isolated test derivation and Full32/32. The ten-file restoration is delivered by the commit containing that receipt. Earlier pending wording above is the pre-validation checkpoint; no test failure is hidden or counted as success.
