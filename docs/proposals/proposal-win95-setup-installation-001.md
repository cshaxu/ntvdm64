# Proposal — one Windows 95, 98 and Me Setup workflow

## Scope and status

This follow-up extends the Windows 95 installation scope originally
delivered under T490. It does not reopen that work. The existing
[win95-setup package](../../tools/win95-setup/README.md) now owns both media
preparation and installed launch for 95 and 98. Extend that package to Me.
[S1 media preparation](../history/m0-t496-s1-closure.md) is closed. S4 P1/P2 were delivered early.
[S5](../history/m0-t496-s5-closure.md) is closed. [S6](../history/m0-t496-s6-closure.md) reopened at P2.
S7 awaits S6 acceptance. Only
[Current](../states/CURRENT.md) admits work.

Use one set of scripts, released addons and user prompts. Resolve differences
from actual media metadata, system contracts and supported services. Do not
select behavior by directory name, fixed CAB number, local drive, or a user
choice of OS version. Preserve the working 95 and 98 paths. Keep source media
immutable, modify only recoverable copies under the
[source policy](../etc/operations/policy/source-policy.md), and leave original
guest instructions and the shared host installation untouched. Keep the tools
in their existing directory and addon releases in assets/release. No separate
Setup ZIP, extra installer, new mapping configuration or per-OS driver set.

## Research checkpoint

The isolated Chinese Me experiment reached a cold desktop, ran Calculator
and reached the safe power-off screen. It used temporary driver and script
changes, manual CAB restoration and dismissal of display prompts. The disk
query experiment began after the first registration pass. This is feasibility
evidence only. Recheck against the admitted baseline. Local leads under
`build/t495-me-first` include `stage2ao/notes.txt`, the AP/AQ fault logs,
`stage2ar/research.txt` and the AS cold-boot captures. No stage may require
those local files to reproduce the result.

## Proposed stages in installation order

### S1 — APPLY.CMD and UNAPPLY.CMD, prepare and recover the media

- Trace APPLY through PREPARE-CABS.CMD, CAB, INI and WINLOGO. Inventory all
  cabinets read-only before writing. Resolve every MOUSE.DRV and XP COMMAND.COM
  replacement and its actual installation metadata across continuations.
  Preserve unrelated members, catalogues, checksums and compressed streams.
- Reconcile the observed BASE2.CAB rollback with the actual LAYOUT and PREDRV
  consumers. The experiment restored the original while CABNEW.TXT still
  recorded modified bytes. Determine which metadata Setup validates before
  changing the rule. Never add a filename exception or disable validation.
- Preserve authentic artwork when supported. Allow absence of supported
  artwork through deployment and launch. Distinguish absence from corrupt or
  conflicting recognized inputs.
- **Exit** — apply to clean copies of all three media, verify payload bytes,
  final hashes and backups of changed files only. Test conflicting inputs,
  interrupted operations, changed backups, UNAPPLY byte recovery and reapply.
  Carry the prepared copies into S2 without manual repairs.

### S2 — Media PATCH/SETUP.CMD, first-stage file copy

- Reuse the parent media path, /IS, original Setup, FATCMP95 and existing drive
  provider. Keep setup-time memory and installed-launch memory independent.
  Trace text and graphical Setup through hardware selection and file copy.
- **Exit** — each system reaches the first restart boundary on a clean target.
  Verify copied files, applicable install logs, pending WININIT work and
  original media hashes. A returned launcher alone is insufficient. Check
  cancellation and incomplete targets before allowing deployment.

### S3 — SETUP.CMD return and installed WINDOWS/PATCH deployment

- Validate the user-selected host Windows directory and guest-visible path,
  including a mapped non-default drive. Keep one handoff inside SETUP.CMD.
  Deploy the matching SYS, VxD, DLL, launcher and tools together. Treat LOGO.SYS
  consistently with S1. Preserve unrelated files and recover failed copies.
- **Exit** — compare installed payloads to the selected release and media,
  verify missing inputs, wrong target, repeated deployment and rollback.
  Preserve a pre-boot checkpoint for each system. Later driver changes must
  be restaged through this workflow for final acceptance.

### S4 — Installed WIN.CMD, startup identity and initial memory budget

