# Directory boot product plan

Historical at [T518 closure](../../history/m0-t518-closure.md). The owner
transferred the unfinished installation and comparison work below to
[boot path review](../../proposals/proposal-windows-boot-paths-001.md).

[Current packet](../../states/CURRENT.md) controls admission. This sequence
proposes work after the [DBT audit](../evidence/t518-s1.md) under the
[owner's scope](../../history/m0-t518-closure.md).
[S4 delivery](../evidence/t518-s4.md) completed. The owner moved boot and persistence tests for DOS 3.30,
5.0, 6.22, 7.0, 7.1 and 8.0 into S4. S5 retains the wider DOS contract.
Do not infer driver deletion or media changes
from a proposed target manifest.

## Windows 9x media and boot

S10 uses the [Win3x-derived commands](../../../tools/windows-setup/README.md)
on source media alone. The starting DOS is the user's choice. Exercise
DOS 6.22 in an owned directory with each available installer. The release
numbers in S13–S15 describe installed boot files, never prerequisites.
Original Setup must replace its own boot files and resume on the same disk.
Preserve the kit across reboots. No preinstalled tree qualifies.

The owner authorizes Windows 95, 98 and Me installation license acceptance
and use of previously supplied keys for these tests. Keep keys out of
source, documentation, evidence and command lines.

## Architecture

Leave all host components unchanged throughout T518. An exception
requires a specific bug fix, functional repair or restoration of the
original XP semantics. Record the defect or XP contract and verify it
independently. An addon's need for a dedicated worker cannot justify
a launcher exception. Keep NTDOS and NTVDM unchanged.

For exclusive launches from CMD use START /WAIT without /B, with an
empty window title. Automation may request CREATE_NEW_CONSOLE directly
on run16 with no inherited console handles. Use a PIF only after
verifying that the resulting worker is dedicated. Preserve the loader's
own refusal checks in every case.

Use one user command, `run16 VDMBOOT.COM <root>`. The caller must give
run16 its own console for the existing exclusive path. Never select a
worker policy by executable name. See the [CMD example](../../../src/addon/vdmboot/README.md).
NTDOS starts the loader once. After
validated handoff the matching kernel owns conventional memory, its
tables, COMMAND, files and processes. The first DOS cannot be restored by
returning through overwritten memory. Retire the whole dedicated worker.
The service retains task, frontend, exit and cleanup authority.

Keep two new binaries. VDMBOOT.COM owns real-mode entry, resident BIOS,
page-safe guest copies, the DOS redirector and guest-side lifecycle.
VDMFAT.DLL is the adjacent x86 VDD owning the root handle, directory
volume, sector backing, writeback and the minimum host name conversion.
Use the existing VDD and DEM interfaces. Keep OS-version differences in
verified layout descriptions. No extra SYS, launcher helper, private
export, new BOP, NTDOS edit, worker patch or guest executable patch.
Do not add /mouse, /z or /end, including hidden copies in guest startup.

Expose only C as BIOS 80h. Other host letters use DEM where present.
Exclude the actual host C from the guest view. Guard access through aliases
of the selected directory, including its parent and other mounts. Use
one writer per physical root. Reject unsafe ownership before mutation.
Use the host tree as durable storage. No disk image, sibling export,
per-install mapping INI or volatile-only overlay.

Distinguish failed startup before takeover, terminal failure after
takeover, user exit, setup reboot and power-off. Require durable flush
before releasing the root or starting the next boot. Surface errors
rather than turning a failed commit into success. Reuse the same launch
contract for a subsequent boot. A screen or observer timeout cannot
complete a service task. Demonstrate a supported shutdown signal first.

## Proposed work in dependency order

| Stage | Work and acceptance |
| --- | --- |
| S1 | Evidence, hazards and product decisions. |
| S2 | Secure reproducible project-owned inputs from DBT58 with provenance and fixed hashes before temp cleanup. Rebuild via project tools, no research-path dependency. On the latest release prove exclusive startup or safe refusal, including two launchers, direct child invocation, an existing DOS session and WOW. Reject before memory reclamation. Check DOS 6.22 boot, 640 KiB addressing, UMB, timer, keyboard, display, DEM, normal completion and second launch. Carry DBT37 assertions forward. |
| S3 | Directory volume correctness. Verify DOS 3.30 small geometry and larger FAT16 layouts, BPB, CHS, capacity, allocation chains, FAT copies, free space, read on demand and paging-safe transfers. Establish EDD/FAT32 requirements from supported media before promising formats. |
| S4 | Durable mutation and lifecycle. Stage unowned sectors until metadata agrees. Track touched directories and clusters, handle rename, directory removal, partial data, timestamps and attributes. Validate cold reopen, same-root exclusion, aliasing, reparse points, host edits, disk full, interrupted commit, reboot and failed flush. Recover or report a conflict without silently destroying host data. |
| S5 | DOS family entry and redirection. Verify 3.30, 5.0, 6.22, 7.0, 7.1 and 8.0 separately, inventory intermediate DOS releases and identify unsupported OEM variants. Verify CDS/SDA/SFT, A20, XMS, UMB, interrupt ownership, ordinary prompt, mouse registration and DEM on available letters. Test per-VM paths, FCBs, wildcards, handles, sharing, end-of-search and code pages. |
| S6 | Native launch. Remove fixture allowlists and private strategy markers. Resolve using the guest's current directory and PATH, preserve native DOS/Win16 and reuse existing classification and task submission. Verify x86/x64, arguments, quoted paths, BAT/PIF, DOSONLY denial, repeated and abandoned results, caller death and successor. Retain both enhanced VxDs. Verify VM-local command and single-use DOS result in each family. |
| S7 | Prepare portable Windows media with reversible PATCH management. Prove driver installation, source removal, rollback and reboot continuation using native interactive SETUP.EXE. |
| S8 | Early Windows directory boot experiments, then owner-directed restoration of the two NTDOS installers and PEHOOK16 in P11. |
| S9 | DOS 6.22 target with 3.0, 3.1 and Chinese 3.2, separate profiles. Verify real/standard/enhanced as supported, original kernels, mouse source format, default paging, DOS boxes and return. Omit SFTCON and KRNLEXEC on these profiles. Verify both VxDs in enhanced mode. Track Windows/386 separately by available media. |
| S10 | Shared 9x dependency decisions. Test native VFAT on C and redirected long names separately. Resolve Win98 timing, absent floppy and disk access settings, activation order, default WIN and COM prompts. Prove shutdown and restart signals. Decide exceptions by release with a named failing operation. |
| S11 | VDMBOOT remediation. Audit takeover, disk ownership, writeback and restart boundaries against the S10 captures. Define minimal changes and permanent checks before resuming installs. |
| S12 | Full integration for installed Windows 95, 98 and Me under VDMBOOT and VDMFAT. Preserve safe-to-switch-off behavior. Installers belong to S13–S15 only. |
| S13 | Windows 95 RTM on 7.0, then OSR2 on matching 7.1 media. Rebuild CAB preparation and verify all install reboots, default startup, safe shutdown, independent exit to interactive DOS, long paths, DOS boxes and native task return. |
| S14 | Windows 98 and 98 SE on 7.1. Isolate the first s98o LBA 242 write rejection. Fresh installation through hardware detection and restarts, Welcome, time progression, paging, A20/IFSHLP integrity, file operations and independent shutdown. Do not extrapolate from 4.10.1998 to SE. |
| S15 | Me on 8.0, SPC486 only. Establish installer prerequisites separately from installed boot. Verify mouse interaction, paired VMs, VFAT, shutdown and relaunch. Do not assume a retail standalone DOS prompt. |
| S16 | Reconcile every row, including original supported installation and fallback paths. Switch only accepted rows. Remove unreferenced components, release entries, setup baggage and obsolete tests only after equivalent coverage exists. Pass the surviving inventory to the queued addon reviews. |

If exclusive takeover or reliable restart needs a change outside the
approved boundary, report the exact conflict before implementation.
A new instance ID alone cannot protect a reused worker or a shared root.

## Driver disposition for new kits

- Keep MOUSE.DRV, tools-exe and PEHOOK16 on 1.x/2.x. Only legacy NTDOS uses PEHOST.PIF.
  Packaging tools remain outside the installed guest unless required.
  Classify NLSSET.COM separately by native code-page setup needs.
- Always retain INSIGNIA.386 and MLTITASK.386 together in enhanced mode.
  No filesystem or timer ownership in these VxDs.
- Default to no SFTCON.SYS, KRNLEXEC.SYS, W9XCORE.SYS or W9XCORE.386.
  Verify the real DOS tables and BIOS cover their actual consumers.
- Retire W9XFAT.SYS and W9XFAT.DLL from the new profiles by using the
  boot sector path and a single shared VDMFAT volume implementation.
  Keep the old path until its installation, runtime and tests migrate.
- S12 uses the released W9XLFN and W9XTIMER pairs on all three systems.
  Do not alter their code, original OS files or existing installations.
  Use matching original DOS interpreters and the installed guest startup.

## Kit and acceptance contract

Reuse the media preparation and rollback parts of the five existing setup
tools. Cover Chinese 3.2, 98 and Me explicitly. Keep the user-supplied
DOS system files, CONFIG.SYS and AUTOEXEC.BAT outside media preparation.
Do not distribute guest media.

Windows 1.01 and 2.03 use the restored NTDOS packages
[win101-setup](../../../tools/win101-setup/README.md) and
[win203-setup](../../../tools/win203-setup/README.md). Apply to a writable
copy, run its PATCH/SETUP.CMD and supply the installed directory for
profile registration. Use PATCH/WIN.CMD there. The following directory
boot procedure applies to later releases.

1. On the host, apply to a writable Windows source copy. Keep the
   original read-only. Stage only applicable drivers where native Setup reads
   them. Keep retired drivers and transient work out of the kit.
   Verify compression, CAB integrity and rollback.
2. The user places the prepared directory below the bootable DOS root.
   From the host, run `run16 VDMBOOT.COM <root>`. At the native C prompt,
   type `CD \EWIN31` then `SETUP.EXE`. No host SETUP.CMD, setup PIF,
   automatic setup batch, /Q requirement or generated WIN.CMD launcher.
   The VDMBOOT kit needs no PEHOST.PIF.
3. Setup must copy and register applicable additions in the actual
   chosen Windows directory. Verify installed files and effective
   settings before first use, including the two enhanced VxDs. No
   user-run repair after Setup. If original setup data cannot express
   a required operation, report the blocker before adding a workaround.
4. Test moving the prepared source between host paths, an alternate
   DOS source folder and supported destination, setup-requested restarts
   and a cold boot with the source removed after completion. No fixed
   host path, subst, guest loader copy or runtime reference to PATCH
   on the source. Test automation may drive the same interactive sequence.
   Scripted quick installs alone cannot qualify.

Preserve original COMMAND.COM and Setup executables. Carry applicable
Microsoft drivers. See the [media audit](../evidence/t518-s1.md#native-setup-media).

Each row requires clean setup, each reboot with the same durable C,
desktop and usable input, file save/read, normal exit, cold relaunch
with matching contents, original media hashes and cleanup. Verify
existing-tree launch separately. Test cross-VM state and denial where
applicable. Use owned short paths, preserve the free space floor and
never modify installed reference roots. Apply layered gates to host
changes and addon-specific verification to addon-only deliveries.

The S10 paired DOS-box gate covers AX=716Ch separately from setup.
Use one INSIGNIA image without NetCDS instancing on both configurations.
Keep the NTDOS Unicode provider for NTDOS and use the boot redirector
for redirected VDMBOOT names. Do not add VDD or SYS dependencies to
the boot kit. See [S10 evidence](../evidence/t518-s10.md).
