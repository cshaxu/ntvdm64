# Windows 3.x installation on a directory disk

Use the released VDMBOOT.COM and VDMFAT.DLL together. Supply original
MS-DOS 6.22 IO.SYS, MSDOS.SYS and COMMAND.COM. Provide HIMEM.SYS,
FILES=40, BUFFERS=10 and a writable TEMP directory. The
[tests](../../test/integration/vdmboot/README.md) use Microsoft HIMEM
3.07 with /MACHINE:1 and SWITCHES=/W.

1. Extract English 3.0a, English 3.1 or Simplified Chinese 3.2 to a writable
   KIT directory on the directory disk. Keep the original archive separate.
   Run APPLY.CMD from tools/win3x-setup on the host and enter the path to
   the folder containing SETUP.EXE. It patches that folder in place.
2. Start VDMBOOT.COM with the directory disk path in an exclusive worker
   via START or PIF. In DOS run C:, CD \KIT and SETUP.
3. Install to a fresh C:\WINDOWS, replacing any earlier installation
   suggestion. Use the detected Video Seven and PS/2 mouse.
4. For 3.1 and 3.2 choose Custom Setup. In Virtual Memory choose Change
   and select Temporary. Leave paging enabled. Remounting a directory
   disk can change the physical sectors required by permanent swap.
5. Return to DOS and shut down normally. To restore the media, run
   UNAPPLY.CMD on the host and enter the current KIT path. Move KIT off
   the directory disk if desired. Boot again and run
   WIN /S or WIN /3 in C:\WINDOWS. Windows 3.0a also supports WIN /R.

Original SETUP installs the mouse and both enhanced drivers. No kernel
patch, SFTCON.SYS or KRNLEXEC.SYS is needed. This procedure does not
replace the early Windows NTDOS kits.

## Media changes

Run both commands without arguments from this checkout. Use unquoted
paths. Each command asks for just one folder. No CMake is needed.
APPLY keeps three adjacent .BAK originals and a PATCH/UNDO.TXT receipt.
Existing backups, drivers or PATCH block application. Keep the patched
files and backups together. UNAPPLY checks them before restoring the
originals and removing the two added drivers and receipt. Unrelated
files inside PATCH stay in place.

APPLY uses INI.EXE, HASH.EXE, SZDD.EXE and the released drivers under
assets/release, plus the Windows expand and fc utilities. It updates the
mouse payload, SETUP.INF and the SYSTEM.INI template in their original
media formats. INSIGNIA.386 and MLTITASK.386 sit beside SETUP.EXE.
Setup copies them into SYSTEM and registers them under [386Enh].
There is no host launcher or second patch to run after installation.
