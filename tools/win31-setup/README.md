# Windows 3.1 Setup

Standard and enhanced modes use the shared `assets/release/MOUSE.DRV`,
also used by Win3.0 and Win95. Its installed filename remains `MOUSE.DRV`.

Use `APPLY.CMD` and enter the path of a **copy** of the Windows 3.1 installation media. The original supplied media must remain unchanged. The command prepares that target's `PATCH`, leaves all kernel inputs unchanged and substitutes the released mouse driver. Exact original compressed files are retained beside their inputs as `MOUSE.DR_.BAK`.

This version only handles backups produced by its own APPLY. WIN386.EX_ and any older WIN386.EX_.BAK are untouched. It does not migrate or recover older SFT-patched packages; use an original media copy. APPLY preserves unrecognized existing helper files.

Run `<target>\PATCH\SETUP.CMD` from CMD with `run16` on PATH. After Setup succeeds, enter the selected Windows installation directory. Finalization always copies `INSIGNIA.386`, `NTVDM64.386`, `KRNLEXEC.SYS`, `SFTCON.SYS`, `PIF.EXE`, `INI.EXE` and the single `WIN.CMD` launcher into its `PATCH`. The two device entries in `[386Enh]` start enabled, matching the all-zero launch defaults. Original installed guest binaries are not patched again.

Run the installed `PATCH\WIN.CMD` to select DOSONLY (`0` host commands, `1` guest DOS), then Windows mode (`0` 386 Enhanced, `1` Standard). Enhanced mode always loads INSIGNIA.386 for base VM/mouse support and offers a switch only for NTVDM64.386 multitask payloads (`0` enabled, `1` disabled). Standard mode leaves both entries commented. The launcher generates `CONFIG.NT`, `AUTOEXEC.NT` and one `WIN.PIF` each time, and enables/disables only its two device entries. There is no template PIF, second installer, PowerShell runtime dependency or permanent configuration backup. Other SYSTEM.INI entries are preserved. Invalid choices or configuration errors stop before launch; temporary configuration staging is removed. Do not reconfigure an installation while its Windows instance is running.

The installation is self-contained except for `run16` on PATH. `PATCH\TEMP` holds runtime scratch. The generated NT files and PIF are owned outputs and are replaced on the next launch; customize unrelated SYSTEM.INI entries rather than those generated files. The six configurations follow the execution/scheduling contracts below; mouse transition repairs are delivered by the released runtime and drivers.

In enhanced mode, DOSONLY=0 with NTVDM64.386 disabled blocks Windows only
while running a native CUI program. DOS programs reenter the existing worker
and can continue in guest DOS windows with guest VM multitasking, as with
DOSONLY=1. INSIGNIA.386 stays loaded independently of that payload switch.

KRNLEXEC.SYS recognizes the MZ bootstrap, NE KERNEL module and stable
exports and requests DOS execution without modifying the NE pointer.
SFTCON.SYS supplies CON markers without changing kernel SFT instructions.
Both drivers load for Setup and installed launches, KRNLEXEC before SFTCON.
Guest runtime acceptance of the new driver is recorded separately.
`SZDD.EXE` writes the SZDD compressed files consumed by original Setup.
This compression utility is used by APPLY.CMD only for the mouse driver.

`UNAPPLY.CMD` prompts for the media-copy directory, restores the compressed mouse file directly from their adjacent backups, and deletes the entire
media `PATCH` directory, including user files. Installed profiles are separate.

Build with `tools\build-addon.cmd all`; publish the complete addon set through `tools\publish-addons.cmd`. These tools contain no Microsoft guest binaries. Standard and enhanced modes depend on the actual installed NTVDM runtime; no enhanced-mode fallback is performed.

All interactive choices default to 0: Enhanced mode, host commands and enabled multitask payloads. Standard mode disables both enhanced-mode drivers.

The package also copies `DRVCFG.CMD` from
[the shared driver policy](../common/README.md) beside `WIN.CMD`.
That CMD script selects the section/key/occurrence and desired driver value;
`INI.EXE` supplies only generic reading and byte-preserving field edits.
Installed packages are self-contained and do not depend on the repository.