- Trace SYSTEM.CB, country/code page, CONFIG.NT, AUTOEXEC.NT, WIN.PIF and
  NLSSET through pending WININIT and ordinary WIN.COM launch. Establish the
  DOS contract before the first version query. Reconcile COMPAT95 startup
  version tables, actual-version queries and later console-agent notifications.
  Preserve the native COMMAND behavior and distinguish 7.00, 7.10 and 8.00
  when required by the actual consumer.
- Owner-directed work pulled forward. P1 (d63ddfdb8) sets installed WIN.CMD
  to 49152 KiB for all three systems without changing XP defaults. No P1
  runtime test was requested. Measure effective memory during system acceptance.
- P2 selects the three bootstrap SETVER entries from the installed W3/W4
  header before WININIT. Later agents use INT 2Fh/1605h. The compat95-version
  gate passed 45 checks in nine isolated DOS sessions including truncated
  and unknown headers. The instruction fixture covered agent reset and
  register preservation. These checks do not close the desktop launch gate.
  A separate run using copies of installed 4.00 W4, 4.10 W4 and 4.90 W3/W4
  files passed 25 checks in five DOS sessions with the released driver.
  The executables in this check are version probes under the selected names.
- **Exit** — record actual version replies, memory and startup sequence for
  initial and subsequent launches. Isolate any next XMS failure from version
  rejection. No manual PIF edits.

### S5 — XMS services and V86MMGR startup

S5 closed after P4. S6 carries integrated Me verification.

1. **P1 — Verify the provider.** Follow the entry returned through INT 2Fh
   4300h/4310h from the installed startup profile to HIMEM and the existing
   XMS allocator. Record native 08h/09h and 88h/89h results, the entry
   convention expected by V86MMGR, free memory and the source of the highest
   physical address. A 49152 KiB PIF request alone cannot establish that
   address. Reproduce the first rejected operation on the released driver.
2. **P2 — Provide missing services.** Keep working native functions. If
   necessary, extend COMPAT95.SYS to translate only representable requests
   to the same allocator. Preserve the register and error contracts, reject
   overflow before conversion and retain native handle ownership. No second
   allocator, guest edits, fixed physical ceiling or OS-name dispatch.
3. **P3 — Verify startup.** Exercise native and fallback paths, memory
   exhaustion, out-of-range requests, allocation, release and reuse. Use
   isolated installed copies to verify Me passes the XMS initialization
   point and that 95 and 98 still launch. Record the first downstream
   failure separately. S6 covers IOS and DOSMGR.

4. **P4 — Restore Win98 startup at 48 MiB.** Delivered the
   [LFNCMP95 client-frame correction](../etc/evidence/t496-s5-xms.md).
   Both installed 95 and 98 controls reached their desktops. Keep the
   common memory request and validate Me separately after IOS.

Read the host XMS dispatch and block providers for evidence. Target zero
XP mirror changes. Report any required mirror cost before implementation
under the applicable approval rules. Record driver hashes, register results,
measured memory, launch evidence and remaining installation gates.
- **Exit** — exercise native and fallback paths, exhaustion and out-of-range
  requests. Verify the original V86MMGR progresses without a fabricated
  maximum address or a second allocator.

### S6 — IOS and DOSMGR initialization (reopened at P2)

1. **P1 — IOS.** [Delivered](../etc/evidence/t496-s6-ios.md) after S5 closure at 169f6bc0f.
   The Me real-mode check in build/t495-me-first/iosrc.txt requests
   INT 2Fh AH=13h and compares offsets at 0070:00B4 and 0070:0106
   before restoring the returned pair on either branch. The previous COMPAT95
   exchanged 00B4 and 00B0. The [earlier layout study](../etc/evidence/win95-ios-tsr-external-study.md)
   identifies 0106 as NTDOS keyboard data. The S5 experimental exchange
   reached the later DOSMGR check. It cannot ship as a temporary write
   followed by blind restoration on the next call.

   Trace the live consumers of both pointers and keyboard bytes before
   selecting the implementation. Prefer a single authoritative disk
   vector pair in COMPAT95. Check whether the conflicting storage can
   be separated while keeping the native keyboard contract intact.
   No OS or magic probe-value dispatch, guest edits or new allocator.
   Review IOSCMP95 separately for any actual dependency. Require
   paired exchange, failure, interruption, unrelated calls and keyboard
   preservation in the machine fixture. Verify isolated 95, 98 and Me
   at 48 MiB. Record the next Me boundary separately from IOS acceptance.
