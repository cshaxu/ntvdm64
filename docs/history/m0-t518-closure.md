# M0 T518 closure

The owner closed S12 and T518 at f157be230b on 2026-12-26. The accepted
result covers installed systems. The [original setup investigation](../etc/evidence/t518-s10.md)
remains open under the [boot path comparison](../proposals/proposal-windows-boot-paths-001.md).
This supersedes the earlier S13–S16 assignments. No driver or boot route
is retired by this decision. See the [working plan](../etc/operations/t518-directory-boot.md).

## S12 Closure Record

[S12 verification](../etc/evidence/t518-s12.md) covers the failed Me
launch in t518s12a and the complete t518s12b replacement. Full passed
59/59 in 1,443.565 seconds with 1,050 unit checks and all six installed
VDMBOOT runtime profiles. Both host manifests match the S11 release.
Fresh installation remains separate.

## S11 Closure Record

[Restored BIOS services](../etc/evidence/t518-s11.md) at 762867d043.
t518s11p10 passed Large 56/56 including DOS 6.22 mixed editors on
3.0, 3.1 and Chinese 3.2. [9x trials](../etc/evidence/t518-s11-nine.md)
continue in S12. Historical closures retained below the 32 KiB hard
limit while compacting active details into indexed evidence.

## S10 Closure Record

Owner closed investigation with [open findings](../etc/evidence/t518-s10.md).
No release. Preserve the working tree and local evidence. After insertion
of S12, S13–S15 retain 95, 98 and Me installation separately. S16
reconciles the matrix.

## S9 Closure Record

Owner closed S9 at 0bb4a784e2. [Three fresh installs and seven cold runs](../etc/evidence/t518-s9.md)
passed with unified media, no SFTCON or KRNLEXEC.

## S8 Closure Record

Owner closed S8 at 64a2e2b5f7. The separate NTDOS installers and
PEHOOK16 were restored. [Evidence](../etc/evidence/t518-s8.md) separates
the earlier directory boot experiments from current launcher checks.

## S7 Closure Record

Owner closed S7 at afc7266168. [Media and launch evidence](../etc/evidence/t518-s7.md)
covers eight reversible sources and two installed desktops. Fresh early
installations continue in S8. Other system installations remain separate.

## S6 Closure Record

[Native EXEC and DOS status](../etc/evidence/t518-s6.md) passed on six
DOS kernels, including the DOS 8 probe shell. The published pair passed
the 6.22 policy and worker-loss cases. Host and NTDOS unchanged.
Next is [portable setup media](../etc/operations/t518-directory-boot.md).

## S5 Closure Record

[Six DOS redirection profiles](../etc/evidence/t518-s5.md) passed
the published addon matrix including two independent 6.22 directories.
DOS 8 uses the original kernel with a probe shell. Native launch
is next in the [directory boot plan](../etc/operations/t518-directory-boot.md).

## S4 Closure Record

[Six DOS kernels and directory persistence](../etc/evidence/t518-s4.md)
passed the addon gates. DOS 8.0 used a test shell. The original OAK
interpreter requests restart in mode 3. Wider family coverage stays
in the [directory boot plan](../etc/operations/t518-directory-boot.md).

## S3 Closure Record

[Two FAT16 layouts](../etc/evidence/t518-s3.md) passed 36 addon
groups and original NEC 3.30 and 6.22 boots twice. No host changes.

## S2 Closure Record

[Verified S2](../etc/evidence/t518-s2.md) through d00d5bb31a.
Standard launcher, isolated DOS 6.22 and refusal checks passed.
Use START or proven independent launches. All host components frozen.

## S1 Closure Record

[DBT35–58 and private exports](../etc/evidence/t518-s1.md).
P1 reconciled the boot evidence and [setup plan](../etc/operations/t518-directory-boot.md).
P2 delivered host 0.0.518, protocol 83. t518s1p2a passed 52/52 Large gates
and 1,044 unit runs. Both destinations verified. No mirror or media changes.

## Original scope at admission

### VDMBOOT - install and run historical Windows on its matching DOS

Scope reference for [Current](../states/CURRENT.md). The [DBT audit](../etc/evidence/t518-s1.md)
includes later unified experiments. The [product plan](../etc/operations/t518-directory-boot.md)
records per-release installation and retirement gates. Preserve tools-exe.
Prefer native components for all win9x-drv roles where proven equivalent.
Treat successful experimental driver sets below as references.

