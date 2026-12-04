# Central filesystem provider baseline

Read-only inspection of the existing diagnostic build map; this is not a new
build or proof of complete call coverage. The cache last linked runtime11.
Map SHA256: 08803da68230ece738b0f7fb44f26006d952d2e9c8eed82d487b0e04b36c97c5

| Symbol | Existing map evidence |
| --- | --- |
| CreateFileOem | `0001:0016b910       _CreateFileOem@28          0056c910 f   original-mvdm-host-oemuni:file.obj` |
| FindFirstFileOem | `0001:0016ba50       _FindFirstFileOem@8        0056ca50 f   original-mvdm-host-oemuni:file.obj` |
| GetFileAttributesOem | `0001:0016bfb0       _GetFileAttributesOem@4    0056cfb0 f   original-mvdm-host-oemuni:file.obj` |
| SetFileAttributesOem | `0001:0016c830       _SetFileAttributesOem@8    0056d830 f   original-mvdm-host-oemuni:file.obj` |
| DeleteFileOem | `0001:0016b9e0       _DeleteFileOem@4           0056c9e0 f   original-mvdm-host-oemuni:file.obj` |
| MoveFileOem | `0001:0016c4e0       _MoveFileOem@8             0056d4e0 f   original-mvdm-host-oemuni:file.obj` |
| SetCurrentDirectoryOem | `0001:0016c740       _SetCurrentDirectoryOem@4  0056d740 f   original-mvdm-host-oemuni:file.obj` |
| GetCurrentDirectoryOem | `0001:0016bde0       _GetCurrentDirectoryOem@8  0056cde0 f   original-mvdm-host-oemuni:file.obj` |
| GetShortPathNameOem | `0001:0016b130       _GetShortPathNameOem@12    0056c130 f   original-mvdm-host-oemuni:process.obj` |
| opennt_NtOpenFile | `0001:00187230       _opennt_NtOpenFile@24      00588230 f   softpc-win32-bindings:ntioapi_facade.obj` |
| opennt_NtCreateFile | `0001:001871a0       _opennt_NtCreateFile@44    005881a0 f   softpc-win32-bindings:ntioapi_facade.obj` |
| MvdmCreateFileA | `0001:00183010       _MvdmCreateFileA@28        00584010 f   softpc-win32-bindings:console_services.obj` |
| MvdmCreateFileW | `No public symbol match; absence is not proof of no calls` |
| demGetDrives | `0001:001596f0       _demGetDrives              0055a6f0 f   original-mvdm-dem:demgset.obj` |
| compat_guest_file_create_oem | `0001:0017b170       _compat_guest_file_create_oem@28 0057c170 f   softpc-bindings:guest_oem.obj` |

## Integration decisions

OEM file operations and OEM short-path conversion are currently supplied by
original-mvdm-host-oemuni (file.obj and process.obj). They are the shared
encoding/API boundary, not a sufficient boundary for all operations.
Direct NT opens currently select ntioapi_facade.obj, whose implementation
forwards unchanged object attributes. Direct Win32/LFN calls need their own
selected facade binding; the NT wrapper cannot intercept calls internal to
host kernel32. demGetDrives retains original process-device-map semantics.

MvdmCreateFileA is present for Console endpoint dispatch. No public W symbol
match must not be interpreted as proof that the source lacks its implementation:
console_services.c contains both A and W implementations and link elimination
can remove unreferenced entries. Guest create must preserve device dispatch.

The next coverage table must additionally map actual compiled source units to
headers/macros and imports, distinguish guest paths from package resources,
and include WOW composition. This table deliberately records only confirmed
symbol providers, not speculative complete routing.

## Retired production experiment wiring

Removed project-owned NTSRV private-drive watch member/include, two unused
close calls, unused service system-root include/comment, x86/x64 private-map
build/archive entries, and worker host-CWD rebind build/archive entry. Sources
and old packages remain retained for reproducibility. No original mirror is
changed by this cleanup. New production binaries require a subsequent build;
previous map evidence remains explicitly tied to its hash above.

## Shared mapping and separate path contexts

The cleanup build completed exit0; log is boundary-audit/cleanup-build.log.
This build precedes the path-context change below and does not verify it.

The resolver now owns a reference-counted immutable guest_drive_map shared by
contexts. Each compat_guest_drives retains its own lock, current drive and
per-drive current directories. clone_context snapshots directories atomically,
retains the map, and never reloads INI or modifies host CWD. All existing file
adapters continue using the same resolver; no second path mapping function was
introduced. Callers must retain a live source for clone and retire operations
before closing a context, as before.

Focused /W4 /WX build context-build.log exits0. Run context-5727fe5c1ddd491b827f596011ba3e63 exits0,
including shared-map independent CWD, per-drive relative path, closing the
parent clone before using its child, and the prior resolver/file suite. The
original owner remains live in this test, so last-map-reference destruction
under concurrent load is not claimed. This is a native prerequisite only;
DOS VM/WOW context selection is not yet wired into production.