2. **P2 — DOSMGR.** [Verified](../etc/evidence/t496-s6-dosmgr.md) on 95, 98 and Me. In PDBCMP95 validate the real DOSMGR registration and destination semantics.
  The observed instruction distances of 35h and 2Ah differ. Do not substitute
  one constant for the other or accept an ambiguous match.
3. **P3 — Integrated startup (admitted).** Pin one released host and the
   P1/P2 drivers on isolated 95, 98 and Me copies at 48 MiB. Verify IOS,
   DOSMGR and V86MMGR initialization, keyboard input, disk access and DOS
   handle use. Distinguish pre-Windows probes from protected-mode results.
   Require desktop witnesses on 95 and 98. On Me capture the first failing
   operation after initialization and compare it with the P2 KRNL386 halt.
   The message alone does not establish a memory shortage or a 4Ah failure.
   Keep memory ownership repair in S7. Do not change guest files or add
   version-specific workarounds.
- **Exit** — verify device readiness, keyboard, disk and DOS handle behavior
  on all three systems. Reject incompatible layouts before partial changes.

### S7 — VMM memory ownership and graphical kernel entry

- Find the first divergence between the DOS-owned physical MCB and its paged
  view before resize 4Ah fails with error 7. Compare with and without SMARTDRV,
  track page ownership, video mapping and the actual CPU/SAS translation.
  Correct the responsible layer only after establishing the fault.
- **Exit** — reach graphical Setup with intact memory chains across different
  layouts. Remove the diagnostic header save/restore. No fixed segment,
  guessed text pattern or assertion suppression. Report any proposed XP mirror
  cost before implementation under the applicable approval rules.

### S8 — Disk space and paths before component registration

- Supply extended DOS 7303h where required through the existing LFN and
  mapped filesystem providers. Check the 44-byte result, units, capacity,
  directory semantics, invalid drives, inaccessible paths and legitimate
  errors. Traditional 36h geometry is limited. Verify the need for a wider
  provider before adding any export. Preserve working native service paths.
- **Exit** — run before the first registration pass. Compare with the observed
  REGSVR32 and Explorer failures in the Wininet disk-space path. Test mapped
  and native drives and large volumes without patching KERNEL32 or Wininet.

### S9 — Device configuration, registration and localized first login

- Resume from clean pre-boot copies with the complete driver set. Trace VGA
  discovery, standard driver installation and persistence. Resolve the SETUPX
  failure and recurring display prompt without dismissing them automatically.
- Check RunOnce results for dssbase, rsabase, dssenh, rsaenh and shell32.
  Determine what still fails after S8. Trace the first incorrect conversion
  in Setup, registry, file names and UI resources. Verify actual localized
  names, titles and menus, including a second locale where available.
- **Exit** — finish registration and required restarts without manual file
  repair, display prompts or unexplained failures. Verify readable localized
  UI and actual on-disk names. Record any unavailable test configuration.

### S10 — Fresh installation, cold boot and release acceptance

- Use the same final release for three independent installations starting at
  APPLY, through SETUP, deployment, installed WIN.CMD and every restart.
  Record exact media identities and supported editions. No inherited disks,
  diagnostic drivers, manual substitutions or reused installation verdicts.
- **Exit** — verify desktop and Start menu interaction, keyboard and mouse,
  an actual application calculation and exit, DOS prompt, long names, mapped
  storage, shutdown and another cold boot. Distinguish guest safe power-off
  from host process exit. Check logs, recovery, reapplication and cleanup of
  owned copies. Keep screenshots and hashes without installation keys.
  Update the shared guide and automated integration coverage.

## Delivery discipline

Stages follow the first consumer of each capability. If a later gate exposes
an earlier defect, correct it there and repeat affected downstream checks.
Each stage records inputs, changed files, observed results and unresolved
boundaries under the [execution rules](../rules/EXECUTION.md). Use targeted
checks for tool and addon changes. Apply the required build, publication and
regression gates for affected host components. Report mirror deltas separately
from addon work. A desktop screenshot alone cannot establish acceptance.
