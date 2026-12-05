# Windows 95 setup preparation

The CAB.EXE workflow completed original first-stage copying, user-selected target
PATCH deployment, second-stage Explorer entry and ordinary relaunch using the
supplied Chinese upgrade media in isolated directories. This version requires
the S9 runtime filesystem exports.
FATADD has no separate configuration or persistent private boot-state files.
Acceptance is indexed under docs/etc/evidence/t490-s9 in the repo.

## User workflow

1. Copy the supplied flat Windows 95 installation media into an isolated
   directory. Like win101/203/30/31-setup, this package uses host paths directly;
   its installation scripts do not translate mapped drive paths. FATADD still
   uses the runtime filesystem provider without its own INI.
2. Run `APPLY.CMD media-copy payload-directory`. Omitted arguments
   prompt for the media and use assets/release for the payload.
3. Run the media's `PATCH\SETUP.CMD` without arguments. It finds the media in
   its parent directory and skips ScanDisk. `--skip-scandisk` remains accepted
   for existing callers but is no longer necessary.
   Complete original Setup's first stage. After Setup returns, enter the Windows
   installation directory as a host path, for example O:\drived\WINDOWS.
   SETUP.CMD validates it and deploys PATCH inside that directory; do not enter
   the guest D:\WINDOWS path or the PATCH subdirectory itself.
4. Run the installed Windows directory's `PATCH\WIN.CMD` for the second stage
   and later ordinary launches. There is no FINISH.CMD step.

Setup always supplies `/IS`, at the owner's request, to skip ScanDisk.
SMC is not suppressed. The existing qualified media is a Chinese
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

SETUP.CMD owns both installation launch and installed-Windows configuration;
there is no separate INSTALL.CMD or DATA directory. Required tools, drivers,
WIN.CMD (the installed-launcher template), DRVCFG.CMD and recovery metadata
remain alongside it. UNAPPLY.CMD is the media recovery entry, not an installation
step. Generated CONFIG/AUTOEXEC/PIF files and logs live in the existing TEMP
directory. SETUP loads FATADD and launches original FORCEDOS with `run16 --wait`.
The optional `--prepare-only` generates the profile without execution.

After the launcher returns, SETUP.CMD asks for the installed Windows directory
on the host, just like win31-setup. The launcher code remains diagnostic:
original Setup may disconnect it during restart. The explicit target must
contain WININIT.EXE, WININIT.INI, WIN.COM and SYSTEM.INI before deployment.
An empty or incomplete target is rejected. The same configuration routine
writes PATCH there, including the FATADD pair. No host-volume log scan,
guest drive translation, InstallDir inference or Run16 query is used.
Installed WIN.CMD runs original WININIT.EXE when WININIT.INI exists, then starts
WIN.COM. It does not need a setup-specific option. COMPAT95 supplies the
bounded DOS-version compatibility; SETVER and INIT95 are not required.

## Packaging and evidence

`tools/build-addon.cmd cab` builds the generic utility. `PACKAGE.CMD new-output
built-payload` copies the explicitly selected tools, scripts and drivers and
records their hashes. It includes no Windows installation media or host runtime.
The installation paths must be visible unchanged to the selected runtime.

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

Use `SETUP.CMD --install` and enter an already installed Windows 95 directory.
Automation may supply `--install host-directory payload-directory drvcfg-path`.
This calls the same integrated configuration routine used after installation.
REMOVE.CMD removes those installed adapters; UNAPPLY.CMD restores installation
media instead. WIN.CMD retains the DOSONLY and multitask choices, with INSIGNIA
always loaded. ROOT.DOS records the direct installation path for WIN.CMD.
No separate win95-launch package is required.
