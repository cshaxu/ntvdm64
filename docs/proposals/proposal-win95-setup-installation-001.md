# Proposal — one Windows 95, 98 and Me Setup workflow

## Scope and status

[Closed after owner acceptance](../history/m0-t496-closure.md).
The owner confirmed completion of all manual acceptance, including S13.
The following plan and observations preserve the implementation history.

This follow-up extends the Windows 95 installation scope originally
delivered under T490. It does not reopen that work. The existing
[win95-setup package](../../tools/win95-setup/README.md) now owns both media
preparation and installed launch for 95 and 98. Extend that package to Me.
[S1 media preparation](../history/m0-t496-s1-closure.md) is closed. S4 P1/P2 were delivered early.
[S5](../history/m0-t496-s5-closure.md) is closed. [S6](../history/m0-t496-s6-closure.md) is closed.
[S7](../history/m0-t496-s7-closure.md) and
[S8](../history/m0-t496-s8-closure.md) are closed. [S9](../history/m0-t496-s9-closure.md) closed after cold boot. Only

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

### S6 — IOS and DOSMGR initialization (closed after P3)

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
3. **P3 — Integrated startup (closed).** The owner accepted P1/P2 evidence
   without repeating the isolated launches. The [closure](../history/m0-t496-s6-closure.md)
   records the narrower exit and unverified checks.

### S7 — VMM memory ownership and graphical kernel entry (closed)

- [P1](../etc/evidence/t496-s7-p1.md) preserved the DOS boundary page.
  Both Me layouts reached graphical Setup without a header rewrite.

### S8 — Disk space and paging reads (closed)

[P1](../etc/evidence/t496-s8-p1.md) supplied extended disk space.
[P2](../etc/evidence/t496-s8-p2.md) preserved the DOS file position across
paging reads. See the [closure](../history/m0-t496-s8-closure.md).

### S9 — First-boot input and display

[Closed](../history/m0-t496-s9-closure.md) after [P3](../etc/evidence/t496-s9-p3.md)
restored the loader memory contract. The recovery boot and subsequent cold
desktop verify input and display only. See S13 for manual fresh-install acceptance.

- **[P1 — Mouse routing](../etc/evidence/t496-s9-p1.md) verified.** Compare the installed driver and active [386Enh]
  mouse binding before hardware detection and after restart. In local
  build/t496-s8/p1, vga9 and vmd9 used the same VGA preparation. The latter
  changed only the initial mouse binding from *vmouse, msmouse.vxd to *vmd
  after snapshot capture. Identical KVM motion moved the pointer only in
  the latter. p2v95 and p2v98 already used *vmd on installed systems.
  Verify the earliest 95/98 setup states before inferring their defaults.
  Preserve custom drivers, unrelated entries and working configurations.
  Require motion and clicks before detection and after restart on all three.
- **[P2 — Display](../etc/evidence/t496-s9-p2.md) installed.** Trace VGA discovery, SETUPX and standard driver binding.
  Verify missing-only fallback against actual device IDs. Require a cold
  boot without recurring display prompts or manual file repair.

### S10 — Drive queries and direct disk warnings

The owner cancelled automatic restart before implementation. Continue
Setup by running WIN.CMD again on the same drive. Former S11 is admitted
as S10. The subsequent items move forward by one.

- P1 covers all three hard-disk warning sites in the XP SP1 host.
  Compare Me GRPCONV with 3.1 File Manager and 95/98 My Computer.
  Distinguish generic IOCTL dispatch, absolute reads/writes and volume
  open failures. Record each request before thread-local deduplication.
Closed after P1 by owner decision. Keep XP disk warnings and failure codes. Cancel P2 and P3. The diagnostic bypass is not a release change.

#### P1 investigation

XP SP1 object a2f6d7c93aa4f11efc51147566d5961c59a8ef89 already checks
the disk descriptor before the generic switch in demioctl.c. With no
descriptor a non-floppy can warn and return file not found. With a
descriptor the unsupported operation reaches invalid function. Mapped
directories suppress raw host access and the warning. The 0866h media
query returns before that check. COMPAT95's INT 21h JFT and version
handlers forward unrelated requests. The observed 440Dh requests reached
DEM. This does not prove every guest caller went through that driver.

