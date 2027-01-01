# Windows 95, 98 and Me Setup with VDMBOOT

Use a writable **copy** of flat installation media. The current profiles
cover Chinese Windows 95 RTM, Windows 98 4.10.1998 and Me 4.90.3000.
The [T521 record](../../docs/etc/evidence/t521-s2.md) distinguishes media
and handoff tests from installation on a live guest.

## Prepare a copy

Run APPLY.CMD in this folder on the host. Enter one unquoted path to the
media copy. Keep its PATCH directory and the adjacent .BAK files.
Move the whole prepared folder onto your bootable DOS directory disk.
For example, your host might have the following layout.

~~~text
D:\BOOT\VDMBOOT.COM
D:\BOOT\VDMFAT.DLL
D:\DISK\IO.SYS
D:\DISK\MSDOS.SYS
D:\DISK\COMMAND.COM
D:\DISK\KIT\SETUP.EXE
D:\DISK\KIT\PATCH\SETUP.CMD
~~~

Follow the [directory disk requirements](../../src/addon/vdmboot/README.md).
Use a dedicated writable disk with a short local path and no other writers.
Keep the host boot folder outside it. Choose your own starting DOS.
Use the SPC486 worker for Me.

## Install and resume

1. In a host command prompt with RUN16 on PATH, start an exclusive worker.

   ~~~bat
   cd /d D:\BOOT
   start "" /wait run16.exe VDMBOOT.COM D:\DISK
   ~~~

2. In DOS, run original Setup. Choose the Windows directory in Setup.

   ~~~dos
   C:
   CD \KIT
   SETUP.EXE /IS
   ~~~

3. At the **first restart**, wait for VDMBOOT to finish synchronizing and
   exit. In the host prompt, still in D:\BOOT, run the following command.

   ~~~bat
   D:\DISK\KIT\PATCH\SETUP.CMD
   ~~~

   Enter D:\DISK for the host directory backing C, then C:\WINDOWS
   or the actual guest Windows directory. Supply the disk root at the
   first prompt, not the host Windows directory. The script configures
   the copied Windows installation. It does not start Setup.

4. Repeat the START command from step 1 on the same disk after this
   and subsequent restarts. Keep KIT available until Setup finishes.
   Use the same command for later boots. There is no WIN.CMD.

## What changes

PREPARE-CABS uses the released CAB, INI and HASH tools. It follows linked
cabinets and replaces MOUSE.DRV in both mini Setup and the installed
system. It reconciles disk numbers, lengths, obsolete checksums and
PREDRV.INF cabinet CRC entries. On 95 it retains the /D:F startup option
and omits the IDE driver copy on the directory disk. Setup owns IO.SYS,
MSDOS.SYS and COMMAND.COM. The kit supplies no replacement DOS files.

The handoff places W9XTIMER.386, W9XLFN.386, INSIGNIA.386 and MLTITASK.386
in the guest Windows SYSTEM directory and registers them in SYSTEM.INI.
It adapts the standard mouse binding, supplying VMD.VXD when the source
lacks that provider. W9XLFN.DLL and W9XTIMER.DLL go beside VDMBOOT.COM
on the host. Keep that pair with the boot runtime.

## Restore the media

With the guest stopped, run UNAPPLY.CMD and enter the prepared media
path. It checks the CAB backups and current files before restoring them.
If interrupted, keep the remaining backups and PATCH metadata for retry.
It leaves unrelated PATCH files alone. It does not undo the installation
or remove DLLs from the boot directory.
