# Windows 95 setup preparation

The CAB.EXE workflow completed original first-stage copying, automatic target
PATCH deployment, second-stage Explorer entry and ordinary relaunch using the
supplied Chinese upgrade media in isolated directories. This version requires
the S9 runtime filesystem exports and Run16 --resolve-guest-path support.
FATADD has no separate configuration or persistent private boot-state files.
Acceptance is indexed under docs/etc/evidence/t490-s9 in the repo.

## User workflow

1. Copy the supplied flat Windows 95 installation media into an isolated
   directory. Configure guest letters in the runtime's ntvdm64.ini if directory mapping is needed. FATADD uses that runtime filesystem provider without its own INI.
2. Run `APPLY.CMD media-copy payload-directory`. Omitted arguments
   prompt for the media and use assets/release for the payload.
3. Run the media's `PATCH\SETUP.CMD` with its guest path, for example
   `C:\SETUPIN --skip-scandisk`. Complete original Setup's first stage.
4. Run the installed Windows directory's `PATCH\WIN.CMD` for the second stage
   and later ordinary launches. There is no FINISH.CMD step.

The explicit `--skip-scandisk` option supplies `/IS`; default launch skips
no checks. SMC is not suppressed. The existing qualified media is a Chinese
upgrade release, using a copied Win3.1 directory and owner-supplied serial.
Other media layouts require their own verification.

## Cabinet preparation

`PREPARE-CABS.CMD media new-work cab.exe mouse.drv ini.exe` extracts the
original catalog, replaces mouse.drv in MINI and WIN95_03 continuation sets,
and updates SourceDisksFiles cabinet indices and the replaced member's size
in LAYOUT.INF. It replaces that catalog within the PRECOPY continuation set.
This Win95-specific policy resides in CMD, using generic CAB.EXE and INI.EXE.
CAB.EXE handles Cabinet metadata and continuation records, not INF contents.
No original guest executable instructions are modified.

CAB.EXE replace preserves existing compressed streams and continuation links, adding a separate compressed folder only in a cabinet with changed members. Unchanged cabinets retain their exact original bytes. Replaced members leave unreferenced old compressed data; flat-media CAB sizes may grow. Continued replacement members and unsafe through-folder layouts are rejected, never silently repacked. The qualified media changes only MINI1.CAB, WIN95_10.CAB and PRECOPY2.CAB; the other 26 cabinets remain byte-identical.

All native preparation outputs are new directories. APPLY finishes preparation
before replacing media and preserves only actually changed original CABs as adjacent `.CAB.BAK`
files, with original/adapted hash records in PATCH. Existing PATCH or backup
files cause refusal. No root SETUP.CMD wrapper is added or removed.
`UNAPPLY.CMD` verifies every current cabinet and backup before restoring the
original bytes. A corrupt backup or changed cabinet stops recovery. Failed
preparation retains staging; interrupted recovery may require inspection of
its retained hashes and backups. Unrelated PATCH files
are preserved. Use a media copy; never apply to the original external source.

## Installation handoff

Source PATCH contains SETUP.CMD and the common installed-Windows deployment
scripts. SETUP validates the guest source against the runtime's --resolve-guest-path query,
creates CONFIG/AUTOEXEC/PIF, loads FATADD, and launches original FORCEDOS with
`run16 --wait`. The third argument `--prepare-only` generates the profile
without execution; pass an empty second argument for default Setup checks.

Before launch it records hashes of existing Setup logs on configured volumes.
After the launcher returns it requires a changed log with FileCopy=Passed,
RootFilesRenamed=OK and Restart=Passed, the matching source path and an
unambiguous InstallDir. The launcher code is diagnostic: original Setup can
disconnect it during restart. Required WININIT inputs must exist in the target. It resolves that guest
directory through the same runtime query and invokes the same-package INSTALL.CMD to prepare
its PATCH, including the FATADD pair. A launcher exit code
alone, unchanged old log, failed copying or wrong source cannot select a target.

Installed WIN.CMD runs original WININIT.EXE when WININIT.INI exists, then starts
WIN.COM. It does not need a setup-specific option. COMPAT95 supplies the
bounded DOS-version compatibility; SETVER and INIT95 are not required.

## Packaging and evidence

`tools/build-addon.cmd cab` builds the generic utility. `PACKAGE.CMD new-output
built-payload` copies the explicitly selected tools, scripts and drivers and
records their hashes. It includes no Windows installation media or host runtime.
The selected runtime must already provide the correct drive mapping.

Tests separately cover generic Cabinet files, every repacked media member,
application/recovery, launcher profiles, script-only completion fixtures, and
actual isolated guest installation. A script fixture does not establish that
Setup completes, and a file-copy log does not establish second-stage desktop
entry. Final guest qualification must exercise source SETUP.CMD and target
WIN.CMD with the same recorded package.

BIOS boot, full writable FAT metadata and VFAT long-name sector entries remain
outside FATADD's supported scope. Its SYS rejects sector requests when its
backend cannot initialize; it offers no protection if it was never loaded.

## Existing installations

Run INSTALL.CMD and enter an already installed Windows 95 directory. It also accepts host-directory, payload-directory, guest-directory and DRVCFG path arguments. REMOVE.CMD removes those installed adapters; UNAPPLY.CMD restores installation media instead. WIN.CMD retains the DOSONLY and multitask choices, with INSIGNIA always loaded. ROOT.DOS distinguishes mapped guest paths from host file locations. No separate win95-launch package is required.