In demdasd.c the missing-descriptor path returns drive not ready for
absolute I/O. XP allows a WOW task flag to suppress the warning.
A guest Windows desktop running inside a DOS VM has no equivalent task
identity. In nt_fdisk.c access denied while opening the volume can warn
independently. Sharing violations follow the separate retry path.
None of the three desktop runs reached the volume-open warning.

Local evidence under build/t496-s8/p1 uses separate private desktops,
copied Windows trees and diagnostic workers. The d10 runs identify
callers and the b10 runs log requests before warning suppression.
The test endpoint was the opened window, not a normal guest shutdown.

| Case | Evidence and outcome |
| --- | --- |
| d1031 / b1031 | 3.1 enhanced WINFILE queried 0860h then read sector zero, count one, on C/D/E/G/O/X/Y. Seven absolute warning calls, one dialog. Ignore allowed enumeration. |
| d1095 / b1095 | 95 My Computer opened twice without a dialog. Twelve additional 0866h requests on D/E/G/O/X/Y, no 0872h or absolute access. This does not settle 95 Setup. |
| d1098 / b1098 | 98 My Computer issued 0872h on all seven drives. Mapped C did not warn. The other six reached the generic warning site. After Ignore the window listed the drives. |
| disktr11 / disktr14 | Me GRPCONV reached the same generic warning. Early invalid function allowed progress to RunOnceEx. |
| c1098 | 98 My Computer listed drives without intervention or a disk warning in the diag14 invalid-function control. This diagnostic build also has exception tracing. |

The owner reached the Me desktop on O:/drivecme. Retire the planned
first-login investigation. The historical DLIMPORT observation remains
in the S9 record and is not a confirmed defect on this installation.

### S11 — DOS virtual machine and A20

Admit the former S12 as an investigation. Start with an isolated copy
of O:/drivecme in host-command mode. From the Me MS-DOS prompt launch
O:/WINNT/EDIT.EXE and O:/WINNT/EDIT.COM separately in a window and
full screen. Confirm visible entry, exit and another command in the same
prompt. Distinguish application behavior from an A20 alias test.
No memory changes without a demonstrated defect.

#### P1 Me desktop results

Local records are under build/t496-s8/p1. Each run copied O:/drivecme
to a fresh stage, mapped it to C, ran the installed PATCH/WIN.CMD with
DOSONLY=0 and dismissed the display setup prompt without changing the
driver. EDIT targets were O:/WINNT/EDIT.EXE and O:/WINNT/EDIT.COM.
The local O:/WINNT host manifest did not match its binaries. Use the
frozen release host set 5D3E8A80-FD08-48E8-AF58-8A14E1DB0582 as the
comparison input. Each stage has its own identity in components.json.

- me11b, me11c and me11e exited 255 before a prompt via COMMAND.COM,
  the installed MS-DOS PIF copied byte for byte and the same PIF with
  only PfW386Flags bit 3 cleared. All four release editor cases blocked.
  me11d used the older diag14 worker. Its events.txt shows page faults,
  a double fault, another page fault, CPU reset and host termination.
- s11pg re-linked a diagnostic worker from the build cache. The only
  experimental source edit guarded the 20-bit mask assignment in
  c_sas_enable_20_bit_wrapping with !c_getPG(). This comparison does
  not prove correct virtual A20 state, or identical cached inputs.
  Do not ship this experiment. Both prompts also printed Bad command
  or file name at startup before accepting commands.
- me11f window-exe.png and con.console.txt show the host editor and
  wexe-ok at C:/WINDOWS. window-com.png shows the DOS editor. After
  exit the window stayed gray. The console executed wcom-ok in the
  physical stage directory instead of the guest drive.
- me11h reproduced with the DOS editor alone. onlyexit.png and
  onlyecho.png show the stale view. Switching to full screen exposed
  only-ok in afteralt.console.txt. Switching back restored the window
  with the same host path in backview.png. EXIT returned to Explorer.
- me11g full-exe, fexeok, full-com and fcomcheck console snapshots
  show both editors and command execution after each. Only EDIT.COM
  changed the prompt to the physical staging path. EXIT returned to
  Explorer in enddesk.png. Test workers retired after observation.

The original prompt reset was addressed in ce608f696 by sharing the
HIMEM entry, without the experimental CPU change. The owner and the
subsequent Me copies reached the prompt. Keep the drive identity,
window redraw and startup message findings separate.

#### P5 — Duplicate mouse pointers in windowed DOS

