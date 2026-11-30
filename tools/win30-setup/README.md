# Windows 3.0 Setup — manual-test candidate

This package follows win31-setup's interactive CMD workflow. Run APPLY.CMD
without arguments and enter a copy of the installation-media directory, such
as O:\ewin30. All native helpers and drivers come from assets/release.
Existing PATCH directories are preserved; unapply this package before reapplying.

Run the media copy's PATCH\SETUP.CMD with run16 available on PATH. It uses a
dedicated short-path DOS profile and a minimal child environment to run Setup. Complete Setup, then
enter the actual installation directory. Finalization copies one WIN.CMD,
PIF.EXE, INI.EXE, MOUSE30.DRV, MOUSE203.DRV, INSIGNIA.386 and NTVDM64.386 into
the installed PATCH and configures SYSTEM.INI with the existing INI utility.
Graphical Setup runs in real mode and uses the shared MOUSE203 driver:
APPLY replaces the compressed media MOUSE.DRV and preserves its original
beside it as MOUSE.DRV.BAK. The installed launcher still selects MOUSE30
for protected modes and MOUSE203 for real mode.

Installed PATCH\WIN.CMD asks, in order:

1. DOSONLY: 0 = host commands, 1 = guest DOS.
2. Mode: 0 = 386 Enhanced, 1 = Standard, 2 = Real.
3. Enhanced only: NTVDM64.386, 0 = enabled, 1 = disabled.

Every default is 0. Enhanced mode always enables INSIGNIA.386. Standard and
Real modes comment both enhanced-driver entries. Each launch regenerates one
WIN.PIF, CONFIG.NT and AUTOEXEC.NT. Mouse selection is MOUSE30.DRV for protected
modes and MOUSE203.DRV for Real mode. MOUSE203 reuses the mouse101 implementation
with its Windows 2.x module container. Do not reconfigure a running installation.

The native patch30 addon adapts recognized Win30 kernels offline:
five bytes in each KERNEL/KRNL286/KRNL386 and ten in WIN386 supply the NTDOS
33-byte SFT stride instead of inferring the stride
by searching for CON names absent from NTDOS SFT records. DOS version 5 alone
does not imply an MS-DOS 5 SFT layout. The original traversal remains intact.
KERNEL and KRNL386 also hide their external NE pointer (one byte each), as
in patch31, so DOSONLY=0 does not submit the guest kernel to a separate host
WOW session. Their DOS startup stubs still locate the unchanged aligned NE
header themselves. KRNL286 does not require this adjustment.
APPLY expands, checks, patches and recompresses these four media-copy kernels;
it renames each original compressed file in place with a `.BAK` suffix:
KERNEL.EXE.BAK, KRNL286.EXE.BAK, KRNL386.EXE.BAK and WIN386.EXE.BAK.
The mouse replacement similarly retains MOUSE.DRV.BAK in the media root.
PATCH contains neither original nor adapted kernel copies.
Unknown kernels are rejected. No Win31 offsets are reused, and NT DOS binaries
are not changed. CONFIG.NT uses the original DOS SWITCHES=/W option to suppress
the obsolete WINA20.386 request. MOUSE30 shares the MOUSE31 implementation;
only its NE header position and minimum Windows version differ. MOUSE31's
emitted binary remains unchanged.

UNAPPLY.CMD takes no arguments and prompts for the media copy. Like the other
Setup packages, it restores the original compressed files from their adjacent
`.BAK` files, removes those backups, then removes the media PATCH directory.
Installed PATCH profiles are independent and are not removed by media unapply.

Validation: original Setup using the released adaptations completed with exit0,
generated PATCH with exit0, and populated Main/Accessories/Games. All three
modes reached the desktop, delivered mouse menu input and exited normally.
DOSONLY=0 and1 have startup evidence; enhanced mode starts both with and
without the two VxDs. This is basic installation/startup/input acceptance,
not exhaustive DOS-window multitasking or physical/RDP input acceptance.
See [delivery evidence](../../docs/etc/evidence/win30-setup.md).
This package does not hide drives or patch Setup's display detection;
Video Seven VGA 512K is retained.

The delivered scripts use CMD and native helpers only. The MOUSE30 container
reuses MOUSE31's implementation; no duplicate mouse algorithm, INI editor or
scripting-language dependency is introduced.
