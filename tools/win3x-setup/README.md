# Windows 3.x installation on a directory disk

Use the released VDMBOOT.COM and VDMFAT.DLL together. Supply original
MS-DOS 6.22 IO.SYS, MSDOS.SYS and COMMAND.COM. Provide HIMEM.SYS,
FILES=40, BUFFERS=10 and a writable TEMP directory. The
[tests](../../test/integration/vdmboot/README.md) use Microsoft HIMEM
3.07 with /MACHINE:1 and SWITCHES=/W.

1. Run APPLY.CMD on the host from tools/win3x-setup. Supply the original
   English 3.0a or 3.1 or Simplified Chinese 3.2 flat source directory and a new output directory.
   Place the prepared media under KIT on the directory disk. UNAPPLY.CMD
   restores a prepared source into a fresh directory.
2. Start VDMBOOT.COM with the directory disk path in an exclusive worker
   via START or PIF. In DOS run C:, CD \KIT and SETUP.
3. Install to a fresh C:\WINDOWS, replacing any earlier installation
   suggestion. Use the detected Video Seven and PS/2 mouse.
4. For 3.1 and 3.2 choose Custom Setup. In Virtual Memory choose Change
   and select Temporary. Leave paging enabled. Remounting a directory
   disk can change the physical sectors required by permanent swap.
5. Return to DOS, shut down normally and remove KIT. Boot again and run
   WIN /S or WIN /3 in C:\WINDOWS. Windows 3.0a also supports WIN /R.

Original SETUP installs the mouse and both enhanced drivers. No kernel
patch, SFTCON.SYS or KRNLEXEC.SYS is needed. This procedure does not
replace the early Windows NTDOS kits.

## Media changes

Run both commands without arguments from this checkout. Use unquoted
paths at the prompts. Both leave the input intact. UNAPPLY takes the
prepared folder and a new destination. Neither command requires CMake.
Keep the adjacent .BAK files and PATCH/UNDO.TXT for restoration.

APPLY uses INI.EXE, HASH.EXE, SZDD.EXE and the released drivers under
assets/release, plus the Windows expand and fc utilities. It updates the
mouse payload, SETUP.INF and the SYSTEM.INI template in their original
media formats. INSIGNIA.386 and MLTITASK.386 sit beside SETUP.EXE.
Setup copies them into SYSTEM and registers them under [386Enh].
There is no host launcher or second patch to run after installation.