The owner reported a DOS block and occasional extra Windows arrow in
both editors. Compare the Windows pointer with INT 33h drawing without
changing the text insertion caret. Keep mouse events working in both
window and full screen and restore the prior show count on exit.

Local evidence under build/t496-s8/p1 uses two private O:/drivecme
copies and the same 13 O:/WINNT components with isolated identities.
The input manifest had stale hashes. Only the test copy was re-indexed.
Both runs encountered an Explorer RPCRT4 error before the editor test.
This limits generalization to a clean desktop.

- m11c uses installed MLTITASK.386. In m11d only the call to
  mouse_pointer_acquire was omitted in a scratch build. The INT 33h
  callback and snapshot suspend/resume were unchanged.
- In EDIT.EXE the matched pathB2 frames have an arrow at (310,284).
  Only m11c contains a 6 by 8 gray block at (282,376). The same block
  remains when the arrow moves. The text caret blinks independently.
  This implicates the borrowed cursor but does not justify removing
  acquisition in full screen.
- EDIT.COM motion, dragging and full-screen return did not reproduce
  the reported duplicate reliably. No second moving arrow was verified
  in captured guest frames. Those frames cannot exclude a host pointer.
  After the transition the desktop outside the DOS window also showed
  redraw differences. Keep both issues open. No driver was published.

[P5 delivery](../etc/evidence/t496-s11-p5.md) supersedes the initial
drawing investigation. The Me DOS block is addressed at the V86 mouse
boundary. Independent desktop repaint and Explorer issues are outside P5.

[P6 delivery](../etc/evidence/t496-s11-p6.md) covers direct Win16 long-name opens during Me hardware installation.

#### P7 — Mouse position and IRQ9 ownership

[P7 evidence](../etc/evidence/t496-s11-p7.md) covers the desktop pointer jump repair. Keep pending INT33 reset
and positioning ahead of relative movement. Let the display owner receive
IRQ9 only where the guest has no existing mouse provider. Cover the two
VMs, display switches, retirement, shutdown and existing-provider paths.
Use cached build, publication, all units, Full and isolated guest checks.
Do not change original guest files. [P2 to P4](../etc/evidence/t496-s11-p234.md) shipped together with Medium verification.

#### P8 — Restore the original INSIGNIA interface and supply VMD

[P8](../etc/evidence/t496-s11-p8.md) supersedes the P5/P7 addon fallback.
Retain the independent host coordinate fix and test. Supply missing VMD
through Setup and verify windowed and full-screen mouse input on five guests.

#### Closure — S11

Owner closed S11 after P1–P8. The shared HIMEM entry fixed Me DOS
startup. P2–P4 repaired directory identity, redraw and command search.
P7 records 1,068 unit cases and 38/38 cumulative Full gates on its host;
P2–P4 have their own Medium results. Final addon-only P8 used targeted
verification, restored INSIGNIA and supplied missing VMD. These runs
do not constitute a fresh three-system installation or a new combined
Full. No experimental A20 mask shipped. The Win3.0 selection symptom
observed during P8 is transferred below.

### S12 — Windowed Windows 3.0 DOS editor investigation

P1: reproduce slow host EDIT.EXE interaction and the DOS pointer shadow
with DOSONLY=0, 386 enhanced mode. Compare windowed and full screen,
Win3.1 and the installed driver and PIF settings. Distinguish guest
selection, mouse ownership and display latency. Use isolated copies,
preserve original installations and record evidence before proposing fixes.

#### P1 observations — isolated prompt

Local runs under build/t496-s8/p1/s12a through s12e used the P234 runtime
whose ntvdm.exe matched O:/WINNT (SHA256 prefix 5FF2214C7BF6). O:/ewin30
was absent. O:/assets/ewin30 is installation media. Copies of O:/W30
and O:/W31 ran their PATCH/WIN.CMD, host commands and enhanced mode.
The copy auto-opened COMMAND.COM and switched to windowed mode before
launching O:/WINNT/EDIT.EXE. These are test input and surface samples,
not physical mouse or internal application timings.

- s12a: ten x keys were visible in the first full-screen console sample
  171 ms after input. Back in a window wd10.bmp was unchanged at 3947 ms;
  wd11.bmp showed all ten at 4363 ms. File click entered Select COMMAND.
- s12b: W31 on the same host with matching INSIGNIA and MLTITASK images
  showed all ten by the second sample (498 ms) and opened File.