See [DBT37, DOS 6.22](../etc/evidence/directory-dos-boot-dbt37.md)
and [DBT38, DOS 3.30 and Windows 1.01 / 2.03](../etc/evidence/directory-dos-boot-dbt38.md).
[DBT40, DOS 6.22 and Windows 3.x](../etc/evidence/directory-dos-boot-dbt40.md)
archives both installations, FAT16 persistence and the paging-safe transfer
prototype. Keep guest buffer access on the guest CPU. The VDD sees only
one resident aligned page. Both enhanced modes exited with receipts,
including 3.1 with its original swap settings. Cold persistence, interrupted
writeback and application stress still need full product acceptance.
[DBT41, DOS 7.0 and Windows 95](../etc/evidence/directory-dos-boot-dbt41.md)
reached the normal Explorer desktop from loose files via AUTOEXEC and
WIN /D:F with only project MOUSE.DRV. This historical desktop result
does not qualify for enhanced-mode acceptance.
[DBT42](../etc/evidence/directory-dos-boot-dbt42.md) reached the desktop
with both release VxDs, ran an AMD64 console payload via a DOS VM,
preserved a 201-character VFAT path across boots, reached safe power-off
and returned separately to interactive DOS. Use BUFFERS=80 for this
DOS 7.0 experiment. The explicit /end path exports a sibling directory.
Later experiments supersede explicit export and test one DOS EXEC path.
Investigate plain WIN and COM prompts before migration.
The 3.30 experiment installed 1.01 from loose media, demonstrated
MS-DOS Executive, Calculator, mouse movement and menu dismissal, confirmed
End Session, executed DOS VER and verified a saved receipt on cold boot.
The experiment uses the same COM after startup to register the ROM mouse
provider and to request shutdown. These are independent experimental builds. No row has passed the full product contract.
Feed driver decisions to the [add-on review](../proposals/proposal-addon-quality-001.md).

[DBT45](../etc/evidence/directory-dos-boot-dbt45.md) supersedes the export
prototype with live reconciliation and separates long names on redirected
drives from boot-volume VFAT. DOS capability reporting alone failed under
Windows 95. The working experiment uses an independent W9XLFN.386 without W9XLFN.DLL.
Do not put file-system handling in INSIGNIA.386.
[DBT45 follow-up](../etc/evidence/directory-dos-boot-dbt45b.md) covers Chinese names, two DOS VMs, live writeback, cold reads and original COMMAND launching a controlled x64 target with return code 37. General PE routing is still open.
[DBT46 and DBT47](../etc/evidence/directory-dos-boot-dbt47.md) record 98 and Me desktop and long-name receipts. R49 traced the Windows 98 mapping failure to an invalid NetCDS reference from reading native DOS buffers as NTDOS data. R60-R62 provided the compatibility view inside VDMBOOT. Load W9XLFN before INSIGNIA and MLTITASK in this experiment. All three reached Explorer and verified file contents with BUFFERS omitted and active NIDDB. Keep the shipped drivers untouched. R73-R74 replaced instruction matching with a scoped DOS SFT query inside VDMBOOT. On the isolated Win98 installation, disabling the absent floppy controller at the device level removed the HSFLOP.PDR low-memory write without clock repair or disabling paging. Preserve original installations. The first-tick wait still needs review. R75-R77 restored Win98 Welcome with the released W9XTIMER pair and verified concurrent DOS VMs and native exit status. R84-R85 transferred the stale HIMEM A20 state byte before DOS takeover and reached safe power-off with and without child tasks. Review XMS list lifetime and early IO.SYS failures separately. Me R6 reached safe power-off after the paired VM, long-name and explicit-path AMD64 probe. DBT48 verified DOSONLY in DOS 3.30, 6.22, 7.0, 7.1 and 8.0. The historical 98 test used early /mouse registration. Replace that dependency before acceptance. Without it, ordinary EXEC missed the allowed host payload while explicit /z worked. See the DBT48 matrix in the same evidence. Me reports mouse presence. Test actual input separately.

## Boot-only contract

The only VDMBOOT.COM invocation is `run16 VDMBOOT.COM <root>` to boot
DOS or Windows 9x from that directory. Never accept a program to start,
forward arguments to one, or load the boot executable again as a child.
Do not depend on a copy in the guest, including in AUTOEXEC, PIF or
Windows startup. Earlier /z, /mouse and /end calls are historical probe
mechanisms only. They cannot satisfy acceptance.

