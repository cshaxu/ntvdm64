# Windows 98 Setup preparation

Run APPLY.CMD and supply the flat Chinese Windows 98 First Edition media copy.
With no arguments it asks for the media directory. As in win95-setup,
SETUP.CMD uses the first run16.exe found through PATH and FORCEDOS.EXE beside it.
Select an SPC486 runtime through PATH for this test. Configure C: in the
runtime's ntvdm64.ini before launching. For the current test, C: maps to
O:/drivec98 and the media is O:/pwin98.

Run the generated PATCH/SETUP.CMD with no arguments and choose C:\WINDOWS.
Press Esc if Setup offers to continue after the SUBST/JOIN notice.
The package uses the Win95 Setup profile (original FORCEDOS, FATADD and /IS).
It inserts the released MOUSE.DRV into MINI.CAB and the BASE5.CAB chain and updates
LAYOUT2.INF in the PRECOPY1.CAB chain. Only changed cabinets receive adjacent .CAB.BAK
backups. Installed-system restart and WIN.CMD are pending.

For a diagnostic retry of SU-0650, `SETUP.CMD --skip-crosslink-check` adds
`/IQ` to the normal `/IS` profile. This tests the separate Setup cross-linked
file check on the directory-backed installation target. To investigate the
disk provider itself, set NTVDM_FAT_LOG to a host log file before starting Setup.

Run UNAPPLY.CMD from the tool package to verify hashes, restore original
cabinets and remove the patch files. The installation target stays in place.
