# LFNCMP95

Static VxD for selected protected-mode INT21 services in the NTDOS-backed
Win95/Win98/Me profile. It is not a complete LFN filesystem or DOS-return implementation.
Original guest instructions and shared installations are unchanged. The current
LFN candidate also requires its matching worker VDD exports.

Direct Win16 INT 21h AX=716Ch opens and creates use the same file provider
as Exec_PM_Int. Install the system VM vector before Win16 starts. Chain
32-bit clients, VxD execution and all other functions to the saved vector.

Protected-mode AX=7303h takes the caller's drive path through the existing
character conversion and operation 17. CX must allow the 44-byte version-zero
reply at ES:DI. DOS AH=36h and the FAT16 sector view retain their limits.

To capture the original DOS predecessor for query version1, COMPAT95 loads
before IFSHLP. Its lfn.asm exposes the existing saved INT21
predecessor through INT2F AX=E7A5/BX=4C46/CX=1. The Unicode candidate now requests CX=2 for the registered LFNCMP95.DLL
callback at initialization; version 1 remains available for original-entry
consumers; no guessed addresses or duplicate DOS vector storage.
The old byte-path implementation failed with late ordering. The current
Unicode callback passes both early run45 and normal-order run46; that old
failure is not a current version2 ordering restriction.

The paired COMPAT95 JFT manager is queried with CX3. This VxD registers its
entire mutable region with VMM and enables automatic capacity growth only
after both service hooks and instance registration succeed. Registration is
last because VMM retains the descriptor during initialization. Earlier
failures undo installed hooks; if unlinking fails the provider remains resident.

At Exec_Int INT21/AH4C, the VxD captures the actual VM and SYS-owned token,
calls the predecessor, verifies the same VM, then asks SYS to retire that
captured table. It does not use the post-exit current PSP or close file handles
itself. Ordinary DOS/Win16 paths are not claimed as new expansion support.
Production builds contain no JFT snapshot or arbitrary-resize IOCTLs.

The bridge validates VM-owned CS/DS descriptors and the supplied offset/extent,
then asks SelectorMapFlat for the base. It copies at most260 bytes, validating
and locking only the currently read page. Win32 committed allocations retain
NOACCESS/GUARD/read-permission checks. A PageQuery MEM_FREE result is accepted
only when CopyPageTable proves a present user-accessible mapping: allocation
metadata is not a universal description of DOS memory. Invalid/unmapped pages
are not faulted in as a substitute for validation.

A bounded V86 scratch buffer carries the Unicode request. IFSMGR BCSToUni
uses the guest character tables; nested execution enters the SYS callback,
which queries the original DOS PSP and dispatches the VDD. The existing DOS
JFT/SFT exports retain handle ownership. Returned
AX/CF and the native per-thread TCB_extErr field preserve observed Win32 error
codes. A busy guard rejects reentry; this is not verified concurrent/lifecycle
support. The copy itself does not require an extra mode-switch wrapper in the
qualified startup and Win32 cases.

DIOC1 returns ten DWORDs: LFN1, ready, requests, successes, failures, reentries,
busy, lastAX, lastCF, SYS callback entry (original DOS entry in pre-Unicode builds). ready means the hook is installed,
not that long-name operations passed. LFNCMP95_TEST_GATE enables diagnostic
activation/trace/bounds controls; these are absent from the ordinary driver.

Current main-tree acceptance is recorded in the [S17 review](../../../../docs/etc/evidence/t490-s17/review.md). Historical side-run numbers are not acceptance of this build. See the [VDD contract](../lfncmp95-dll/README.md) and the [test entrypoints](../../../../test/integration/lfncmp95/README.md).

## Fixed volume-information buffer

AX6900 reuses the existing serialized low-memory transfer area. The caller
address is resolved from the CS width and DS descriptor, and the 25-byte
record is copied using the existing page checks and locks. Original NTDOS
handles drive selection and volume lookup through nested V86 INT21. The
client frame is restored before copying back the result; DOS failure does
not copy output. AX6901 and unrelated operations keep their original route.
This prevents a flat Win32 address from being truncated into real-mode DX.
No Windows version, installation path or application-name condition is used.

## DOS write source-page ownership

AH40 validates the caller CS width, DS descriptor and complete source range,
then uses VMM LinPageLock before entering the original DOS converter. This
allows file-backed source pages to be read before the converter reserves its
shared transfer buffer. The existing request mutex is released before paging
or calling the predecessor. Each synchronous invocation retains its own page
range on its stack and unlocks after return, preserving predecessor results.
Zero-length writes chain unchanged. Invalid ranges, failed locks and scratch
reentry return explicit DOS/TCB errors without invoking the write. No guest
instructions, filename checks or private page-in/file backend are introduced.

## File deletion

AX7141 follows the existing checked DS:DX path conversion and Unicode callback
as operation12. SI is preserved: zero selects one file, any nonzero value
permits wildcard expansion. CX preserves the DOS search/must-have attributes.
The DLL uses one mapped deletion backend for both modes and returns errors
through the existing AX/CF and TCB_extErr path. Wildcard enumeration borrows
and closes an original DEM search handle; no DOS file handle is allocated.

## Additional namespace routing

714E volume-label searches use the normal checked search-result path. 713B/7147
route through the original DOS directory owner; 7147 writes DS:SI. 71AA queries
write DS:DX while original providers retain SUBST state. 71A8 honors DX's
explicit format and charset fields, including bounded UTF16 input and output;
its generator remains the original DEM provider. Other path results continue
to use ES:DI. This is protected-mode routing, not bare-DOS LFN support.