Guest users run programs by name through the native shell. Verify direct
HOST64.EXE with arguments, completion, per-caller exit status and DOSONLY
denial with the boot binary absent from the guest volume. Preserve native
DOS execution. Earlier launches through a helper do not prove this path.

[DBT50 through DBT55](../etc/evidence/directory-dos-boot-dbt47.md)
tested two VM returns, bare COMMAND launches and DOSONLY on both
enhanced 3.x systems and 95, 98 and Me. Keep the experimental loader
variants separate from production acceptance. Unify readiness and audit
unclaimed status lifetime before integration. See the restricted marker
timeouts and the safe power-off versus process-exit distinction there.

## Target component boundary

These are project additions to the matching original media, not a pass matrix.

| Mode | Project additions |
| --- | --- |
| DOS base, 3.x through 8.0 | VDMBOOT.COM and VDMFAT.DLL |
| Windows 1.01 / 2.03 | NTDOS with MOUSE.DRV, PEHOOK16.EXE and PEHOST.PIF |
| Windows 3.x real / standard, where supported | DOS base plus MOUSE.DRV |
| Enhanced base, Windows/386 and Windows 3.x enhanced | DOS base plus MOUSE.DRV, INSIGNIA.386 and MLTITASK.386 |
| Windows 95 / 98 / Me | Enhanced base. Only proven residual gaps may retain redirected LFN or VTD timing support by release |

Separate volume layout, directory reconciliation and per-drive dispatch.
C is the first consumer. Keep other letters on DEM. Use the adjacent VDD
for long-name services the original redirector cannot express. Test VM
isolation, native command returns and normal shutdown on each target.


Support directory boot across original MS-DOS 3.x through 8.0 and Windows
1.x through Me. Detect the boot family from the supplied files. Include
standalone DOS where the distribution provides it. Preserve all current
product capabilities. Add only two binaries, VDMBOOT.COM for takeover,
real-mode BIOS entry and handoff, and VDMFAT.DLL for directory-backed C:.
The only project Windows driver in real and standard modes is MOUSE.DRV.
S8 P11 restores separate NTDOS installers for 1.01 and 2.03. Their
shared profile helper registers PEHOOK16 and generates PEHOST.PIF.
The directory-boot workflow below applies to later Windows releases.
Windows/386 and 386 enhanced modes, including 9x, must always load both
INSIGNIA.386 and MLTITASK.386. Verify a host x64 payload with a real
completion receipt from inside a Windows DOS VM. For Windows 95 verify
long names and nested paths by reopening written data, normal shutdown
and exit to a usable native DOS prompt separately.
Native Microsoft system components and
drivers remain part of the matching installation. A missing capability
blocks the row. Do not hide extra drivers inside the loader or VDD.

Share one volume implementation. Select boot entry, BPB, CHS translation,
total-sector field and cluster size per media family. The measured 3.30
layout is about 20 MiB. Evaluate larger FAT16 volumes for 6.x and 7.x/8.0,
including about 1.5 GiB for Me. Verify EDD, VFAT and FAT32 requirements
against actual installations. Keep payload reads on demand.

## Product contract

