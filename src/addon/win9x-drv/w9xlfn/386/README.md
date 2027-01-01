# LFNCMP95

The current VxD uses VDMBOOT. The following documents the historical NTDOS-backed
Win95/Win98/Me profile. It is not a complete LFN filesystem or DOS-return implementation.
The retired configuration loaded W9XCORE.SYS before IFSHLP.SYS. The VxD queries the original DOS
entry with E7A5/4C46/1 and the Unicode VDD callback with E7A5/4C46/2.
DOS owns directory changes and SUBST in the current VM. The VDD supplies
short aliases for DOS, expands the AH=47 short cwd and handles Unicode
searches. Each VM retains one bit per drive for successful directory changes
that overflow the 67-byte CDS. Only an empty AH=47 result on a marked drive
can use the extended cwd. SUBST changes invalidate the bit for that drive.
The DLL and W9XCORE.SYS are archived.

The image root fixes emission order. startup.inc owns registration and direct entry,
routing.inc owns provider selection and dispatch.inc owns the shared request path.
classic.inc handles legacy names and dos-io.inc covers forwarding for writes and
media queries. request.inc owns the mutex and nested calls. client.inc maps, encodes
and copies guest data. ioctl.inc, jft.inc and data.inc keep diagnostics, DOS
lifetime callbacks and descriptor storage separate.

Direct Win16 INT 21h and Exec_PM_Int use the same LFN operation table.
Install the system VM vector before Win16 starts. The direct vector skips
32-bit clients and VxD execution. Only an accepted request consumes the
Win16 interrupt frame. Both routes retain the original provider for unknown
functions, unsupported path/attribute modes and foreign search handles.

| AX | Service |
| --- | --- |
| 7139, 713A, 713B, 7147 | Create, remove, change and query directories |
| 7141, 7143, 7156, 716C | Delete, attributes and timestamps, rename, open/create |
| 714E, 714F, 71A1 | Find first, next and close using the same DEM search handle |
| 7160, 71A0, 71A8, 71AA | Path conversion, volume information, short-name generation and SUBST |
| 71A6, 71A7 | Original DOS handle information and time conversion |

The V86 hook selects only AX=716Ch in a DOS box. With NTDOS it reuses
the Unicode request above, mapping DS:SI in the current VM and selecting
the guest OEM code page. With VDMBOOT it queries INT 2Fh D74Ch/4C46h/1
instead. This mode needs neither W9XCORE.SYS nor W9XLFN.DLL. The boot
provider declines local drives and ordinary remote 8.3 names. Other
V86 requests continue on the original chain.

The instruction test checks all 256
AL values through both protected-mode routes and checks the request numbers
independently of the driver's table.

### Classic Win16 paths

The direct Win16 entry also inspects AH 39/3A/3B/3C/3D/41/43 (AL 0 or 1),
4E/56/5A/5B/60 and 6C (AL 0). It forwards short spellings on the original
interrupt frame. The width check counts non-ASCII characters conservatively
as two DOS bytes. For long operands the matching DLL resolves paths against
the guest drive and directory. Rename resolves both operands separately.
FindFirst and temporary file creation use a short path on a nested Win16
stack so DOS retains its DTA, FindNext and file handle semantics. Wildcard
patterns still have DOS 8.3 semantics. AH 60 returns a short path.

WinMe KERNEL OpenFile can reject long components before issuing AH 3D.
For Win16 callers such as SETUPX using LZOpenFile, pass the result of
AX 7160, CX 8001 to the program. No INT 21 handler can change a rejection
that occurs entirely inside the caller.

For a trusted INF with a DefaultInstall section, the WinMe Win32 command
`rundll32.exe setupapi.dll,InstallHinfSection DefaultInstall 132 <full-path-to-INF>`
also accepted the long path in the isolated copy test. A matching file
hash verifies the copy only. It does not verify display device startup.

Assemble test/addon/win9x-drv/w9xlfn/386/classic-win16.asm with NASM
using -f bin. Use a disposable guest with C:\V7TEST, C:\WINDOWS\WIN.INI and
O:\test.directory\driver package\ containing MSDISP.INF and SECOND.INF.
Put a distinguishable MSDISP.INF under O:\test.dir\driver p\ to detect
truncation. Compare its contents before and after the run. DIRP.BIN in
C:\V7TEST records little-endian words at byte offsets 0 through 70.
Expect the real size (low word) at 2, the first 16 bytes at 128, the short
path at 160 and the generated temp name at 320. Check 14=18 (end of search),
22=80 (already exists), 28=1 (opened), and 48/50/52=2 (missing).
Offsets 56/58 and 60/62 compare OpenFile handles and errors for the long
and short spellings. Offset 64 records the 7160 conversion result.
Only define TEST_INSTALL with a trusted test INF on a disposable image.
It runs the Win16 DefaultInstall command with the short path and reports
WinExec at 66. Verify the copied INF separately by hash.

For SI=0 searches the original guest 71A7 converts all three DOS timestamps.
The Win16 vector has already simulated the interrupt return, so it starts a
nested protected-mode frame at the saved INT 21h vector for each nonzero
timestamp. Calling the saved Exec_PM_Int service directly from that
vector caused WinMe fault 0E when
closing Display Properties. Only the Exec_PM_Int route calls that saved
service directly. SI=1 keeps the original packed DOS fields on both routes.

WinMe 4.90 repeat-boot check (isolated installed copies, paired driver and
VDD): launch the Win16 probe from WIN.INI and cancel the display adapter
prompt and Display Properties. Three of four Win16 runs returned results.
Both long directories (missing and existing alias), the existing alias
itself and a plain 8.3 directory passed 7160, classic 4E on the converted
path, and 714E/714F/71A1 on the original path. A single match ended with
error 18 on 714F as expected. One repeat hit 0E at 0028:C003C2C2 before
the report was written. The separate time and Win32 API runs passed.
The cause of the intermittent startup fault remains open.

Protected-mode AX=7303h takes the caller's drive path through the existing
character conversion and operation 17. CX must allow the 44-byte version-zero
reply at ES:DI. DOS AH=36h and the FAT16 sector view retain their limits.

W9XCORE loads before IFSHLP so that query 1 returns a DOS predecessor
that handles the nested 713B and 71AA requests. The Unicode callback
alone does not establish the ordering needed for these DOS operations.

The paired W9XCORE JFT manager is queried with CX3. This VxD registers its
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

Current main-tree acceptance is recorded in the [S17 review](../../../../../docs/etc/evidence/t490-s17/review.md). Historical side-run numbers are not acceptance of this build. See the [VDD contract](../dll/README.md) and the [test entrypoints](../../../../../test/integration/lfncmp95/README.md).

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
through the existing AX/CF and TCB_extErr path. Wildcard enumeration closes
its native cursor within the call and allocates no DOS file or search handle.

## Additional namespace routing

714E volume-label searches use the normal checked search-result path. 713B/7147
route through the original DOS directory owner; 7147 writes DS:SI. 71AA queries
write DS:DX while original providers retain SUBST state. 71A8 honors DX's
explicit format and charset fields, including bounded UTF16 input and output;
its generator remains the original DEM provider. Other path results continue
to use ES:DI. This is protected-mode routing, not bare-DOS LFN support.