- s12c: WindowUpdateTime=20 still showed stale text after 4.7 seconds.
  s12d: original VGA.DRV and VGA.GR3 instead of the Video Seven pair
  still took seconds and selected text. Both used the original *vddvga.
- s12e: omit only mouse_pointer_acquire in the diagnostic MLTITASK
  (noshow11). Selection and delayed display persisted. wd1 still showed
  the launch command, so do not interpret this as steady-state typing.
  The green upper-left artifact seen on initial s12a entry was absent,
  but also disappeared on the unmodified full-screen round trip. No
  definitive attribution of a moving shadow to that call.

All five stage cleanup records are true. Two external retirement helpers
reported errors while their owning runners cleaned up; both runners exited
zero and both directories were independently confirmed absent. No release
or installed profile was changed. Next isolate host input consumption,
the VM text copy and the original Windows grabber repaint on one timeline.

#### P1 causal checks — window refresh and pointer ownership

Local evidence under build/t496-s8/p1/s12f through s12p uses diagnostic
workers linked from cached objects. This is causal evidence, not release
acceptance. Each copy has its own components.json, timing and frames.

- s12f/g trace input, screen posts, guest BOP 13/14 and acknowledgement.
  s12h/i additionally read the virtual B800 text row at acknowledgement.
  W30 had ten x characters at tick 101436500 but wd12 was still blank at
  101441463. W31 had ten at 101463531 and showed them by 101463727.
  Plain W30 COMMAND echoed ten by its second sample (s12j).
- MLTITASK command_apply_work applies the cells and returns to
  Wait_Semaphore. The installed W30 WIN386.EXE VDDVGA references its
  WindowUpdateTime value at LE-relative file offset 0x241d, with a
  separate 100 ms branch, and calls Set_VM_Time_Out at 0x2436.
  SYSINI3.TXT specifies a default of 50 ms. It counts VM execution.
  In s12m the first and last key publications spanned 1438 ms of wall
  time but Get_VM_Exec_Time advanced from 10357 to 10369. In s12n
  W31 advanced 24670 to 25705 over 1500 ms. W30 slowlog.txt and y
  frames show batches ending at VM times 10417 and 10466 about eight
  real seconds apart. The different rate explains the long stale frame.
- BLOCK_POLL (s12k) and WindowUpdateTime=1 (s12o) did not reliably cure
  this. In s12l allowing bounded VM execution after each acknowledgement
  produced all ten by the second sample, 558 ms after guest readback.
  Do not ship that diagnostic loop. Investigate an event-driven window
  update while keeping the counted wait and full-screen behavior.
- The installed W30 VMD has the INT 2F 1607h BX=12 state query at
  LE-relative file offset 0x14d7 (AX immediate), CX=0. W31 also has a
  CX=1 callback query (0x14d1). s12h/i recorded only CX=0 on W30.
  W31 obtained the callback, disabled DOS drawing and forwarded clicks
  via operation 19. W30 instead entered Select COMMAND.
- s12p recorded 12 EGA cursor draws at (0,0) with guest BIOS mode 3.
  mouse_io.c cursor_display takes the mixed graphics/text path when
  cursor_EM_disabled is clear. The top-left 8 by 20 pixels had zero
  green excess pixels before EDIT and 36 after entry and movement
  (G > R + 50). Omitting mouse_pointer_acquire in s12e removed the
  artifact but did not forward clicks. Distinguish suppression from
  button delivery. No evidence to change the original guest or XP mirror.
- All eleven runners exited zero, cleanup.txt true, stage paths absent.
  Some separate retirement helpers reported failure during runner cleanup.
  No production edits or publication. The investigation remained open at this checkpoint.

#### P1 extension — Win95 windowed EDIT.EXE

Isolated copies of O:/w95c, DOSONLY=0, Explorer with a private startup
copy of the installed PIF. Local evidence under build/t496-s8/p1/.
After ten x keys, send twelve individual y keys, waiting 650 ms after
each key release before taking a frame. Count characters in the first row.

- w95time1 used DOSPRMPT.PIF and installed drivers. Six of twelve frames
  were behind. Discard w95time2 because startup logging altered timing.
- w95time3 used the Start Menu Programs MS-DOS shortcut with timing
  instrumentation. Nine of twelve frames were behind. For six subsequent
  single x keys, lags.txt and latlog.txt show input to B800 readback
  58/48/59/48/63/98 ms and to first visible sample
  1767/812/691/1862/1108/1419 ms. Sampling includes capture overhead.
  VM execution advanced 52 ms over 8125 ms between first and last readback.
  Switching that same editor to full screen showed ten more keys by
  the first console sample, 156 ms after the input loop. Text survived
  the return to windowed mode.
