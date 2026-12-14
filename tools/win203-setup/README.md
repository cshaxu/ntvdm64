# Windows 2.03 Setup patch

APPLY.CMD, SETUP.CMD, WIN.CMD and UNAPPLY.CMD take no arguments.
Use their interactive prompts; arguments are rejected before file operations.

Use a copy of the original installation media in a short DOS directory, for
example `O:\ewin203`. Run these commands from a native CMD prompt:

```bat
APPLY.CMD
O:\ewin203\PATCH\SETUP.CMD
```

APPLY.CMD, UNAPPLY.CMD and SETUP.CMD take no command-line arguments, matching
win101-setup and win31-setup. Run APPLY.CMD and enter `O:\ewin203` at its
directory prompt, then run the prepared PATCH\SETUP.CMD. To restore the media,
run UNAPPLY.CMD and enter the directory at its prompt.

`run16.exe` must be on PATH. In the original Setup select the actual installation
directory (for example `O:\w203`), IBM-compatible computer, IBM VGA display,
and **Microsoft Mouse (Bus or Serial)**. This is especially important with the
Wang OEM media, whose initial display selection is Wang-specific. After Setup
returns, enter the same installation directory. Start Windows with:

```bat
O:\w203\PATCH\WIN.CMD
```

After Setup, the real-mode Windows startup list loads one Win16 addon,
`pehook16.exe`. It forwards recognized PE launches to the host when DOSONLY
is 0. Setup leaves EXE associations alone and preserves other startup entries.
The shared helper tools/common/ph16hlpr.cmd generates PEHOST.PIF with CloseOnExit, pointing to the original
COMMAND.COM next to the selected run16.exe. The installed WIN.CMD refreshes
that PIF from the runtime it actually starts. No copy of COMMAND.COM is
installed in the guest Windows directory.

Use `PATCH\WIN.CMD` to start Windows. Setup writes `WIN.PIF`, `CONFIG.NT`
and `AUTOEXEC.NT` only inside the installed `PATCH`. The launcher refreshes
those files for the selected DOSONLY option. The root keeps `PEHOOK16.EXE`
and `PEHOST.PIF` for host program launches. If original Setup copied the
temporary media CONFIG.NT, AUTOEXEC.NT or SETUP.PIF into the installed root,
the helper removes only byte-identical copies. Other root profiles are left alone.
The TEMP directory is created when needed. No diagnostic TSR is installed.

APPLY takes PIF.EXE, HASH.EXE, SETVER.EXE, INI.EXE, pehook16.exe and MOUSE.DRV
from this
checkout's `assets/release` and copies the shared profile helper. It preserves media MOUSE.DRV as MOUSE.DRV.BAK and
replaces the media driver before original Setup assembles WIN200.BIN/OVL.
It never patches those assembled Windows core files. Reapplying the same
release is safe. UNAPPLY.CMD restores the media driver; it does not uninstall
Windows or change an already assembled installation. Unrelated PATCH files
are preserved. Re-run original Setup when changing the installed mouse driver.

Setup receives a private minimal environment and short PATH, without changing
the invoking shell's environment. The DOS AUTOEXEC also sets a short PATH.
The byte-identical XP SP3 SETVER from assets/winnt.zip is the release mother.
SETUP copies it into the installed PATCH directory and runs SETVER itself
with that directory and `WIN200.BIN 3.20` as arguments. Only this private
version table changes; the published original stays unchanged.
The original SETVER utility configures only WIN200.BIN to report DOS 3.20;
this selects Windows 2.03's existing DOS-version path. System-wide DOS settings,
other setup packages, host images and winnt.zip are unchanged.

See [verification](../../docs/etc/evidence/win203-setup.md) for exact media,
mouse contract, tested behavior and remaining manual acceptance scope.

The installed WIN.CMD is copied from the package template, as in Win31/Win95.
It prompts for DOSONLY (0=host commands, 1=guest DOS), default 0, then regenerates
CONFIG.NT, AUTOEXEC.NT and WIN.PIF using the shared staging/cleanup structure.
Windows 2.03 does not support enhanced-mode VxDs; there is no MLTITASK.386 switch.
The mouse driver remains part of the original Setup-assembled installation.
Both DOSONLY choices have private-desktop startup and normal exit0 evidence.
DOSONLY=1 also passed mouse system-menu interaction; physical/RDP capture
remains for owner testing.
