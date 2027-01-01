Windows 1.01 NTVDM installer patch

1. Run PATCH\SETUP.CMD from CMD. APPLY.CMD has already preserved the media
   root MOUSE.DRV as MOUSE.DRV.BAK and installed assets\release\addon.drivers\MOUSE.DRV at the
   original MOUSE.DRV path. SETUP.CMD creates transient launch settings and
   starts original SETUP.EXE through run16.
2. In original Setup choose the real installation directory. Choose Microsoft
   Mouse (Bus/Serial) and the intended display adapter.
3. When Setup returns, enter that actual installation directory when prompted.
   SETUP.CMD verifies WIN.COM, WIN100.BIN and WIN100.OVL, then creates the
   installed PATCH\WIN.CMD and its PIF/configuration files.
4. Run installed PATCH\WIN.CMD. It resolves run16 from PATH.

Media PATCH contains SETUP.CMD, WIN.CMD, ph16hlpr.cmd, PEHOOK16.EXE,
PIF.EXE, HASH.EXE, INI.EXE and SETVER.EXE. Setup removes its transient
media profiles on normal return, including an original Setup failure.
The installed WIN.PIF, CONFIG.NT and AUTOEXEC.NT live in PATCH only.
PEHOST.PIF and PEHOOK16.EXE stay in the Windows root.

No guest core image is patched directly. Original Setup is responsible for
assembling WIN100.BIN from the root-level replacement MOUSE.DRV.

To restore prepared media, run this tool's UNAPPLY.CMD and enter the same media root. It restores MOUSE.DRV.BAK directly and removes patch helpers while preserving unrelated files.
