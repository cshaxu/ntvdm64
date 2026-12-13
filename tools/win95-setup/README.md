# Windows 95 and Windows 98 Setup

## User workflow

1. Copy the supplied flat Windows 95 or Windows 98 installation media into an isolated
   directory. Like win101/203/30/31-setup, this package uses host paths directly;
   host file operations and the explicitly supplied guest Windows path remain separate. FATCMP95 still
   uses the runtime filesystem provider without its own INI.
2. Run `APPLY.CMD` and enter the media-copy directory.
   Payloads always come from assets/release.
   Media preparation uses CMD and the released CAB and INI tools; neither
   Node.js nor CMake is required.
3. Run the media's `PATCH\SETUP.CMD` without arguments. It finds the media in
   its parent directory and always skips ScanDisk with `/IS`.
   Complete original Setup's first stage. After Setup returns, enter the Windows
   installation directory as a host path, then enter its path as seen by guest DOS.
   SETUP.CMD validates it and deploys PATCH inside that directory; do not enter
   a guest drive path at the host-path prompt or the PATCH subdirectory itself.
4. Run the installed Windows directory's `PATCH\WIN.CMD` for the second stage
   and later ordinary launches. There is no FINISH.CMD step.

Setup always supplies `/IS`, at the owner's request, to skip ScanDisk.
Installed WIN.CMD requests 48 MiB of XMS for all three systems.
COMPAT95.SYS reads the installed VMM32.VXD version before WININIT and
uses Windows' startup notification for later console agents. The DOS
versions are 7.00 for Windows 4.00, 7.10 for 4.10 and 8.00 for 4.90. This lets IE4's
first-login console helper start without adding a version-selection prompt or
skipping Active Setup. The scripts consume the current assets/release driver;
no separate Win98 driver or bundled payload directory is needed.

## Cabinet preparation

The preparation script scans every CAB file in the media directory read-only.
It follows cabinet links and finds all instances of MOUSE.DRV and COMMAND.COM.
MOUSE.DRV is consumed only for cabinet replacement; it is not copied into
either the media PATCH or the installed Windows PATCH. The original XP
COMMAND.COM comes from assets/winnt.zip. The script updates
each matching SourceDisksFiles occurrence with the actual output cabinet
number, replacement size and cleared obsolete checksum.

CAB.EXE preserves existing compressed streams and continuation links. It uses
an independent compressed folder for replacement bytes. If a cabinet has a
single folder continuing in both directions, the member record is removed
there and the replacement is placed at the next available folder boundary
in the same chain. The catalog follows that placement.

After payload and layout changes, PREPARE-CABS looks for packed PREDRV.INF.
If present, active [Setup.CABS.CRC] records must agree with the source CABs.
Each decimal value is the low 16 bits of the CRC32 of the whole cabinet.
Only changed values are edited. The enclosing chain is regenerated with
all its prior layout edits and the resulting set is checked again before
any backup or replacement. Missing tables require no edit. Inconsistent
inputs and circular changes stop staging.

Use a writable copy of the installation media. APPLY refuses an existing
PATCH or a conflicting backup. It prepares complete replacements and both
SHA-256 lists in a fresh CABWORK directory on the media volume. It publishes
PATCH before renaming any original CAB to its adjacent .BAK name. No root
SETUP.CMD wrapper is created. Only changed CABs are backed up.

For a failed replacement APPLY calls UNAPPLY. After an interruption, run
UNAPPLY against the media directory before retrying APPLY. It checks the
paired lists and every current, staged and backup cabinet before restoring
any. A verified original needs no action. A missing or adapted cabinet needs
its verified backup. Each restoration moves one backup back to its original
name. An interrupted restore can therefore resume. Unknown bytes or missing
originals stop recovery. Preserve the remaining kit for inspection.

If interrupted before PATCH appears, no CAB has been replaced. An abandoned
CABWORK scratch directory may need inspection. Unrelated files in PATCH and
TEMP are preserved. Move those files aside yourself before reapplying to a
clean copy. Never patch the original external source.

## Installation handoff

SETUP.CMD owns both installation launch and installed-Windows configuration;
there is no separate INSTALL.CMD or DATA directory. Required tools, drivers,
WIN.CMD (the installed-launcher template), DRVCFG.CMD and recovery metadata
remain alongside it. UNAPPLY.CMD is the media recovery entry, not an installation
step. Generated CONFIG/AUTOEXEC/PIF files and logs live in the existing TEMP
directory. SETUP loads FATCMP95 and launches original FORCEDOS with `run16 --wait`.
APPLY.CMD, SETUP.CMD, WIN.CMD and UNAPPLY.CMD take no arguments.
Unsupported arguments are rejected before file operations. Tests supply
interactive input and an owned fake launcher; there is no preparation-only mode.

After the launcher returns, SETUP.CMD asks for the installed Windows directory
on the host, then explicitly asks for its guest DOS path. The launcher code remains diagnostic:
original Setup may disconnect it during restart. The explicit target must
contain WININIT.EXE, WININIT.INI, WIN.COM and SYSTEM.INI before deployment.
An empty or incomplete target is rejected. The same configuration routine
writes PATCH there, including the FATCMP95 pair. No host-volume log scan,
mapping-table duplication, InstallDir inference or Run16 query is used.
The user supplies the guest path; no registry reader or WINPATH tool is used.
For example, host O:\drivec98\WINDOWS may be guest C:\WINDOWS.
An empty, relative or space-containing guest path is rejected before deployment;
the host path is never substituted.
Before the first boot, SETUP.CMD changes the active [386Enh] mouse value
from *vmouse, msmouse.vxd to *vmd only with [boot] mouse.drv=mouse.drv.
Missing, commented, ambiguous and custom bindings are left alone. The CAB replacement
therefore stays at SYSTEM\MOUSE.DRV with mouse.drv=mouse.drv; no second mouse
copy or redirection is installed in PATCH.

