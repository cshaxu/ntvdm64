# Windows 3.x installation on a directory disk

Use the released VDMBOOT.COM and VDMFAT.DLL together. Supply original
MS-DOS 6.22 IO.SYS, MSDOS.SYS and COMMAND.COM. Provide HIMEM.SYS,
FILES=40, BUFFERS=10 and a writable TEMP directory. The
[tests](../../test/integration/vdmboot/README.md) use Microsoft HIMEM
3.07 with /MACHINE:1 and SWITCHES=/W.

1. Run APPLY.CMD on the host with CMake 4.4.1 on PATH. Supply the original
   English 3.0a or 3.1 or Simplified Chinese 3.2 source and a new output.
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
