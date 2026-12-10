# T495 S5 P10 — single-file LFN deletion

## Scope and original contract

Owner2026-12-10 admits formalizing single-file deletion only. Handle-table
expansion is deferred for a separate design discussion. Timer and DOS7.10
experiments remain build-only. Original guest binaries and all thirteen host
components are unchanged; non-error mirror increment is zero points/lines.

The original demLFNDeleteFile distinguishes wildcard and single-file requests.
For the latter it rejects * and ? and performs ordinary file deletion; search
attribute filters belong to its wildcard branch. The addon retains this split.
LFNCMP95.386 selects protected-mode INT21 AX7141 only when SI=0, converts the
checked DS:DX string through the existing guest NLS path, and uses operation12
of the existing synchronous version2 request. Other SI values chain unchanged.

The DLL uses the existing mapped wide open provider with DELETE access and
OPEN_EXISTING, queries the object type, rejects directories and applies file
disposition through the opened handle. Read-only and sharing failures remain
real errors. FILE_FLAG_OPEN_REPARSE_POINT selects the link itself rather than
following it for deletion. The temporary handle is always closed; no DOS
handle or new ownership table is introduced. Existing namespace, request
serialization and AX/CF/TCB_extErr publication remain the owners.

## Maintained tests

- The assembled VxD fixture verifies SI0 selection, SI1/FFFF chaining and
  operation12 request encoding.
- The native DLL fixture covers Unicode long names, actual deletion, read-only
  and sharing rejection, missing files, directory rejection, invalid action,
  wildcard rejection and handle balance after repeated failures. It exercises
  both the linked source and the actual loaded DLL registration/dispatch.
- The real Win95 /lfn-smoke fixture creates a long-name file, observes read-only
  rejection, clears that attribute, deletes it and observes file-not-found on
  a repeated deletion. It also rejects directory deletion. The host checks the
  deleted name is absent while the existing directory/child witness survives.
  Stages8/9 use the existing 32-DWORD result; no new test binary is introduced.

This is not complete DOS7 LFN coverage. Wildcard deletion, other attribute
subfunctions and other delegated operations are not newly qualified here.
The reparse-point flag is a code-level precaution; this batch does not claim
an actual symbolic-link guest integration case. Win98 Setup remains open.

## Verification

The [final receipt](t495-s5-lfn-delete-result.json) records publication hashes,
commands and results. The old DLL fails the new deletion contract; the new
loaded DLL passes. Focused addon verification passed26/26 groups. The complete
SPC486 unit checkpoint passed601/601: preparation14.211s, aggregate build80.424s,
aggregate execution76.934s, wall140.471s (parallel phases overlap).

Canonical addon builds and publication passed. Only LFNCMP95.386, LFNCMP95.DLL
and their addon manifest changed in assets/release. All26 hashes of the existing
P8 host publication were rechecked; no host publication or O:/WINNT modification
was performed. Two executable source files and the private request header
changed since P9 Full, below the ten-file checkpoint. This is an ordinary
addon-only P, not S5 closure or a new Full acceptance.

One isolated Win95 start from O:/drivec/WINDOWS passed desktop/driver/volume,
exact mapped-source writes, rename aliases, the new deletion assertions,
WAV/MIDI and fullscreen return. The existing approved exit1 remains explicit;
it is not normal exit0. The install source and original guest binaries were
unchanged. Running Win98 research copies were not updated or retired.
