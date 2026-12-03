# S27 P20 complete-file review DIR133-162

Restore original DDEDeletehandle precondition: every actual caller first finds,
inserts or validates the node. The original guest SetDdeHandleFlag edits arena
flags; an arbitrary application reentry was not its contract. Remove only the
fixture's unsupported empty-delete assertion, retaining real lookup, allocation,
mark failure, rollback and normal deletion cases.

For16-to32 text and CB_DIR, GETPSZPTR borrows within the outer call scope and
FREEPSZPTR is empty. ACTIVE does not own an individually released resource.
AddParamMap already rolls back failed/exceptional refresh; successful return
sets MAPPED before any further throwing call. Remove two redundant ACTIVE
assignments and use MAPPED in shared unwind16. Reverse32-to16 ACTIVE still
owns real guest allocation and is unchanged. No second cleanup path/state.

wkman moves an ineffective #line from an unselected FASTBOPPING arm to the
selected arm, restoring SaveIp logical1277. This diagnostic repair is not
functional-retention evidence. All original #error conditions remain unchanged.

## File results

|DIR|File|Before points/lines|After points/lines|Delta points/lines|
|---|---|---:|---:|---:|
|133|precomp.h|2/12|2/12|+0/+0|
|134|walias.c|1/12|1/12|+0/+0|
|135|walias.h|4/13|4/13|+0/+0|
|136|wcall16.c|5/66|5/66|+0/+0|
|137|wcntl32.c|33/75|33/75|+0/+0|
|138|wcommdlg.c|10/24|10/24|+0/+0|
|139|wdde.c|25/157|24/155|-1/-2|
|140|wdde.h|4/26|4/26|+0/+0|
|141|wdib.c|1/2|1/2|+0/+0|
|142|wdos.c|2/4|2/4|+0/+0|
|143|wgdi31.c|1/5|1/5|+0/+0|
|144|winsockp.h|3/20|3/20|+0/+0|
|145|wkernel.c|10/34|10/34|+0/+0|
|146|wkfileio.c|6/18|6/18|+0/+0|
|147|wkgthunk.c|2/4|2/4|+0/+0|
|148|wkman.c|20/109|20/109|+0/+0|
|149|wkman.h|1/4|1/4|+0/+0|
|150|wmdisp32.c|79/407|79/407|+0/+0|
|151|wmdisp32.h|2/4|2/4|+0/+0|
|152|wmsg16.c|38/179|37/177|-1/-2|
|153|wmsgcb.c|5/25|4/23|-1/-2|
|154|wmsgem.c|3/6|3/6|+0/+0|
|155|wmsglb.c|3/6|3/6|+0/+0|
|156|wole2.c|4/31|4/31|+0/+0|
|157|wow32.c|14/77|14/77|+0/+0|
|158|wow32fax.c|5/32|5/32|+0/+0|
|159|wowhooks.c|39/169|39/169|+0/+0|
|160|wparam.c|3/16|3/16|+0/+0|
|161|wsdata.c|19/177|19/177|+0/+0|
|162|wsext.c|3/9|3/9|+0/+0|

Complete original units, providers, failure ownership and residual evidence:

- [DIR133-137](p20-dir133-137.md).
- [DIR138-142](p20-dir138-142.md).
- [DIR143-147](p20-dir143-147.md).
- [DIR148-152](p20-dir148-152.md).
- [DIR153-157](p20-dir153-157.md).
- [DIR158-162](p20-dir158-162.md).

The file reports preserve their investigation snapshots; the final cross-file
MAPPED-only recommendation supersedes the initial ACTIVE|MAPPED candidate.
The receipt is the authoritative current hash/count and validation snapshot.
No source/algorithm moved to a shim and no new exclusion was invented.

## Verification and bookkeeping

Cached full build0;13 images dual-published and26 hashes match. Seven native
fixtures pass: DDE alias95cases, combo4modes, parameter map55scenarios,
construction40scenarios, transaction191scenarios and bidirectional DDE/execute.
These native tests do not claim guest proof. The final package Full is tracked
in the [receipt](p20-result.json); an in-progress Full is not delivery.

Three restored points leave both live ledgers. Four previously consolidated
historical rows are zero-size associations, not additional points. Other stale
coordinates/sizes are re-aligned against raw XP bytes, not claimed as source
reductions. Byte-sensitive non#error global is1731points/32914lines across
1407 nonguest files:871byte-identical,1178nonerror-identical,229different.
Source delta-3/-6 and cumulative-78/-182;1746guest files unchanged/exact.

At this review162/237files and1277/1809initial points are reviewed;132files
remain delivered until this batch passes remaining gates and is committed.
Five production files in this batch bring the counter since P15Full to13,
requiring this Full. No unchanged completed gate is restarted.

## Owner-directed final delivery scope

The owner explicitly changed P20 to small delivery, stopped the remaining Full,
and approved retiring only VDMEXTS.DLL and dumpbin.exe from winnt.zip. Retained
completed gates are preserved in the receipt, not represented as a complete Full.
The new archive has73files plus3directory entries; all remaining member payload,
compressed bytes and attributes are unchanged. Final archive/manifest verification
passes69 immutable archive/declared-host identities. Existing user installation
copies of the two tools are untouched. Cached build,dual26 and seven targeted
suites remain valid: no compiled source changed after those checks.

VDMEXTS is a historical NT4 native debugger extension, not an XP guest; dumpbin
is the VS2022 LINK launcher, not a guest or required runtime provider. Neither
has a declared package consumer. Exact original identities and removal proof
are in the receipt; this is authorized package cleanup, not binary modification.
The subsequent performance squash requires its own merged-package Full.
