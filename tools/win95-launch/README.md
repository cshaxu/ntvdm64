# Win95 launch tools

`APPLY.CMD` prompts for the installed Windows 95 directory and prepares it.
It always copies `INSIGNIA.386`, `NTVDM64.386`, `PIF.EXE`, `INI.EXE`, `KRNLEXEC.SYS`, `rmmcmp95.386` and one `WIN.CMD`
into `PATCH`. INSIGNIA.386 is enabled as base VM/mouse support; NTVDM64.386 starts enabled. rmmcmp95.386 is always enabled.

Run the installed `PATCH\WIN.CMD` to choose DOSONLY (`0` host commands,
`1` guest DOS), then whether to enable NTVDM64.386 multitask payloads (`0` yes, `1` no).
These choices are independent. Each launch generates `CONFIG.NT`,
`AUTOEXEC.NT` and one `WIN.PIF`, using the same staging and comment-toggle
approach as win31-setup. Windows 95 has no Standard/Enhanced choice.
Unrelated SYSTEM.INI entries are preserved. Invalid choices or configuration
errors stop before launch. Do not reconfigure a running installation.

Package runtime uses only CMD and released addon tools. Materials come from
`assets/release`: `patch95.exe`, `compat95.sys`, `PIF.EXE`, `INI.EXE`, `MOUSE.DRV`,
`SETVER.EXE`, `HASH.EXE` and the three VxD drivers. The existing identity-checked preparation of
`SYSTEM\VMM32.VXD`, its adjacent
`.BAK` recovery copies are retained. The released SETVER is the byte-identical
XP SP3 original from `assets/winnt.zip`. APPLY copies it to PATCH and invokes
that copy through run16 twice, with its PATCH directory followed by
`WIN.COM 7.0` and `VMM32.VXD 7.0`. SETVER updates its own version table;
patch95 no longer edits SETVER. CONFIG.NT loads the configured private copy
at the next DOS session startup. Both commands must succeed before APPLY
replaces the installed VMM and mouse files.
KRNLEXEC.SYS replaces the former KRNL386 NE-pointer patch. The kernel stays
original; the driver loads after HIMEM and before other compatibility drivers.
Use an original kernel input. This package does not restore earlier kernel
patches automatically or consume an unrelated KRNL386.EXE.BAK.
Unapply older packages with their matching tools before adopting this version.
rmmcmp95.386 replaces the former RMM file patch. The original
`SYSTEM\IOSUBSYS\RMM.PDR` remains byte-identical; APPLY and UNAPPLY do not
create, consume or remove its backup. Supported original SHA256:
`209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0`.
Other identities, including an already patched RMM, stop APPLY before changes.
The VxD uses VMM's documented Exec_Int service hook to answer only the
recognized RMM DOS7 metadata query pair with a private empty block-device
view. It does not rewrite RMM instructions in memory. Ordinary DOS metadata
and other callers are unchanged. This file-level NTDOS profile does not
supply raw DOS7 block devices. See the component README for precise limits.

Mouse setup itself does not edit `SYSTEM.INI`. The tool reads only the
`[boot]` `mouse.drv` value, resolves its active driver, and replaces that file
in place with the released driver. The original is retained beside it as
`<active-driver>.BAK`. Missing, ambiguous, or non-existent active
driver settings are refusals rather than a fallback to an unused `MOUSE.DRV`.

If `PATCH\LOGO.SYS` exists, WIN.CMD enables it as startup artwork. The image
is supplied by the user and is not part of the release. The tool does not
modify the system DOS Prompt PIF or the Start menu PIF.

UNAPPLY removes the dynamic launcher's three device entries, or restores the
original SYSTEM.INI backup from the retired standalone multitask installer when present,
then reads the active mouse path from `SYSTEM.INI` and restores each backup
that exists, without hash checks. It deletes the entire `PATCH` directory, including user files
and LOGO.SYS; missing backups are skipped. No journal is created or required.

Acceptance is the four DOSONLY/multitask combinations, not merely generation
of four files. DOSONLY=0 with both drivers must support independent host
payloads in two DOS VMs. With NTVDM64.386 disabled and DOSONLY=0, native CUI
shell-out suspends guest Windows and uses fullscreen text. DOS programs instead
reenter the existing worker and retain windowed guest VM multitasking.
INSIGNIA.386 remains loaded in both cases. Verify scheduling by child type,
not by treating the entire profile as blocking.
DOSONLY=1 keeps guest execution regardless of multitask selection; an unsupported
native executable must not silently become a host payload. Each applicable
path is checked for mouse movement/clicks, DOS-window/fullscreen transitions,
editor interaction/save/exit and return. Script fixtures use a run16 shim and
cannot establish these runtime results. Current evidence is in the active S.

The standalone win-multitask package is retired. Driver deployment is owned by
APPLY.CMD and configuration by the installed WIN.CMD --install/--remove,
matching win31-setup's dynamic launcher model. No new MULTITASK.INI backup,
hash or staging records are generated. UNAPPLY accepts existing original INI
backups only for removal of old installations; it does not call another tool.

The launch profile uses a compact DOS environment by default for original
Win95 sound-driver compatibility. It retains COMSPEC, SYSTEMROOT, WINDIR,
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

Build and publish the RMM adapter with `src/addon/rmmcmp95-386/build.cmd`.
Its default release output is `assets/release/rmmcmp95.386`.