The user supplies original Windows media and prepares a matching bootable
DOS directory independently. Apply the release-specific patch to a working
copy of the Windows source before boot. Preserve the media layout and
keep patch metadata under PATCH. The user copies the prepared source
directory into the DOS root, then runs `run16 VDMBOOT.COM <root>`.
The argument is the DOS root, never the Windows setup subdirectory.
At the native prompt the user changes into the copied directory and runs
the original SETUP.EXE interactively. Follow the installer through any
required reboots using the same root. No PATCH\SETUP.CMD launch, automatic
setup in AUTOEXEC, host post-install step or second loader invocation
inside the guest. The [kit contract](../etc/operations/t518-directory-boot.md#kit-and-acceptance-contract)
defines driver installation and source removal checks.
Support an existing installation as a separate test. The owner plans these
roots on drive O. Supply the absolute DOS path at launch. Never compile
these names into the loader.

| Example root | Target DOS | Windows to install and run |
| --- | --- | --- |
| W101C | 3.30 | 1.01 |
| W203C | 3.30 | 2.03 |
| W30C | 6.22 | 3.0 |
| W31C | 6.22 | 3.1 |
| W32C | 6.22 target, verify separately | Chinese 3.2 |
| W95C | 7.0 or 7.1 according to media | 95 RTM or OSR2 |
| W98C | 7.1 | 98 / 98 SE |
| WMEC | 8.0 | Me |

Preserve the broader DOS 3.30 through 6.22 compatibility investigation.
For 9x identify the supported installer environment separately from the
installed kernel. In particular, verify Me setup and IO.SYS behavior rather
than assuming a retail 8.0 command prompt. Record actual media, setup
prerequisites and modes for each release. Treat incompatibility of a
historical pair as a finding, never silently change the pair or patch it.

## Ownership

- NTDOS starts VDMBOOT once. The new kernel takes over the VM without a
  lower-memory snapshot or return to NTDOS. Verify exclusive worker ownership
  before takeover. Shutdown completes the launch through NTSRV and discards
  the worker. Keep ordinary run16 DOS and WOW sessions intact.
- The sole virtual system disk is BIOS 80h. C: covers host C: and uses the
  selected directory, including its own startup files. No disk image,
  per-installation drive table or ntvdm64.ini. Other available letters
  retain their host meaning via the original DEM BOPs. Do not virtualize
  every drive into FAT or fall back to physical disk I/O.
- Keep NTIO, NTDOS, NTVDM host and original DOS/Windows binaries unchanged.
  Follow the [source policy](../etc/operations/policy/source-policy.md).
  No private host exports, extra BOP, guest patch or helper service.
  Reference mvdm-guest for contracts. Use independent add-on code and
  existing VDD services. No separate VDMFAT.SYS.

## Order and exit criteria

1. Reproduce DBT37 obligations on the unified pair in owned short-path fixtures.
   Verify release-specific boot entry, UMB ownership, 640 KiB addressability,
   timer, keyboard, display, upper DOS tables, asynchronous references and
   clean task completion. Test a second launch, failure before and after
   takeover, and isolation from an existing session. A new instance ID alone
   does not prove exclusive ownership. Distinguish abort from user exit.
2. After exclusive handoff, prove persistent directory-backed C:.
   Reuse [W9XFAT](../../src/addon/win9x-drv/w9xfat/dll/README.md). Prove
   create, extend, truncate, overwrite, rename, delete, attributes, times,
   nested directories, FAT copies, free space, flush and reboot consistency.
   Check out-of-order sector writes, full disk, interrupted setup, host
   changes and recovery. Contain C: writeback within the chosen directory,
   including reparse points. Account for the same file reached via another
   host letter. Validate FAT12/16 geometry for old DOS and FAT32 needs by
   media. No image-backed workaround. A volatile overlay cannot pass.
3. Boot 3.30 from a directory, audit its distinct loader, CDS, SDA, SFT and
   redirector ABI, then install 1.01 and 2.03. Avoid assuming a fixed
   CONFIG.SYS extension, redirector installation point or 6.22 offsets.
   Make installation sources reachable before SETUP. Recheck non-C paths,
   handles, FCBs, find state, sharing, errors and process cleanup.
4. Install 3.0 and 3.1 on 6.22. Verify supported real, standard and enhanced
   modes by release, XMS, A20, protected-mode transitions, mouse and return.
5. Boot 7.0, 7.1 and 8.0. Verify loader differences, VFAT long/short name
   identity, Unicode and code pages, INT 13h/25h/26h, IOS/IFSMgr takeover,
   VMM, DOS boxes, per-VM current directories and reboot continuation.
   Install 95, 98 and Me in order. Check whether native VFAT can own C:
   and which [W9XLFN](../../src/addon/win9x-drv/w9xlfn/386/README.md)
   semantics the minimal independent bridge must preserve on other drives.
6. For every row record clean setup from owned media, every reboot, desktop,
   input, application file round-trip, normal exit or shutdown and cold
   relaunch with persisted state. Inspect the resulting host tree and
   verify source integrity. Keep the NTDOS-backed profile until that row
   passes. Audit W9XCORE, W9XFAT, W9XLFN, timer, input and other add-ons by
   actual dependency. Retire only demonstrated redundancies. Migrate setup,
   launch and tests before retiring host mapping and ntvdm64.ini. Account
   for that cleanup separately and bring any conflict with the unchanged
   worker boundary back to the owner. Use the applicable delivery gates.
