# LFNCMP95 host addon

This x86 VDD is the host half of the independently authored LFNCMP95 adapter.
The owner approved it on 2026-12-04. It is not one of the thirteen host images.
The worker exports the existing DEM time provider; original algorithms and guest code remain unchanged. Candidate builds are not releases.

## Boundary

COMPAT95 INT2F E7A5/4C46 version 1 still returns the saved original DOS entry.
Version 2 lazily registers LFNCMP95.DLL using existing BOP58 and returns an
interrupt-style Unicode-open callback only after successful initialization.
The module name is fixed. Required worker exports are resolved during
DLL_PROCESS_ATTACH; an unavailable interface rejects loading before BOP58
registration. DllMain only queries the already loaded executable exports,
without guest calls, I/O or loading other modules. LfnInit clears CF after
successful loading. This avoids the original registration routine retaining
a module whose initialization returned CF1. The isolated launcher places this DLL in PATCH and
prepends that host directory to PATH. This uses existing DLL search semantics;
it is not a claim of exclusive package-path binding.

LFNCMP95.386 validates the caller byte string and asks guest IFSMGR BCSToUni
(service 0040:0042) to convert the caller ANSI/OEM character set to UTF16.
The callback gets the PSP through the saved original DOS AH51 in the same
nested guest execution context. DS:SI addresses the fixed 1156-byte request.
No native pointer or native handle crosses the guest ABI. request.h specifies
version 2, with operation 1 (open), 2 (mkdir), 3 (rmdir), 4 (attributes),
5 (rename), 6 (volume), 7 (path), 8/9/10 (search first/next/close), and
12 (single-file deletion); path length excludes its required terminator.
AX7141/SI0 uses operation12; other SI values chain to the original provider.
Deletion rejects wildcard paths and directories, preserves read-only/sharing
errors and closes its temporary mapped handle. Reparse points are opened as
links rather than following them to a target for deletion. No DOS handle is
allocated for this namespace operation.
The VDD copies the request for synchronous processing and rejects bad lengths,
versions, reserved modes/actions and embedded NUL before opening a file.

The host calls the existing compat_fs_CreateFileW export. It neither parses
ntvdm64.ini nor opens guest paths directly with native CreateFileW. A successful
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
adapter instead reuses its exported JFT/SFT APIs and the existing wide-path
provider. Action/access/share mappings were checked against demlfn.c and
its dem lfn header; no original body is copied or modified. FATADD's VDD
registration/export binding is the existing same-owner pattern. FATADD code,
volume state and file semantics are not extended with unrelated LFN behavior.

The protocol and adapter are newly authored. The guest conversion ABI is
corroborated by the Microsoft DDK header reproduced in the publisher's
[driver-model samples](https://resources.oreilly.com/examples/9780735618039/-/blob/3fa84e6862c19aece06eaa547aa83cc2e1a41763/9780735618039_files/Samples/AppendixA/Newstub/Ifsmgr.h)
and the service's [original interface research](https://www.geoffchappell.com/notes/windows/archive/codepage.htm).
No external code from those pages is imported.

## Verification and limits

Build the whole cooperating trio through the canonical addon build:
`tools/build-addon.cmd compat95`, `lfncmp95`, and `lfncmp95-tests`.
Publish through `tools/publish-addons.cmd`; addons remain in assets/release.
No copy belongs in O:/WINNT or assets/winnt.zip.

T490 S17 imports and verifies this snapshot in the main tree. Its
[review](../../../../docs/etc/evidence/t490-s17/review.md) owns current results.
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
DOS current-directory state through the SYS callback, then uses mapped wide
FindFirst for each component, never host cwd or a second INI parser.

Searches reuse the original DEM search table and its current-PDB ownership.
Win32 FILETIME/unfiltered searches are selected; other filter/time contracts
chain to the original guest provider. Failed initial result delivery closes
the allocated search. Task cleanup is checked separately from explicit close.
The bounded protocol does not claim complete DOS7 LFN coverage, concurrent
reentry, all DOS VMs, fresh Setup acceptance or shutdown-to-DOS support.

## Enumeration time ownership

The public search selection remains Win32 FILETIME (SI=0). Private action1
requests the worker's original dempLFNConvertFileTime(dtfDos); the VDD owns
no alternative date clamp, rounding or hundredths algorithm. The VxD then
uses the original guest AX71A7 DOS-to-FILETIME conversion, preserving the
guest timezone policy. This follows original DOS enumeration precision,
including its two-second rounding and minimum-date handling, rather than
promising host filesystem precision that the original path does not retain.
All three fields use the same provider. First-result conversion failure
closes its allocated search; subsequent failure retains the caller's search.
The DLL refuses loading against an older worker without that export.
