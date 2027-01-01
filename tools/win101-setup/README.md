# Windows 1.01 Setup additions

APPLY.CMD, SETUP.CMD, WIN.CMD and UNAPPLY.CMD take no arguments.
Use their interactive prompts; arguments are rejected before file operations.

Open `APPLY.CMD`, enter the original Windows 1.01 media directory once, then
run that media directory's `PATCH\SETUP.CMD` from CMD. `APPLY.CMD` renames
the media-root `MOUSE.DRV` to `MOUSE.DRV.BAK` and installs
`assets\release\addon.drivers\MOUSE.DRV` at the original `MOUSE.DRV` path. It never puts a replacement driver in
`PATCH`.

The media `PATCH` contains `SETUP.CMD`, `WIN.CMD`, `PIF.EXE`, `HASH.EXE`,
`SETVER.EXE`, `INI.EXE`, `pehook16.exe`, and the shared `ph16hlpr.cmd` profile helper.
`APPLY.CMD` takes the binaries and `MOUSE.DRV`
directly from the repository's `assets` originals; it does not carry
duplicate utility binaries or a mouse-driver copy in this tool directory. `SETUP.CMD` creates only transient launch configuration files,
starts original Setup through plain `run16`, and removes those files before
returning. Original Setup remains responsible for assembling `WIN100.BIN`.
Its one-shot Setup PIF and generated Windows launch PIF explicitly request
CloseOnExit, so each separate PIF session returns to its calling script when
the target terminates.
After Setup, enter its actual installed directory to generate the
installed profile.

Use `PATCH\WIN.CMD` to start Windows. Setup writes `WIN.PIF`, `CONFIG.NT`
and `AUTOEXEC.NT` only inside the installed `PATCH`. The launcher refreshes
those files for the selected DOSONLY option. The root keeps `PEHOOK16.EXE`
and `PEHOST.PIF` for host program launches. If original Setup copied the
temporary media CONFIG.NT, AUTOEXEC.NT or SETUP.PIF into the installed root,
the helper removes only byte-identical copies. Other root profiles are left alone.
The released SETVER is the byte-identical XP SP3 original from `assets/WINNT.zip`.
After copying it to the installed PATCH directory, SETUP runs
`run16 PATCH\SETVER.EXE PATCH WIN100.BIN 3.30` (with absolute paths).
SETVER updates its own private version table; the released original stays unchanged.
Setup leaves DOSONLY disabled. The installed WIN.CMD prompts for DOSONLY:
`0` host commands (default), `1` guest DOS. Both retain the dedicated SETVER device. The original interactive Setup and
installed Windows must be tested on the selected runtime before deployment.
The installed launch profile adds DOS `SWITCHES=/K` for the conventional BIOS
keyboard interface. This lets the original COMMAND read a line in a DOS
task opened by Windows 1.01. DOSONLY still controls host command routing.

After Setup, the real-mode Windows startup list loads one Win16 addon,
`pehook16.exe`. It forwards recognized PE launches to the host when DOSONLY
is 0. Setup leaves EXE associations alone and preserves other startup entries.
The shared helper tools/common/ph16hlpr.cmd generates PEHOST.PIF with CloseOnExit, pointing to the original
COMMAND.COM next to the selected run16.exe. The installed WIN.CMD refreshes
that PIF from the runtime it actually starts. No copy of COMMAND.COM is
installed in the guest Windows directory.

Their temporary directory is under the corresponding `PATCH\TEMP`, rather than
the host Windows installation. Setup removes its temporary directory only when
it is empty; the installed launcher creates its own directory as needed.

Repeat application accepts only the already-installed driver plus its retained
backup; it refuses a conflicting backup/current pair. No PowerShell script,
JSON manifest, mouse-driver copy, or persistent work directory is
copied into media `PATCH`. Use a short physical DOS-compatible path without
spaces or shell metacharacters; PIF string fields are bounded. `run16` is
resolved through `PATH` and no drive path is hard-coded.

To restore prepared media, run `UNAPPLY.CMD` and enter the same media root.
It restores `MOUSE.DRV` directly from `MOUSE.DRV.BAK` and removes the helpers from the
media PATCH directory, preserving unrelated files.

WIN.CMD is copied from the tool package, uses the same option validation and
staged CONFIG.NT/AUTOEXEC.NT/WIN.PIF regeneration as Win2.03, and takes no user
arguments. Neither real-mode system offers an enhanced-mode driver switch.
The new DOSONLY=1 selection requires runtime acceptance; configuration generation
is checked independently from guest program behavior.
