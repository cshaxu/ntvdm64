# S26 file47: classc.c

X07622 initial original12 -332/+1; remaining original86 -258/+1.
Nonerror/raw1point333lines ->1point259lines:74lines recovered, point unchanged.
Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
windows/core/ntuser/client/classc.c; original SHA256
2af38e30c3ee0dabf7b3eec614bbcda31edfdf82e1b996bb8fc3e5a28b9dd108.
Current SHA2563114390dc0475516cc4979f7c3f3dcb870928368d7cb5487e36ad37289b48851.
No excluded arms are added. Original lines1-85 and344-end are exact;
#line344 preserves the first retained function's original positions.

## Evidence and disposition

The old F registration unit included the truncated file for ClassNameToVersion.
Restoring all original code in that context fails private header/type composition.
That alone was not accepted as a reason to keep the deletion. Independent C
compilation through the existing USER layout environment compiles the original.
Actual combined-product linkage nevertheless fails on GetCPD,
MapClientNeuterToClientPfn and MapServerToClientPfn. Logs are retained under
build/t485-s26/p14/build-attempt1 through4; explicit OPT:REF additionally fails
in build/t485-s26/classc/link-ref.log. The full-file0/0 candidate was withdrawn.
Neither ordinary per-function sections nor per-unit GL/LTCG solved resolution.
No candidate failure is recorded as a passing restoration.

The original providers are present in source, not missing by filename:
client/clmsg.c:2588-2594 delegates GetCPD to NtUserGetCPD; rtl/getset.c:22-86
maps server/client procedures through gpsi.aStoCidPfn and apfnClientA/W.
The product does not select that rtl/getset unit or client CPD selector.
The existing native CPD adapter accepts an HWND and native procedure, not a
native private CLS pointer. Existing B cleanup/standard-class tables are bounded
owned views, not the original shared USER server map. Full recovery would
therefore require a real provider/composition decision rather than replacing
these functions with zero-return or pointer-cast stubs. Native GetClassWord
must also remain USER32-owned, not silently bind to the original CLS reader.

The necessary omission is narrowed to the contiguous private class-query
function group, original86-343. Its callers are each other; production retains
ClassNameToVersion and existing native class-query ownership. Restore the
original include, declarations, both class field tables and index macro instead
of deleting them merely because they are unused. X07622 remains pending owner
decision after partial reduction; it is not counted as a whole restoration.

## Final composition

C1 classc.c compiles independently. F keeps RegisterClassWOWA and ntcftxt.h,
calling the same ClassNameToVersion ABI instead of including its body.
The six-line class-client/precomp.h reuses existing original USER layouts and
sxstypes.h and binds atom lookup to the existing B provider. It is a C-source
assembly header, not an API consumed by a B translation unit. Two compile-time
names preserve separate original client/kernel class tables in the combined DLL.
The temporary constants, GetClassWord rename, icon query mapping and GL profile
used by the rejected full-file experiment are removed. No algorithm moves to B,
no second state machine or new runtime provider is introduced.

## Verification

Final P14 cached build, publication, native class contracts and real Win16
controls passed. Original guest, mvdm-host, lib-nxvm and main worktree are
unchanged. Full waits until all99 initial files are processed.

## Final P14 verification

[Receipt](p14-result.json): final product build, dual publication, native class
contracts and real Win16 controls pass. Original retained ranges and all88 logical-line checks match;
remaining1point259lines stays pending. Native GetClassWord still imports USER32;
ClassNameToVersion resolves to the independent C object.
