# LFNCMP95 host addon

This x86 VDD is the host half of the independently authored LFNCMP95 adapter.
The owner approved it on 2026-12-04. It is not one of the thirteen host images.
The DLL links original XP DEM time and short-name routines from the local source tree.

## Classic Win16 path preparation

Operation 18 reuses the drive and current directory provided by SYS.
Mode zero resolves a name for an existing Unicode operation, including
creation of a new leaf. Modes 4E, 5A and 60 request real DOS aliases for
FindFirst, temporary file creation and Truename respectively. This requires
the matching W9XLFN.386. The request size stays unchanged.

## Extended disk space

Operation 17 shares the 44-byte search result slot. The existing directory
open resolves the guest path once. FileFsFullSizeInformation on that handle
supplies caller-available and total units. Never query a guest drive letter
as a host path. Return directory and provider errors to the caller.
For counts beyond DWORD range, double the logical cluster size and round
counts down together until they fit. Fixed-unit counters saturate independently.

## Boundary

W9XCORE INT2F E7A5/4C46 version 1 still returns the saved original DOS entry.
Version 2 lazily registers W9XLFN.DLL using existing BOP58 and returns an
interrupt-style Unicode-open callback only after successful initialization.
The module name is fixed. Required worker exports are resolved during
DLL_PROCESS_ATTACH; an unavailable interface rejects loading before BOP58
registration. DllMain only queries the already loaded executable exports,
without guest calls, I/O or loading other modules. LfnInit clears CF after
successful loading. This avoids the original registration routine retaining
a module whose initialization returned CF1. The isolated launcher places this DLL in PATCH and
prepends that host directory to PATH. This uses existing DLL search semantics;
it is not a claim of exclusive package-path binding.

W9XLFN.386 validates the caller byte string and asks guest IFSMGR BCSToUni
(service 0040:0042) to convert the caller ANSI/OEM character set to UTF16.
The callback gets the PSP through the saved original DOS AH51 in the same
nested guest execution context. DS:SI addresses the fixed 1156-byte request.
No native pointer or native handle crosses the guest ABI. request.h specifies
version 2, with operation 1 (open), 2 (mkdir), 3 (rmdir), 4 (attributes),
5 (rename), 6 (volume), 7 (path conversion), 8 (first), 9 (next), 10 (close),
12 (file deletion), 15 (short name), 17 (space) and 18 (path preparation).
Directory changes and SUBST enter DOS directly. For operations 7 and 18
the paired VxD can set the reserved word to 1 only with an empty short
cwd to signal CDS overflow. This field stays within the addon.
The path length excludes its required terminator.
AX7141 uses operation12 for both SI=0 and nonzero SI. Single-file mode rejects
wildcards. Wildcard mode uses the XP DEM attribute filters on a local native
cursor, closes it on every exit, and never recurses into directories. Both
modes use a mapped DELETE open with delete-on-close and open-reparse-point. Read-only and
sharing errors are preserved. As in original DOS, wildcard deletion stops at
the first error but reports success if any prior file was deleted. No second
matcher, path mapper or search-handle registry is introduced.
The VDD copies the request for synchronous processing and rejects bad lengths,
versions, reserved modes/actions and embedded NUL before opening a file.

The VDD normalizes fully qualified DOS names before
opening only the ASCII drive root through CreateFileOem. The worker resolves
SUBST and the selected VM mapping. GetFinalPathNameByHandleW supplies the
Unicode host root for CreateFileW and FindFirstFileW. Neither the host root
nor the guest suffix passes through the OEM page. Mapping failure ends the
request. The VDD keeps no drive table or cached root. A successful
native handle is associated with the explicit DOS PSP through the original
VDDAllocateDosHandle and VDDAssociateNtHandle exports. Allocation failure closes
the native handle. Association is a void/infallible original ABI and transfers
ownership to DOS; no private handle registry or separate close operation exists.
Subsequent read/write/seek/close and task-exit cleanup remain with DOS.

## Original-first review

The existing demLFNOpenFile byte-path entry already owns the required DOS
open semantics, but converts with the host OEM page before opening and exposes
no Unicode-input variant. Linking that translation unit into an addon would
pull in private DEM state and reproduce DOS ownership. The approved narrow
adapter reuses its exported JFT/SFT APIs and the mapped drive root.
Action/access/share mappings were checked against demlfn.c and
its dem lfn header; no original body is copied or modified. FATCMP95's VDD
registration/export binding is the existing same-owner pattern. FATCMP95 code,
volume state and file semantics are not extended with unrelated LFN behavior.

