# Windows 3.0 Setup — manual-test candidate

APPLY.CMD, SETUP.CMD, WIN.CMD and UNAPPLY.CMD take no arguments.
Use their interactive prompts; arguments are rejected before file operations.

This package follows win31-setup's interactive CMD workflow. Run APPLY.CMD
without arguments and enter a copy of the installation-media directory, such
as O:\ewin30. All native helpers and drivers come from assets/release.
Existing PATCH directories are preserved; unapply this package before reapplying.

Run the media copy's PATCH\SETUP.CMD with run16 available on PATH. It uses a
dedicated short-path DOS profile and a minimal child environment to run Setup. Complete Setup, then
enter the actual installation directory. Finalization copies one WIN.CMD,
PIF.EXE, INI.EXE, KRNLEXEC.SYS, SFTCON.SYS, INSIGNIA.386 and MLTITASK.386 into
the installed PATCH and configures SYSTEM.INI with the existing INI utility.
Graphical Setup runs in real mode and uses the shared MOUSE.DRV driver:
APPLY replaces the compressed media MOUSE.DRV and preserves its original
beside it as MOUSE.DRV.BAK. Original Setup installs that driver into
SYSTEM\MOUSE.DRV. WIN.CMD preserves the original mouse.drv setting; no
additional mouse copy is placed in PATCH for either real or protected mode.

Installed PATCH\WIN.CMD asks, in order:

1. DOSONLY: 0 = host commands, 1 = guest DOS.
2. Mode: 0 = 386 Enhanced, 1 = Standard, 2 = Real.

Every default is 0. Enhanced mode automatically loads INSIGNIA.386 and MLTITASK.386. Standard and
Real modes comment both enhanced-driver entries. Each launch regenerates one
WIN.PIF, CONFIG.NT and AUTOEXEC.NT. All modes use the same MOUSE.DRV. Do not reconfigure a running installation.

KRNLEXEC.SYS recognizes the kernel's MZ bootstrap, NE KERNEL module and
stable exports, then requests DOS execution through NTDOS's one-shot flag.
SFTCON.SYS supplies CON markers. Load KRNLEXEC after HIMEM and before SFTCON.
Setup and installed profiles load both drivers. All kernel files and their
compressed media remain unchanged; only MOUSE.DRV is replaced/backed up.
The mouse replacement similarly retains MOUSE.DRV.BAK in the media root.
PATCH contains neither original nor adapted kernel copies.
UNAPPLY restores only MOUSE.DRV.BAK. It does not
migrate or recover older SFT-patched packages. No kernel file hashes or Win31 patch offsets are used, and NT DOS binaries
are not changed. CONFIG.NT uses the original DOS SWITCHES=/W option to suppress
the obsolete WINA20.386 request. MOUSE.DRV is shared with Win1.01, Win2.03, Win3.1 and Win95.

UNAPPLY.CMD takes no arguments and prompts for the media copy. Like the other
Setup packages, it restores the original compressed files from their adjacent
`.BAK` files, removes those backups, then removes the media PATCH directory.
Installed PATCH profiles are independent and are not removed by media unapply.

Historical validation of the previous SFT-patched package: original Setup using the released adaptations completed with exit0,
generated PATCH with exit0, and populated Main/Accessories/Games. All three
modes reached the desktop, delivered mouse menu input and exited normally.
DOSONLY=0 and1 have startup evidence; enhanced mode starts both with and
without the two VxDs. This is basic installation/startup/input acceptance,
not exhaustive DOS-window multitasking or physical/RDP input acceptance.
See [delivery evidence](../../docs/etc/evidence/win30-setup.md).
This package does not hide drives or patch Setup's display detection;
Video Seven VGA 512K is retained.

The delivered scripts use CMD and native helpers only. One mouse source and
release image serves all modes; no duplicate mouse algorithm, INI editor
or scripting-language dependency is introduced.

The KRNLEXEC/SFTCON package is awaiting owner manual Setup acceptance.

The package also copies `DRVCFG.CMD` from
[the shared driver policy](../common/README.md) beside `WIN.CMD`.
That CMD script selects the section/key/occurrence and desired driver value;
`INI.EXE` supplies only generic reading and byte-preserving field edits.
Installed packages are self-contained and do not depend on the repository.
