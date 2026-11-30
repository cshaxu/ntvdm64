# Windows 2.03 Setup patch

Use a copy of the original installation media in a short DOS directory, for
example `O:\ewin203`. Run these commands from a native CMD prompt:

```bat
APPLY.CMD O:\ewin203
O:\ewin203\PATCH\SETUP.CMD
```

`run16.exe` must be on PATH. In the original Setup select the actual installation
directory (for example `O:\w203`), IBM-compatible computer, IBM VGA display,
and **Microsoft Mouse (Bus or Serial)**. This is especially important with the
Wang OEM media, whose initial display selection is Wang-specific. After Setup
returns, enter the same installation directory. Start Windows with:

```bat
O:\w203\PATCH\WIN.CMD
```

The installed PATCH contains WIN.CMD, WIN203.PIF, CONFIG.NT, AUTOEXEC.NT and
SETVER.EXE. Root WIN.PIF and NT profiles match the Win1.01 package convention.
The TEMP directory is created when needed. No diagnostic TSR is installed.

APPLY takes PIF.EXE, HASH.EXE, SETVER.EXE and MOUSE203.DRV exclusively from this
checkout's `assets/release`. It preserves media MOUSE.DRV as MOUSE.DRV.BAK and
replaces the media driver before original Setup assembles WIN200.BIN/OVL.
It never patches those assembled Windows core files. Reapplying the same
release is safe. UNAPPLY.CMD restores the media driver; it does not uninstall
Windows or change an already assembled installation. Unrelated PATCH files
are preserved. Re-run original Setup when changing the installed mouse driver.

Setup receives a private minimal environment and short PATH, without changing
the invoking shell's environment. The DOS AUTOEXEC also sets a short PATH.
The original SETVER utility configures only WIN200.BIN to report DOS 3.20;
this selects Windows 2.03's existing DOS-version path. System-wide DOS settings,
other setup packages, host images and winnt.zip are unchanged.

For an automated caller, set WIN203_UNATTENDED=1 to omit the final pause and
supply SETUP.CMD with the installation directory as its first argument. Original
Setup remains interactive; that argument must match the directory selected in
Setup. RUN16 may contain an absolute launcher path for an isolated runtime.

See [verification](../../docs/etc/evidence/win203-setup.md) for exact media,
mouse contract, tested behavior and remaining manual acceptance scope.