During that same handoff, SETUP.CMD leaves an existing INF\MSDISP.INF
untouched, including native Video Seven installations. When the detector
needs that filename but the installed files supply only INF\MILLDISP.INF,
the script checks the display class, standard VGA model, registration section
and SYSTEM\VGA.DRV. If the Video Seven ID is absent it creates a separate
MSDISP.INF with a *PNP0901 entry using the installed VGA section. This
provides standard VGA mode without installing VIDEO7.VXD or changing
MILLDISP.INF. WIN.CMD does not regenerate the file.

Installed WIN.CMD runs original WININIT.EXE when WININIT.INI exists, then starts
WIN.COM. It does not need a setup-specific option. COMPAT95 supplies the
bounded DOS-version compatibility; SETVER and INIT95 are not required.

## Delivery and evidence

Run APPLY.CMD directly from tools/win95-setup; no ZIP or separate package-copy
entrypoint is provided. It consumes the built payloads in assets/release.
tools/build-addon.cmd cab builds the generic utility. The original
assets/release/COMMAND.COM must match WINNT/SYSTEM32/COMMAND.COM in
assets/winnt.zip; acceptance verifies this byte identity.
The installation source must remain accessible to the selected runtime.
The installed Windows path must be accessible under the guest path entered
by the user; changing drive mappings does not relocate an installed system.

Tests separately cover generic Cabinet files, every repacked media member,
application/recovery, launcher profiles, script-only completion fixtures, and
actual isolated guest installation. A script fixture does not establish that
Setup completes, and a file-copy log does not establish second-stage desktop
entry. Final guest qualification must exercise source SETUP.CMD and target
WIN.CMD with the same recorded package.

BIOS boot, full writable FAT metadata and VFAT long-name sector entries remain
outside FATCMP95's supported scope. Its SYS rejects sector requests when its
backend cannot initialize; it offers no protection if it was never loaded.

## Existing installations

Run the installed Windows directory's PATCH\WIN.CMD without arguments.
It asks for DOSONLY and loads the prepared drivers. ROOT.DOS records the
user-supplied guest installation path. SETUP.CMD only prepares this PATCH
after the original first-stage installer returns; it has no standalone
installation mode. UNAPPLY.CMD prompts for installation media and restores
its cabinets; it does not remove an installed Windows PATCH.

## Long filenames

The package carries COMPAT95.SYS, LFNCMP95.386 and LFNCMP95.DLL together.
APPLY places them in the media PATCH; SETUP's installed-directory step copies the trio and registers LFNCMP95.386 in [386Enh].
Reapplying leaves one registration, before the other package VxDs, preserving the qualified S17 loading order. Both DOSONLY settings retain
LFN support. WIN.CMD prepends the installed host PATCH to its child PATH so
the existing VDD loader can find LFNCMP95.DLL, even without FATCMP95. It rejects
missing members before changing the launch profile. No additional user choice,
configuration file or Run16 option is introduced.

There is no installed-Windows patch removal entrypoint. UNAPPLY restores
installation media only, including the originally replaced cabinets.
Original Windows core binaries are not replaced by these LFN adapters.
No LFN files are inserted into the original cabinets, O:/WINNT or winnt.zip.

The installed PATCH includes TMRCMP98.386 and TMRCMP98.DLL for both Win95 and
Win98. WIN.CMD enables the VTD high-resolution clock adapter; its DLL stays in
PATCH and uses the existing VDD loader. Host PIT/IRQ0 scheduling is unchanged.

## Installed NLS initialization

WIN.CMD reads its parent installation's SYSTEM.CB `[intl] SystemLocale` and
`OEMCP` with INI.EXE. LOCALE.EXE resolves that explicit locale's default country,
without host user overrides. Missing/ambiguous/malformed configuration stops
preparation; SYSTEM.DAT and a guessed Chinese default are not fallbacks.
The numeric configuration is applied after the unchanged XP host-derived DOS
startup: AUTOEXEC loads the runtime's original NLSFUNC.EXE and COUNTRY.SYS.
The PIF launches NLSSET.COM, which verifies the original DOS APIs before
executing pending original WININIT.EXE and then WIN.COM from the explicitly
selected installed working directory. Failures cannot fall
through to Windows. The original system codepage is retained; only the active
country/codepage is selected. No authored NLS table or resident driver is added.

LOCALE.EXE and NLSSET.COM come from assets/release through APPLY/SETUP; original
NLSFUNC/COUNTRY stay in the selected runtime. The first-stage Setup profile is
unchanged. Both Win95 and Win98 installed profiles use this same mechanism.

## Original boot artwork

APPLY checks loose files and cabinet members across the media. It first
tries to decode a DS-compressed bitmap from WINBOOT.SYS. Only when no
supported embedded image is available does it look for a complete SULOGO.SYS
bitmap (including Windows Me). Valid copies at the chosen priority must
agree. Ambiguous decodes, conflicting images and I/O failures stop staging.

If neither source supplies a usable image, preparation continues without
creating LOGO.SYS. Otherwise APPLY stages the original bytes in PATCH and
SETUP copies them to the installed Windows/PATCH directory. WIN enables
COMPAT95 display and handoff with /LOGO only when that file exists.
The driver uses the same 320x400 indexed BMP contract for all three media,
including the two trailing padding bytes on the Windows 98 sample.
No artwork is shipped in assets/release and installed IO.SYS is untouched.
UNAPPLY removes generated media artwork with the other owned payloads.