- w95time4 allowed bounded execution after acknowledgements with the same
  shortcut. Zero of twelve frames lagged. Six single-key samples took
  510/677/685/742/669/709 ms. Extra execution helps but leaves substantial
  latency. Do not ship the busy loop or assume Win95 uses the W30 timeout.
  Investigate notification of pending window updates at the MLTITASK
  work-to-semaphore transition. No mouse conclusion from keyboard timings.
- All four cleanup.txt results true, private stage paths absent. No
  product or original installation changes. The investigation remained open at this checkpoint.

#### P1 timing control — why Win3.1 differs

Local build/t496-s8/p1/clockB30, clockB31 and clockB95 are independent
W30, W31 and w95c copies. Discard clock30/31/95 (the first diagnostic
incorrectly reused EBX after host notification). The corrected diagnostic
reloaded the VM handle. All six temporary stage paths were removed.

After command_apply_work acknowledged each screen write, schedule a
50 ms VM timer and a 250 ms global timer without polling. In events.txt,
7777 logs VM time at acknowledgement, 7778 system VM time, 7780 VM
timeout, 7781 flags and 7782 VM time at global timeout. Two separated x
keypresses, k/r sample times and text pixels, milliseconds from readback:

| guest | VM timer wall delay | global timer wall delay | VM advance by global sample | first visible sample |
| --- | --- | --- | --- | --- |
| W30 | 10437 / 12296 | 343 / 375 | 0 / 3 | still absent at 3832 / 2688 |
| W31 | 78 / 94 | 359 / 359 | 260 / 259 | 356 / 354 |
| W95 | 14188 / 6672 | 250 / 234 | 1 / 1 | 2171 / 1503 |

WIN386.EXE SHA256 prefixes EFBCBDDB561F and 6006860AE100. VMM service
0x27 enters at file offsets 0xe35c and 0x129d8 respectively. W30 sets
the VM blocked bit at 0xe3db. W31 checks for other runnable VMs at
0x137a4 and can wait via 0x12ac7 without setting that bit at 0x12aa7.
Both global samples recorded W30 0x4400 and W31 0x4000. This supports
the idle scheduling explanation without tracing each branch. W31
V7VDD.386 (909A5E6C313D) also uses Set_VM_Time_Out at 0x2036.

W95 media VDD.VXD (D1E923AB0DF2) has a 5 ms VM timer at 0xf98f and
another variable delay at 0x110cc. No claim that this exact media file
or either specific branch was observed in installed VMM32.VXD.
W95 pixels preceded both 50 ms callbacks. Shared VM time starvation
does not imply identical repaint thresholds. No production change.

#### P1 Win95 follow-up — installed VDD timer identified

Used a private w95c copy with the installed VMM32.VXD and MLTITASK.386
unchanged (SHA256 prefixes 2E88D5D2FA6A and 8E6E82AEB5E6). A local
diagnostic CCPU logged the VDD timer setup instruction, delay, display
context and callback entry. Evidence in build/t496-s8/p1/vddtest1/
(late.txt, lags.txt, frames.txt, tap*.bmp). The runner exited 0 and
removed its private stage. No original installation or product edits.

All 16 single x inputs in windowed O:/WINNT/EDIT.EXE followed this order:

1. C025172A loads callback C0252DA0 with EAX=5 for Set_VM_Time_Out.
2. B800 readback confirms the next x, followed by host acknowledgement.
3. C0252DA0 executes for the same display context C4D9F20C and DOS VM
   3302097128 as the application BOPs.
4. C0252E67 sets up the subsequent variable 50 or 200 ms timeout.
5. Window sampling first sees the new x.

The two setup sites are -0x1676 and +0xc7 from the callback, matching
media VDD.VXD offsets 0xf98a and 0x110c7 relative to 0x11000. Both
use VMM service 0x3d. The 5 ms path calls the previous timer cancellation
routine before scheduling. Two extra callback/rearm pairs occurred
between the two input series, outside the 16 measured intervals.

Milliseconds per input (first 6 and next 10, based on host ticks):

