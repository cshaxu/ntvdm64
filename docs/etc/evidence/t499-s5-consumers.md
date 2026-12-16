# T499 S5 file and disk consumers

[Receipts](t499-s5-results.json) for published S4 host inputs and the
eight released Windows 9x driver images. Main aff24b38a. The later T498
closure changed only documentation. This is an acceptance-only pass,
with no production source, public test, launcher, configuration or
publication changes. The [S4 Full](t499-s4-results.json) covers 38 gates,
including the 1076-run unit checkpoint. Rechecked all 13 input identities
per installed run and all 26 deployed images against the same manifest.

## Installed copies

Run test/integration/lfncmp95/verify-win9x-api.mjs once for each installed
drive root W95C, W98C and WMEC. Use the release addon directory and
the original guest archive overlaid with the S4 release and manifest.
The witness runs from a private copy under a fresh package identity.
The original SYSTEM.DAT, USER.DAT, SYSTEM.INI and WIN.INI hashes matched
before and after. Each private stage was removed.

| Consumer | Guest version | Provider requests / successes | Setup media files / members |
| --- | --- | --- | --- |
| Windows 95 | 4.00 | 38 / 32 | 45 / 1968 |
| Windows 98 | 4.10 | 21 / 18 | 100 / 5584 |
| Windows Me | 4.90 | 21 / 18 | 54 / 5807 |

Provider counters include unsuccessful lookups. Acceptance checks the
guest stage and error, exact bytes in the Unicode directory, short name
readback, enumeration, deletion and absence, and available extended
space reporting. All three passed. The observer stops the private run
after receipt. This does not measure shutdown or boot speed.

## Actual BIOS path

Stage the normal run-multivol.mjs package layout with a metadata copy
of WMEC as C, a private D containing the released W9XFAT.SYS, and the
released DLL in the staged system32. Use the original CONFIG.NT with
a D drive device line in both private views. Require the driver's D7A1h
multiplex reply before issuing INT 13h AX 0201h for BIOS 80h.

| CX / DX | LBA | Status | Check |
| --- | ---: | ---: | --- |
| 1 / 0080h | 0 | 0 | MBR signature 55 AA |
| 1 / 0180h | 63 | 0 | VBR signature 55 AA |
| 2 / 0180h | 64 | 1 | Carry set and AX AA00h |
| 1 / 0080h | 0 | 0 | MBR still readable |

A fresh CHECK.OK on D and clean guest exit followed all four checks.
The DLL recorded one node and next cluster 2 throughout. This verifies
the [S1 failure](t499-s1-baseline.md) and [S2 repair](t499-s2-refresh.md)
through the guest SYS and DLL together. Capacity remains deferred by
owner direction. The S4 W9XFAT gate includes the native boot write,
second-volume isolation, session reset and unsupported-write controls
as well as normal, missing, duplicate and combined DOS runs. No physical
disk was used.

## Setup

Run test/integration/tools/setup/verify-win95-setup-media.mjs with each
flat media source, released payload and retain-prepared enabled. Original
streams, restoration, interrupted recovery, unrelated user files, source
identity and reapplication all passed. Launch each prepared PATCH/SETUP.CMD
through the private console observer with a blank mapped C and a private
runtime and media mirror. Verify both FAT files against release. The
original setup program reports SUBST and JOIN on mapped drives. Respond
with Escape only on its explicit continue prompt. Inspect the private
WININST0.400 files and the rendered Setup frame. All three
reached their graphical welcome page. The Me preparation
progress bar at 100% was followed by a separate welcome screen.

The first Win95 trial stopped at the console prompt and left a partial
stage after a busy-directory cleanup error. Verified its package, path,
absence of links and exited users before removing the remainder. For
later trials stop the observer before retiring the package. Exclude
initialization-only trials from the positive results. These tests cover
Setup disk access up to the recorded screen and separate installed
systems. No unattended installation, license entry or reboot was tested.