Additional source boundary: GetCurrentDirectoryOem in oemuni/file.c invokes
RtlGetCurrentDirectory_U directly; SetCurrentDirectoryOem also uses its own
same-CWD check. demlfn.c dempSetCurrentDirectoryWin32 updates =X: through
SetEnvironmentVariableOem even when that drive is not current. The facade
coverage table must account for those RTL/environment paths and the existing
CDS/TDB guest state, not merely substitute Win32 SetCurrentDirectoryW.

## Per-drive state operations

The shared resolver now exposes set_drive_directory (explicit drive, preserves
default drive), select_drive (zero-based, preserves remembered directory), and
get_drive_directory. Existing set_directory retains its Win32-style behavior.
Both setters use the same locked resolver and directory-validation helper;
failed validation commits no state. No host environment or host CWD is changed.
Drive selection checks the guest logical mask, not directory existence: selecting
a configured drive does not imply its backing root is currently accessible.

Focused /W4 /WX drive-state-build exits0. Native run drive-state-634f127950364913a61922db94caed87 exits0,
including D-default/C-directory update, remembered C directory after selection,
invalid index rejection and failed directory update retaining the prior value.
The previous focused suite also passes. These provide the common state API for
RTL/OEM and =X: adapters; those production adapters and actual VM context
selection are still pending. This is not a real guest directory-operation pass.

## Common path API and removal of CONFIG-specific policy

Added explicit-context full-path, current-directory and short-path result
adapters in guest_files. All use the existing resolver/context, with one shared
buffer-copy convention. Full path returns the guest drive spelling; its file-part
pointer points inside the supplied result buffer. Short buffers return required
size without modifying their contents; input/output aliasing is supported.
Focused tests verify these properties plus root-path null file-part handling.

Removed unused compat_guest_config_create/short_path/delete and their narrowly
coupled tests. The rejected first-mapped-root policy is no longer executable
production source. Exact pre-removal sources remain in
build/private-drives/boundary-audit/superseded-config and historical evidence
is retained. The generic explicit-directory temp creator and its write/read,
inheritability, unique-name and missing-directory tests remain. No original
cmdconf patch was applied; its old proposed patch is now obsolete and cannot
be used with current headers. Startup production routing is still unresolved.

Final /W4 /WX central-api-build exits0 and native run central-api-e52b86571f89402b8b591e3ffdacf0cb exits0;
source/binary hashes are retained in that run. This is not a new production
package or proof of DOS/WOW binding. Existing worker runtime still has only the
four experimental DEM opens; public API binding and device dispatch remain
next integration work.

## Shared Win32 ABI facade

Added guest_fs.c/include/guest_fs.h as a bound ABI facade for delete, attributes,
mkdir/rmdir, FindFirst, MoveFileEx, full/short/current paths, SetCurrentDirectory,
drive type/space/list. Every wrapper delegates to the same explicit-context
operation layer; no wrapper performs its own drive-prefix translation. A mapped
error never invokes the native fallback. Without mappings the native ABI is used.
OEM create now obtains its context from this same facade; the former OEM-only
singleton was removed. The existing bind function delegates for compatibility.

The process-default context is borrowed, installed before producers start and
removed after retirement. It is NOT a VM scheduler selector and must not be
switched concurrently. VM-specific context routing remains pending; explicit
clone tests do not establish real VM dispatch. Device-aware CreateFile W/A,
encoding adapters, NT object attributes and original production call binding
also remain pending. No whole-process API hook or forced global header was added.

Worker production/fixture archives now list guest_fs.obj. Full product build
has not yet run after this change. Focused /W4 /WX build bound-fs-build exits0;
run bound-fs-6c77f647c49d4c49a1de947b14dc77d3 exits0. The test binds once, uses OEM create/write then Unicode
attributes/rename/enumeration/delete on the same file, verifies read-only delete
failure, guest-only full path, unchanged host CWD and native behavior after
unbind. Existing focused tests pass too. This is interface-level native evidence,
not DOS/WOW runtime coverage or proof that every declared wrapper was exercised.

## Common CreateFile routing

OEM create now performs only CP_OEMCP conversion and delegates to
compat_guest_fs_open. Unicode CreateFile delegates to the same open operation;
DOS read-attribute retry is an explicit option resolved once before both attempts.
Ordinary files use the shared resolver. CONIN$/CONOUT$ keep their device names;
DOS-device classification is retained, while explicit device/UNC namespace paths
remain subject to the resolver restriction. Named pipes and DOS path-with-NUL
validation are not newly established by this change.

A typed open provider is installed before producers start. NTVDM supplies its
existing MvdmCreateFileW through a declaration-only console_file.h, keeping the
existing Console dispatch rather than calling native CreateFileW directly.
Cleanup restores the default after producer retirement. The provider operates
on the resolved backing path (or device name), never on an unmapped guest file.
It must not call the guest facade recursively. Device endpoint correctness still
requires an actual worker test; a native default-provider fixture is insufficient.

Initial /WX build failed C4232 for static initialization from dllimport address;
fixed by selecting the native default at call time. open-common-build2 exits0.
Native run open-common-9905b2b9e1f74e74bc16faf56716bfb0 exits0 and reads back OEM-written ABI bytes through the
Unicode create facade, then runs previous file/device/path/context cases.
Full product build is next; no new guest runtime pass is claimed.

