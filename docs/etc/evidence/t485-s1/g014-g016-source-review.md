# G014-G016 original guest source preparation

[P12](g014-g015.md) subsequently delivered G014-G015. G016 remains prepared;
the table below retains the original source-preparation checkpoint.

T485 S16 source preparation only; no directory delivery credit. Fixed input:
winxpscodes a2f6d7c93aa4f11efc51147566d5961c59a8ef89, raw Git blob bytes.
The final G010 runtime and archive remain frozen during Full.

| Batch | Frozen entries | Unique XP files | Retired generated entries | Old retained diff | XP final diff |
| --- | ---: | ---: | ---: | --- | --- |
| G014 QBASIC | 10 | 10 | 0 | 1 point / 52 lines | 0 / 0 |
| G015 SETVER | 16 | 9 | 6 | 6 points / 3012 lines | 0 / 0 |
| G016 SHARE | 6 | 3 | 3 | 1 point / 66 lines | 0 / 0 |

Per-entry old source identity, pre-edit hash, XP blob, final hash, and path:
[G014](g014-sources.json), [G015](g015-sources.json),
[G016](g016-sources.json). Three-way byte snapshots are retained under
build/t485-s16/g014 through g016. Old-diff totals use each registered OpenNT
baseline; final totals use the pinned XP object, not normalized text.

All three original build files now occupy XP's makefile.sub path. SETVER's
two old message.h copies converge on the one original usa/message.h; this
accounts for ten mapped entries yielding nine unique files. Six SETVER and
three SHARE old objects, maps and generated executables are absent upstream
and removed. Current tool/test/host source search found no direct consumers
of the removed guest source paths. No host algorithm, exclusion branch or
guest adaptation was added. Original binaries present in QBASIC's source
tree are copied byte-for-byte rather than regenerated.

This is source-only preparation. Reconcile archive QBASIC/EDIT/help files
and SHARE media before their delivery; SETVER's archive original was imported
as a G010 runtime dependency, which does not itself qualify G015 source
delivery. Runtime tests must consume verified archive members. Non-guest
mirror delta for these preparations is zero. No assertion of final runtime
equivalence or completed G014-G016 delivery is made here.
