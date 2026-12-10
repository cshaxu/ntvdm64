# Windows 95 and Windows 98 Setup

## User workflow

1. Copy the supplied flat Windows 95 or Windows 98 installation media into an isolated
   directory. Like win101/203/30/31-setup, this package uses host paths directly;
   its installation scripts do not translate mapped drive paths. FATADD still
   uses the runtime filesystem provider without its own INI.
2. Run `APPLY.CMD media-copy payload-directory`. Omitted arguments
   prompt for the media and use assets/release for the payload.
   Media preparation requires Node.js to coordinate the released CAB and INI tools.
3. Run the media's `PATCH\SETUP.CMD` without arguments. It finds the media in
   its parent directory and skips ScanDisk. `--skip-scandisk` remains accepted
   for existing callers but is no longer necessary.
   Complete original Setup's first stage. After Setup returns, enter the Windows
   installation directory as a host path.
   SETUP.CMD validates it and deploys PATCH inside that directory; do not enter
   a guest drive path or the PATCH subdirectory itself.
4. Run the installed Windows directory's `PATCH\WIN.CMD` for the second stage
   and later ordinary launches. There is no FINISH.CMD step.

Setup always supplies `/IS`, at the owner's request, to skip ScanDisk.
## Cabinet preparation

The preparation script scans every CAB file in the media directory read-only.
It follows cabinet links and finds all instances of MOUSE.DRV and COMMAND.COM.
The original XP COMMAND.COM comes from assets/winnt.zip. The script updates
each matching SourceDisksFiles occurrence with the actual output cabinet
number, replacement size and cleared obsolete checksum.

CAB.EXE preserves existing compressed streams and continuation links. It uses
an independent compressed folder for replacement bytes. If a cabinet has a
single folder continuing in both directions, the member record is removed
there and the replacement is placed at the next available folder boundary
in the same chain. The catalog follows that placement.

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

## Delivery and evidence

Run APPLY.CMD directly from tools/win95-setup; no ZIP or separate package-copy
entrypoint is provided. It consumes the built payloads in assets/release.
tools/build-addon.cmd cab builds the generic utility. The original
assets/release/COMMAND.COM must match WINNT/SYSTEM32/COMMAND.COM in
assets/winnt.zip; acceptance verifies this byte identity.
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

Use `SETUP.CMD --install` and enter an already installed Windows directory.
Automation may supply `--install host-directory payload-directory drvcfg-path`.
This calls the same integrated configuration routine used after installation.
UNAPPLY.CMD restores installation
media instead. WIN.CMD asks for DOSONLY and automatically loads INSIGNIA.386 and MLTITASK.386. ROOT.DOS records the direct installation path for WIN.CMD.
No separate win95-launch package is required.

## Long filenames

The package carries COMPAT95.SYS, LFNCMP95.386 and LFNCMP95.DLL together.
APPLY places them in the media PATCH; SETUP's installed-directory step (also
used by --install) copies the trio and registers LFNCMP95.386 in [386Enh].
Reapplying leaves one registration, before the other package VxDs, preserving the qualified S17 loading order. Both DOSONLY settings retain
LFN support. WIN.CMD prepends the installed host PATCH to its child PATH so
the existing VDD loader can find LFNCMP95.DLL, even without FATADD. It rejects
missing members before changing the launch profile. No additional user choice,
configuration file or Run16 option is introduced.

There is no installed-Windows patch removal entrypoint. UNAPPLY restores
installation media only, including the originally replaced cabinets.
Original Windows core binaries are not replaced by these LFN adapters.
No LFN files are inserted into the original cabinets, O:/WINNT or winnt.zip.

The installed PATCH includes TMRCMP98.386 and TMRCMP98.DLL for both Win95 and
Win98. WIN.CMD enables the VTD high-resolution clock adapter; its DLL stays in
PATCH and uses the existing VDD loader. Host PIT/IRQ0 scheduling is unchanged.
