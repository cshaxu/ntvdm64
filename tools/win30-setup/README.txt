Windows 3.0 Setup - manual-test candidate

Run APPLY.CMD without arguments; enter your media copy, e.g. O:\ewin30.
Run that copy's PATCH\SETUP.CMD, finish Setup, then enter the installed path.
Run the installed PATCH\WIN.CMD. Defaults are all 0:
DOSONLY 0=host / 1=guest; mode 0=386 / 1=standard / 2=real;
enhanced-mode NTVDM64.386 0=enabled / 1=disabled.

The native patch30 helper adapts the SFT probes in recognized KERNEL.EXE,
KRNL286.EXE, KRNL386.EXE and WIN386.EXE. KERNEL and KRNL386 receive a one-byte
DOS startup classification adjustment. NT DOS binaries are unchanged.
MOUSE30 serves Win3.0/3.1/95 protected mode; real mode and graphical Setup use MOUSE101.
The original media mouse is preserved in place as MOUSE.DRV.BAK. See README.md for
verification scope. UNAPPLY.CMD prompts for the media copy, restores all
four original kernels and mouse driver and removes this package's files.
