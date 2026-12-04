# Win95 launch tools

Run `APPLY.CMD`, enter the installed Windows 95 directory, then launch
`PATCH\WIN.CMD`. The two prompts select DOSONLY (0 host commands, 1 guest
DOS) and NTVDM64 multitask payloads (0 enabled, 1 disabled). Defaults are 0.
Do not reconfigure a running installation.

APPLY does not inspect, hash, validate, rewrite or replace Windows kernel
files. VMM32.VXD, KRNL386.EXE and RMM.PDR remain entirely caller-owned.
Use the original installed Windows files with the external adapters.
External KRNLEXEC.SYS, COMPAT95.SYS, rmmcmp95.386, ioscmp95.386 and pdbcmp95.386 supply
the corresponding compatibility. INSIGNIA.386 is always enabled;
NTVDM64.386 is independently selectable. The other compatibility VxDs are
always enabled. No external IOS.VXD is needed.

COMPAT95.SYS also owns the real-mode IOS disk-vector adaptation; do not load
the retired IOSCMP95.SYS. Regenerating a profile writes a single COMPAT95
DEVICE entry. Protected-mode IOSCMP95.386 remains required.

COMPAT95 registers WIN.COM, VMM32.VXD and WININIT.EXE as DOS 7.0 through
the original DOS version-table mechanism. It also supplies the corresponding
actual-version query for those selected processes. Other programs retain
their native version. APPLY retires the former PATCH-owned SETVER.EXE;
CONFIG.NT no longer loads it. The original released SETVER utility remains
available for other launch packages.

Optional FATADD support uses PATCH\\FATADD.SYS, FATADD.DLL and FATADD.INI.
When the SYS exists, WIN.CMD requires both companion files, adds its DEVICE
entry and passes the INI path through NTVDM_FAT_CONFIG to the launched worker.
Its child PATH includes PATCH for the VDD. Configure Storage/Volumes using
the [FATADD contract](../../src/addon/fatadd/README.md); these optional files
and user state are not generated or removed by APPLY/UNAPPLY.

Mouse support is loaded from PATCH\MOUSE.DRV through the SYSTEM.INI boot
entry. The existing system mouse file is not overwritten. PATCH\MOUSE.REF
stores only the prior INI value so UNAPPLY can restore the reference.

No backups are created or consumed. Repeated APPLY updates the owned payloads
and retains the original mouse reference. Preparation failure is reported;
completed changes remain available for inspection. UNAPPLY removes the owned
configuration and named payloads, restores the mouse reference when still
selected, and retains original core files and unrelated PATCH files. It does
not restore old backups or recursively delete PATCH. A user LOGO.SYS is
preserved and used by WIN.CMD when present.

WIN.CMD generates CONFIG.NT, AUTOEXEC.NT and WIN.PIF for each selection.
It preserves unrelated SYSTEM.INI entries and DOS Prompt/Start menu PIFs.
KRNLEXEC loads after HIMEM. COMPAT95.SYS includes the resident IOS adapter;
the separate IOSCMP95.SYS is no longer installed or loaded.
The package uses CMD and released native tools only. Build/publish PDBCMP95
with `src/addon/win95-drv/pdbcmp95-386/build.cmd`.

Verification distinguishes launcher generation, actual APPLY/UNAPPLY, and
real CCPU guest execution. Win95 retains the known exit-code-1 boundary;
normal shutdown is not claimed. Diagnostic test APIs are absent from the
released PDBCMP95 image.

The launch profile uses a compact DOS environment by default for original
Win95 sound-driver compatibility. It retains COMSPEC, PROMPT, SYSTEMROOT, WINDIR,
WINBOOTDIR, PATH, TEMP, TMP, BLASTER and SOUND; AUTOEXEC then applies the
installation paths. Other inherited variables are cleared in the guest only.
The host launcher's environment is unchanged. Native commands invoked later
from a DOS window still follow the existing DOS-environment conversion rules,
so they do not automatically regain the removed variables.

Use `PATCH\WIN.CMD --inherit-env` to retain all inherited guest variables.
Large inherited environments can prevent original Win95 sound drivers from
initializing. The compact generator refuses names or multiline SET output it
cannot safely represent as DOS batch commands before publishing configuration.
This is a launch configuration change, not a patch to guest driver binaries.

All interactive choices default to 0: host commands and enabled multitask payloads.

PROMPT is retained during environment compaction. If absent, AUTOEXEC.NT
sets the conventional `$P$G` default. Custom inherited prompts are preserved.

The package also copies `DRVCFG.CMD` from
[the shared driver policy](../common/README.md) beside `WIN.CMD`.
That CMD script selects the section/key/occurrence and desired driver value;
`INI.EXE` supplies only generic reading and byte-preserving field edits.
Installed packages are self-contained and do not depend on the repository.