The protocol and adapter are newly authored. The guest conversion ABI is
corroborated by the Microsoft DDK header reproduced in the publisher's
[driver-model samples](https://resources.oreilly.com/examples/9780735618039/-/blob/3fa84e6862c19aece06eaa547aa83cc2e1a41763/9780735618039_files/Samples/AppendixA/Newstub/Ifsmgr.h)
and the service's [original interface research](https://www.geoffchappell.com/notes/windows/archive/codepage.htm).
No external code from those pages is imported.

## Verification and limits

Build the whole cooperating trio through the canonical addon build:
`tools/build-addon.cmd w9xcore-sys`, `w9xlfn`, and `w9xlfn-tests`.
Publish through `tools/publish-addons.cmd`; addons remain in assets/release.
No copy belongs in O:/WINNT or assets/winnt.zip.

T490 S17 imports and verifies this snapshot in the main tree. Its
[review](../../../../../docs/etc/evidence/t490-s17/review.md) owns current results.
Historical side runs are reference evidence only. The native fixture checks
actual DLL binding/dispatch, file and namespace contracts, DOS allocation
failure rollback, enumeration EOF/close and failed allocation without host
handle growth. Its mocked DOS owner is not guest-lifecycle evidence.
The original Win95 witness checks guest NLS, exact names/data, relative paths,
short aliases, enumeration and child normal/forced exit on an isolated copy.

Namespace operations use mapped source/parent handles and a validated leaf.
Rename to a long target generates a destination-based DOS alias through
RtlGenerate8dot3Name and SetFileShortNameW, retrying actual name collisions
up to 1024 candidates. A legal 8.3 target is its own DOS name. The source's
obsolete or temporary alias is not reinstated. Before a long-target rename,
the opened object's normalized primary name and actual alias are captured;
an alias assignment failure attempts to restore both names, even when the
caller opened the source by its short alias. Concurrent namespace changes
can also prevent rollback; this is not an atomic multi-operation transaction. Path conversion obtains
DOS current-directory state through the SYS callback. It never uses a host
working directory or a second INI parser.

Searches reuse the original DEM search table and its current-PDB ownership.
Searches accept FILETIME (SI=0), DOS-packed dates (SI=1) and original DEM
attribute filters. Invalid formats remain chained. Failed initial result delivery closes
the allocated search. Task cleanup is checked separately from explicit close.
The bounded protocol does not claim complete DOS7 LFN coverage, concurrent
reentry, all DOS VMs, fresh Setup acceptance or shutdown-to-DOS support.

## Enumeration time ownership

The public search selection accepts SI=0 and SI=1. Private action1
calls the locally linked dempLFNConvertFileTime(dtfDos). The VDD owns
no alternative date clamp, rounding or hundredths algorithm. For SI0 the VxD then
uses the original guest AX71A7 DOS-to-FILETIME conversion, preserving the
guest timezone policy. This follows original DOS enumeration precision,
including its two-second rounding and minimum-date handling, rather than
promising host filesystem precision that the original path does not retain.
All three fields use the same provider. First-result conversion failure
closes its allocated search; subsequent failure retains the caller's search.
No worker time exports are required.

## Attribute and request contracts

AX7143 selects BL0..8. Attribute reads return the same mask in AX and CX;
writes ignore volume-id and reject non-settable bits with DOS access denied.
Compressed size uses GetFileInformationByHandleEx on the mapped handle.
Timestamp storage uses GetFileTime/SetFileTime; packing, rounding and volume
UTC policy use original demLFNFileTimeControl/dempUseUTCTimeByHandle.
The original last-write clamp exception is retained. All VDD operations share
request-header validation; opens also use the common counted-path check.

The DLL uses Win32 Unicode enumeration for 714E and 714F. Original XP
303 allocates a PSP-owned handle. 306 validates it before each continuation.
The DLL retains the filters with a borrowed cursor identity per search slot.
305 closes the search via 71A1. No new host export is required.

The SYS callback supplies the short DOS cwd. With a VM-marked CDS
overflow and an empty short result only, path operations 7 and 18 use
the existing GetEnvironmentVariableOem drive entry. DOS receives short
aliases for chdir and SUBST. Long spelling is recovered from the filesystem.
For 7160 the VxD obtains the substitution via DOS before expansion.

For SI=1 enumeration the original DEM-packed bytes are returned unchanged;
only SI=0 invokes the original guest DOS-to-FILETIME conversion. No new time
algorithm, handle registry or mapping implementation is introduced.

## Remaining namespace API boundaries

Volume-label-only searches (WinMe CX=0008 and DEM CX=0808) query the mapped directory handle and use
native RtlIsNameInExpression matching. After this single result, pass a real
exhausted Win32 device search (FindFirstFileW on NUL) to XP ordinal 303.
The device contributes no name or metadata. XP FindNext reports EOF and
close/PSP cleanup releases the ordinary entry. Never pass an invalid cursor,
which XP reserves for deferred searches with a saved pattern.
Close uses the XP demWOWLFNEntry 71A1 service with BX and the returned
carry flag. This operation needs no guest pointer. The XP DEM owner checks
the PSP, closes an existing cursor and frees the entry in either case.
No label state or second search table is allocated. Labels follow the existing
mapped filesystem's volume-information policy; no private FAT label is invented.

713B/7147 retain original LCDS/CDS/TDB ownership. Queries expand the original
short cwd to Unicode. 7160 short-path modes 1 and 8001 require
DOS-addressable components. If the host returns a long component unchanged,
the adapter uses the rename provider's collision-aware generator to assign
a persistent filesystem alias below the guest drive root. It checks existing
aliases by handle and queries the complete path again before returning it.
An assignment failure reports an error. Already assigned aliases persist.
Full and long path queries, UNC paths and 71A8 spelling generation do not
assign aliases.

71AA preserves the original OEM target spelling through DOS SUBST create/query/remove providers, which
already use the worker's compat mapping bindings. No native host-wide SUBST is
introduced. 71A8 uses the original short-name generator through its Unicode
entry with a call-local string descriptor. The VxD
handles explicit ANSI/OEM/Unicode input/output encodings, including UTF16 page
boundaries. No short-name generation algorithm was duplicated.

71A6/A7 and ordinary AH57 retain original handle/time services: these operate on
DOS-owned handles or numeric time values rather than pathname encodings. 71A9
real-mode server/global handles remain outside this protected-mode adapter.
AX71A0 advertises bit4000 for this protected-mode LFN namespace. Use the matching worker and guest drivers together. Win98 runtime qualification uses its separately
tracked DOS7.1 experimental COMPAT95 and existing NLS launch configuration;
this does not certify that experimental driver's lifecycle or Win98 Setup.
