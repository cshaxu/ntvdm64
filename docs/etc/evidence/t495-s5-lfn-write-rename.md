# T495 S5 P9 — LFN write paging and destination short names

## Scope and design

The owner requested both LFNCMP95 repairs, maintained unit and integration
coverage, and Full delivery. Base is 2d97258d861a7dcfb0f45907bba2f223a7ce5556.
This addon delivery does not close S5 or establish completed Win98 installation.
Original guest binaries and the thirteen host components are unchanged.
The non-error mirror increment is zero points and zero lines.

LFNCMP95.386 handles ordinary protected-mode DOS AH40 writes before the original
converter reserves its transfer buffer. It validates the source descriptor and
range, releases shared request scratch, locks the source pages, calls the
original predecessor synchronously, and unlocks while retaining its result.
Lock ownership is per invocation, including nested calls. Zero-length writes
chain unchanged; invalid ranges, scratch contention and lock failure return
explicit errors. This prevents source page-in from reentering a converter whose
outer write already owns all available transfer space. No transfer-buffer size
increase or successful zero-byte read is substituted for the original operation.

LFNCMP95.DLL generates a long rename destination's short alias using the native
8.3 generator and the actual directory's collision checks. Short destinations
are their own DOS names. If alias assignment fails, rollback restores the
opened object's actual primary and alternate names, even when it was opened
through an alias. The installer can rename a short directory through a temporary
name to its final long name without retaining the temporary short alias.
There is no installer-name or Windows-version special case.

## Maintained verification

- `test/addon/win95-drv/lfncmp95-386/lfncmp-machine-test.c` executes the assembled
  handler: nested distinct page ranges and release order, preserved results,
  invalid mappings, lock failure, sixteen-bit count, and empty-write reentry.
- `test/addon/win95-drv/lfncmp95-dll/vdd-contract.c` covers temporary renames,
  collisions, short destinations, alias-opened rollback, handle balance and
  actual DLL registration/dispatch. The old binaries fail the new controls.
- `test/integration/lfncmp95/win32-io-regression.h`, called by `/lfn-smoke`, maps
  an untouched file source and writes 65,566 unaligned bytes through real Win95
  APIs. Both the guest and the runner compare every byte. The guest also renames
  a short directory through a temporary name and reopens its child via the final
  short alias; the host checks exact long name, alias contents and temporary-name
  absence. This is part of the maintained `win95-desktop-audio` Full gate.
- The separate directory fixture now checks the destination-derived alias and
  rejects the obsolete source alias instead of requiring the previous bug.

The integration case exercises file-backed source writes but does not measure
whether a particular run incurred nested page faults. Forced nested entry is
covered by the machine-level unit case. Win98 Setup and its eventual desktop
remain a separate end-to-end acceptance obligation.

## Build, publication and results

Cached x64 and x86 SPC486 builds passed. The addon publisher updated only
`assets/release`; no addon was copied to O:/WINNT or winnt.zip. The unchanged
P8 host package 5D152A15-CE26-4567-AE1F-AFC3B851D747 was reused after verifying
all 26 host publication hashes. The JSON receipt records final addon hashes.

The configured maintained suite passed 601/601 (SPC486). Preparation was731ms,
cached build77,812ms, execution46,788ms and wall time95,721ms; parallel lane
components overlap. The separate focused addon run passed26/26 with old-image
negative controls. The published-addon Win95 targeted test passed desktop,
LFN/volume, exact write/rename witnesses, WAV/MIDI, fullscreen return and exit.

The first Full attempt retained nineteen passing integration gates and the
passing unit checkpoint. Two harness failures were corrected: the Full command
omitted its retained terminal observer, and a newly initialized local array
introduced an unavailable CRT memset into the CRT-free guest fixture. Neither
failure demonstrated a product regression; the latter failed before guest
launch. Only failed or unexecuted gates are retried. Final Full results are
recorded in the [consolidated receipt](t495-s5-lfn-write-rename-result.json):
36/36 integration gates pass on the same published host/addon identities.
The second attempt also recorded a MIDI endpoint sequence miss and a WOW launch
blocked by a concurrent DOS4GW broker. The affected gates and outstanding WOW
SOL gate passed serially. No product change was made between these attempts;
the MIDI retry does not establish a root-cause repair for the earlier miss.

Local reproducible commands, individual failures and output bytes are retained
under `build/t495-s5-p9`; focused controls are in
`build/t495-s5-lfn-repairs/result.json`. No previous diagnostic host package is
used as acceptance for this delivery.