## Provider contract controls and pre-open path conversion

Native provider-build exits0; run provider-366234a40f8e4b26afa6e24115945c5b exits0. A test-only provider
records inputs and returns access denied. Between OEM read attempts it changes
context CWD from C:/sub to D:/. Both attempts must retain exactly the same native
backing filename; first access adds FILE_WRITE_ATTRIBUTES, second removes only
that extra access. CONOUT$ reaches the provider unchanged once, and raw volume
syntax is rejected before provider invocation. These assert dispatch/retry
contracts, not actual Console endpoint operation.

Read-only call-boundary audit finds these pre-open consumers:

| Original consumer | Existing operation | Required centralized binding |
| --- | --- | --- |
| oemuni/file.c GetFullPathNameOem | RtlGetFullPathName_U, byte-sized buffer/result | RTL-compatible adapter to shared guest full path; preserve byte/character conversion and file-part pointer |
| oemuni/file.c GetCurrentDirectoryOem | RtlGetCurrentDirectory_U | Read selected guest context; no host PEB current-directory state |
| oemuni/file.c SetCurrentDirectoryOem | CheckForSameCurdir reads PEB, then RtlSetCurrentDirectory_U | Guest-aware equality check and setter; bypassing setter based on host equality is incorrect |
| oemuni/process.c environment wrappers | Get/SetEnvironmentVariableA after conversion | =X: entries use guest per-drive state; ordinary variables retain original behavior |
| demlfn.c short-name directory query | constructs NtPathName and calls NtOpenFile with NULL root | Preserve guest path origin until common resolution; avoid exposing host QueryDosDevice prefixes |
| demlfn.c file attribute-time open | RelativeName.ContainingDirectory returned by RTL conversion becomes RootDirectory | Do not accept host CWD optimization as a guest directory handle; translate before conversion or use a guest-aware NT-name adapter |

This narrows the integration requirement: one resolver behind API adapters,
including path conversion BEFORE direct NT opens. An NtOpenFile-only hook would
be too late to recover the guest drive from an arbitrary host directory handle.
No guessed reverse mapping or implicit host-root allowance is introduced.
The full product common-build is still running at this record; no result yet.

## Common-layer product build and isolated startup regression

common-build completed exit0; stage-common.cmd staged runtime12 with coherent
component validation exit0. The new link map selects guest_oem.obj ->
guest_fs.obj (compat_guest_fs_open and bind/provider) and includes
MvdmCreateFileW from console_services.obj. This confirms product composition,
not coverage of still-unbound original file APIs.

The existing modern-pwsh private-desktop run-dos.ps1 ran serially against fresh
physical package identities, with OpenCreateOnly/SkipBuild:

- NoMapping: dos-f9d1ff0855ab4ecfb33275a85b9333cc passes guest exit10 and no
  result file, as expected when the mapped sentinel is absent. Worker exit is
  observed. This establishes actual guest startup on the new package.
- InvalidTarget: dos-7d828856568040d59b7beb4624a955ea passes startup exit1067
  with no guest result and worker exit observed. It is expected failure-path
  coverage, not a guest program execution pass.

Run logs/manifests and observer results remain under build/private-drives;
supervisor logs/PIDs/exits are in boundary-audit/runtime12-*. No global drive
mapping or shared install was modified. Valid-map startup was not repeated:
startup temp producer binding has not changed, so its prior failure remains
unresolved. No Full/Win31/Win95 acceptance or mapped-path completion is claimed.


## ANSI file entry points and native temporary-name contract

ANSI path operations now convert according to AreFileApisANSI and enter the same
Unicode filesystem facade. Create/delete/attributes/directory/move operations
contain no independent mapping policy. The native fixture changes ANSI/OEM file
API mode, derives the corresponding Unicode filename and verifies that both
interfaces address the same file. ansi-build exits0; the recorded latest-ansi
run exits0. This is not original OEM provider integration.

The common temporary-name operation resolves the caller's requested directory
once, calls native GetTempFileNameW on that backing directory, and returns the
leaf joined to the saved guest directory. It preserves native prefix and unique
number behavior, including nonzero unique meaning name-only, without choosing a
new directory or reverse-matching aliased map roots. Both guest and backing
names currently must fit the native MAX_PATH temporary-name contract; long
backing directory support is not claimed. ANSI output conversion failure deletes
the file created by this call (unique=0) and preserves the conversion error.

Focused /W4 /WX temp-api-build exits0. Run temp-api-c8c42adfbabd4b4fbb070685db081726 exits0,
with source/binary SHA256 and process identity in its directory. The fixture
checks distinct generated names, explicit-number name-only behavior, write then
short-path reopen/readback, A/W deletion, and absent-directory failure leaving
the output untouched. The previous resolver/file/context controls also pass.
No new product package or actual guest acceptance is implied. Runtime12 remains
the last product package; it predates these ANSI/temp additions. cmdredir and
cmdconf still require the audited shared-provider binding, and mapped startup
must not be reported fixed from these direct API checks.
