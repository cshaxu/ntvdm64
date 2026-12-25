# Windows 1.01 and 2.03

Run APPLY.CMD on the host. Enter the folder of a writable flat copy of
the English installation media without quotes. Keep the original separate.
The scripts use MOUSE.DRV, PEHOOK16.EXE and INI.EXE from assets/release.

Both versions get MOUSE.DRV.BAK beside the replacement and PEHOOK16.EXE
beside SETUP.EXE. Windows 1.01 starts it via run= and 2.03 via load=.
The 2.03 installer copies the program via the [apps] list in SETUP.INF.

To undo preparation, run UNAPPLY.CMD on the media copy. It clears the
startup entry, removes the added application and its 2.03 list entry,
and restores MOUSE.DRV. Use only before installation, never on a live system.

## Install from DOS

Put the prepared folder under the MS-DOS 3.30 root. Use the
[boot pair](../../src/addon/vdmboot/README.md) in a dedicated console.

    start "" /wait run16 VDMBOOT.COM "<DOS root>"

**1.01** Place the complete folder at \WINDOWS and keep it there.
Assemble in place. An empty destination would lack applications.

    CD \WINDOWS
    SETUP /Q C:\WINDOWS SYSTEM.DRV KEYBUS.DRV MOUSE.DRV EGAHIRES.DRV SOUND.DRV COMM.DRV HIFONTS.FON
    WIN

**2.03** Place the folder at \KIT. Run CD \KIT then SETUP. Select hard
disk (H), \WINDOWS, IBM compatible VGA and Microsoft Mouse (Bus or Serial).
After Setup, run WIN from \WINDOWS. The kit can then be removed.
