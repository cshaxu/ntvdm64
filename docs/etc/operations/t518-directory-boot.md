# Directory boot product plan

[Current packet](../../states/CURRENT.md) controls admission. This sequence
proposes work after the [DBT audit](../evidence/t518-s1.md) under the
[owner's scope](../../proposals/proposal-directory-dos-boot-001.md).
Only research is admitted. Do not infer driver deletion or media changes
from a proposed target manifest.

## Architecture

Use one user command, `run16 VDMBOOT.COM <root>`. The launcher hands a
fresh exclusive DOS job to NTSRV. NTDOS starts the loader once. After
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
| S5 | DOS family entry and redirection. Verify 3.30, 6.22, 7.0, 7.1 and 8.0 separately, inventory intermediate DOS releases and identify unsupported OEM variants. Verify CDS/SDA/SFT, A20, XMS, UMB, interrupt ownership, ordinary prompt, mouse registration and DEM on available letters. Test per-VM paths, FCBs, wildcards, handles, sharing, end-of-search and code pages. |
| S6 | Native launch. Remove fixture allowlists and private strategy markers. Resolve using the guest's current directory and PATH, preserve native DOS/Win16 and reuse existing classification and task submission. Verify x86/x64, arguments, quoted paths, BAT/PIF, DOSONLY denial, repeated and abandoned results, caller death and successor. Retain both enhanced VxDs. Verify VM-local command and single-use DOS result in each family. |
| S7 | One packaging path, explicit media inventories, verified setup workspace, optional interactive or proven scripted setup and cold-boot launcher. Build private test media from preserved originals. Test source removal after install, rollback and reboot continuation before multiplying profiles. |
| S8 | DOS 3.30 with 1.01 and 2.03, separate outputs. Reproduce SETUP including supplemental file lists, mouse, menu, application save, End Session and DOS prompt. Verify PEHOOK16 resident/request roles and PEHOST.PIF using the guest COMMAND /C. Test GUI denial, return status and ordinary NTDOS fallback independently. |
| S9 | DOS 6.22 with 3.0 and 3.1, separate outputs. Verify real/standard/enhanced as supported, original kernels, mouse source format, default paging, DOS boxes and return. Omit SFTCON and KRNLEXEC on these profiles. Verify both VxDs in enhanced mode. Track Windows/386 separately by available media. |
| S10 | Shared 9x dependency decisions. Test native VFAT on C and redirected long names separately. Resolve Win98 timing, absent floppy and disk access settings, activation order, default WIN and COM prompts. Prove shutdown and restart signals. Decide exceptions by release with a named failing operation. |
| S11 | Windows 95 RTM on 7.0, then OSR2 on matching 7.1 media. Rebuild CAB preparation and verify all install reboots, default startup, safe shutdown, independent exit to interactive DOS, long paths, DOS boxes and native task return. |
| S12 | Windows 98 and 98 SE on 7.1. Fresh installation through hardware detection and restarts, Welcome, time progression, paging, A20/IFSHLP integrity, file operations and independent shutdown. Do not extrapolate from 4.10.1998 to SE. |
| S13 | Me on 8.0, SPC486 only. Establish installer prerequisites separately from installed boot. Verify mouse interaction, paired VMs, VFAT, shutdown and relaunch. Do not assume a retail standalone DOS prompt. |
| S14 | Reconcile every row, including original supported installation and fallback paths. Switch only accepted rows. Remove unreferenced components, release entries, setup baggage and obsolete tests only after equivalent coverage exists. Pass the surviving inventory to the queued addon reviews. |

If exclusive takeover or reliable restart needs a change outside the
approved boundary, report the exact conflict before implementation.
A new instance ID alone cannot protect a reused worker or a shared root.

## Driver disposition for new kits

- Keep MOUSE.DRV, tools-exe and PEHOOK16 with PEHOST.PIF on 1.x/2.x.
  Packaging tools remain outside the installed guest unless required.
  Classify NLSSET.COM separately by native code-page setup needs.
- Always retain INSIGNIA.386 and MLTITASK.386 together in enhanced mode.
  No filesystem or timer ownership in these VxDs.
- Default to no SFTCON.SYS, KRNLEXEC.SYS, W9XCORE.SYS or W9XCORE.386.
  Verify the real DOS tables and BIOS cover their actual consumers.
- Retire W9XFAT.SYS and W9XFAT.DLL from the new profiles by using the
  boot sector path and a single shared VDMFAT volume implementation.
  Keep the old path until its installation, runtime and tests migrate.
- Remove W9XLFN.DLL from the target. Try native handling first. Keep
  only a proven redirected-drive IFSMgr gap in an independent VxD.
  DBT45 already rules out DOS capability advertisement alone.
- No timer pair by default on 95. Keep W9XTIMER.386 and W9XTIMER.DLL
  together as the 98 reference until native timing passes Welcome and
  sustained timing. Determine Me separately. No silent functional loss
  or relocation of these drivers into the boot pair.

## Kit and acceptance contract

Reuse tools/win101-setup, win203-setup, win30-setup, win31-setup and
win95-setup where compatible. Add corresponding 98 and Me kits. Separate
read-only user media, generated patch inputs and installed files.
Each kit supplies setup and launch commands, DOS release validation,
generated guest startup files, necessary PIFs and a manifest. Keep
run16 on PATH. Derive absolute roots at launch. No hardcoded host
paths, subst, guest loader copy or dependency on the setup directory.
Keep Win3.1 compressed MOUSE.DR_ versus 3.0 loose MOUSE.DRV. Keep CAB
integrity checks but remove XP COMMAND replacement in native DOS kits.
Preserve original guest OS files and never distribute local experiment
media as an addon. Carry the appropriate Microsoft drivers per release.

Each row requires clean setup, each reboot with the same durable C,
desktop and usable input, file save/read, normal exit, cold relaunch
with matching contents, original media hashes and cleanup. Verify
existing-tree launch separately. Test cross-VM state and denial where
applicable. Use owned short paths, preserve the free space floor and
never modify installed reference roots. Apply layered gates to host
changes and addon-specific verification to addon-only deliveries.
