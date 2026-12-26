# Windows 9x installation media

Use APPLY.CMD from this directory on the host. Enter an original media
folder and a new destination outside it. Use unquoted paths.
The candidate profiles are Chinese Windows 95 RTM, 98 (4.10.1998) and Me.
The scripts use the released CAB, INI and HASH tools and xcopy.
No CMake, Windows launcher or DOS version selection is involved.

Place the prepared folder on a directory disk that already boots the
DOS of your choice, for example as KIT. Keep your original files separate.
Use an exclusive console to start VDMBOOT, then run these commands in DOS.

~~~dos
C:
CD \KIT
SETUP.EXE
~~~

Keep KIT on the disk through every restart. Original Setup owns the boot
files, including IO.SYS, MSDOS.SYS and COMMAND.COM. The patch never
stages these files or writes to the root of the DOS disk.
When VDMBOOT returns for a reboot, launch it again on the same directory.

APPLY replaces the mini and installed mouse drivers and updates the Setup
file list and device registrations. INSIGNIA.386, MLTITASK.386 and W9XLFN.386 sit
beside SETUP.EXE. Keep the adjacent CAB backups and PATCH/UNDO.TXT.
UNAPPLY reads the prepared folder and restores media to a new destination.
It cannot undo a Windows installation.

These are candidate kits. Successful media preparation alone does not
establish desktop or restart support.