- Input to B800: 61 42 106 46 38 52 / 59 40 77 70 51 42 54 27 25 63
- B800 to callback: 0 875 1078 265 422 16 / 0 531 656 375 688 1625 1094 1063 687 610
- Callback to first positive sample: 507 563 431 491 352 474 / 259 302 386 532 390 337 496 451 383 442

For key 12 the 5 ms request was at 103852593, B800 at 103852625,
callback at 103854250, subsequent 200 ms request at the same tick,
and visible by 103854587. Zero deltas indicate equal tick readings.
The long variable wait precedes the callback. Later delivery and capture
also cost time and have not been individually attributed.

#### P1 window update experiments (isolated only)

At command_apply_work after a successful screen apply and mouse resume,
ask SHELL_PostMessage (17h service 2) to send the VM's display update
041Ah, preserving the apply result and existing host acknowledgement.
This matches the message used by WIN386.EXE, V7VDD.386 and VDD.VXD.
The addon has no completion state. The direct candidate passes null
callback and reference data. It leaves the guest timer, semaphore and
screen renderer intact. An earlier extra VM event also worked but was
unnecessary. No production files or installed copies were changed.

Local evidence under build/t496-s8/p1, notify2/mltitask.asm and
MLTITASK.386 (SHA256 E73C6D396A2ADFF292658D1D619F3131106F68B9B49E7E761E52C680007CAECC).
Times are from input injection to first positive window pixel sample,
including capture overhead. Each Win95 comparison uses a w95c copy.

| Win95 host | inputs per driver | original median / worst ms | direct median / worst ms |
| --- | ---: | ---: | ---: |
| diagnostic vddtest1 / nfy2w95 | 16 | 1105 / 2004 | 408 / 560 |
| uninstrumented S11 p234 nfyab0w95 / nfyab1w95 | 16 | 1088 / >3822 | 518 / 586 |

The uninstrumented original key 13 was still missing at 3822 ms.
settled.bmp confirms it appeared before resuming at key 14. The median
does not depend on the exact censored value. A further 16-key burst
reached column 33 on both, sampled 634 vs 172 ms after injection ended.
In the diagnostic candidate the first observed VDD callback after video
memory update was within 62 ms on all 16 trials, down from up to 1625 ms.
This does not establish a new timer interval or a hard latency bound.

Six inputs each on nfy2w30, nfy2w31 and nfy2pw98 gave medians 407, 430.5
and 285.5 ms. Win3.1 control nfy0w31 was 404.5 ms. No speedup claimed
there. The Win98 trial used Program Manager. All four candidates switched
to full screen and back, retained typed text and exited to the prompt.
The old Me setup snapshot failed before EDIT, so Me remains unverified.
All nfy private stages were removed. The investigation remained open at this checkpoint.

#### P1 delivery — windowed text refresh

The owner approved the direct candidate. The published mltitask.386
matches the E73C6D39 candidate above byte for byte. The instruction
test checks target VM, update message, null callback and data, one
post on success, none on failure, stack and original result at ACK.

Large delivery with afaed7a22 host inputs. Cached host and addon builds
passed. The transaction verified 28 addon images. Only mltitask.386 and
its manifest entry changed in assets/release. O:/WINNT was reserved.
No guest or XP mirror changes. Records under build/t496-s12-p1:

- units/checkpoint.json records 1068 passes across SPC486 and SPC386.
  Preparation 21124 ms, cached build 126931 ms, execution 122003 ms,
  elapsed 222681 ms with overlap.
- full/completed-gates.json records 35 passes and one FATCMP95 Win95
  observer timeout at 90 seconds. The guest-lfn gate did not start.
  retry/completed-gates.json records both passes without changing
  code or timeout. Together they cover 37 gates. Both runtime manifests
  hash to 7B26E745EC1A936A90A35D2FDC22BF806D6B2B1EDC08E02CAF8986881EC1FF76.
- Private Win95 input used W95C with Explorer Tips disabled and the new
  driver. The desktop gate passed fullscreen round trip and audio with
  accepted exit 1. The cause of the separate timeout remains unknown.

The [S12 closure audit](../history/m0-t496-s12-closure.md) closes the investigation and refresh delivery. The Win3.0 pointer symptom remains a documented limitation.

### S13 — Fresh installation, cold boot and release acceptance (owner accepted manually)

- Use the same final release for three independent installations starting at
  APPLY, through SETUP, deployment, installed WIN.CMD and each manual restart.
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
