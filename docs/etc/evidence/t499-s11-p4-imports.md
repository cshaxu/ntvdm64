# T499 S11 P4 — XP-first necessity audit

Scope from ad28b1b50 (before T499) through [P3](t499-s11-p3-alignment.md)
at c75eb2689 and the final P4 tree. XP SP1 a2f6d7c93 remains the base.
SoftPC 18306b5d is read-only comparative evidence. No peer files are
build, acceptance or runtime inputs.

## Decision

A production difference requires restored behavior, a functional correction
or material performance evidence. Compare peer code only after that test.
Group-level failures establish the behavior at risk. They cannot prove
every edited line minimal. Reject the large scanout rewrite and the SAS
extension. Do not treat a passing aggregate suite as evidence for import.

Inventory excludes guest files and unsupported conditional arms. Count
additions plus deletions against XP including diagnostic anchors. The
opening totals are reconstructed from the P3 census and register deltas for
the changed sources. P3 and P4 use the host inventory tool directly.

| Revision | XP points | XP changed lines | Net points vs pre-T | Net lines vs pre-T |
| --- | ---: | ---: | ---: | ---: |
| Before T499 | 3077 | 33001 | 0 | 0 |
| S4 | 3077 | 33022 | 0 | +21 |
| S6 through S8 | 3070 | 32996 | -7 | -5 |
| S9 | 3069 | 33003 | -8 | +2 |
| S10 | 3076 | 33026 | -1 | +25 |
| S11 P1 | 3080 | 33067 | +3 | +66 |
| S11 P2 | 3084 | 33081 | +7 | +80 |
| S11 P3 | 3086 | 33084 | +9 | +83 |
| P4 first candidate, withdrawn | 3206 | 33789 | +129 | +788 |
| P4 second candidate, withdrawn | 3184 | 33557 | +107 | +556 |
| P4 final | 3102 | 33185 | +25 | +184 |

### Task-wide dispositions

- [S2](t499-s2-refresh.md) changes the addon. S1–S3 and S5 added no
  host mirror delta. Keep [S4](t499-s4-transfer.md) X01101. The real
  16 MiB DOS read median went from 440 to 110 ms. Retain preflight
  and original special-memory behavior. The P4 alternative added 7
  points and 64 lines for raw SAS copies. Only the direct loop was
  faster. It did not establish further product gains. Restore the
  complete S4 source and BIOS fixture. Keep the alias and A20 assertions
  which also passed against the S4 object.
- Keep [S6](t499-s6-dma.md) at four functional repairs. D1/D3 address
  and count reads otherwise stall, and real floppy DMA uses channel 2.
  Internal reverse WORD support stays retired. No physical floppy claim.
  [S7–S8](t499-s8-ram.md) added no mirror code. The CHAIN2 positive
  controls do not represent the measured zero-hit workloads.
- [S9](t499-s9-video7.md) and [S10](t499-s10-vga.md). Keep source-span
  and empty-rectangle fixes. Split output can submit zero height to a
  decrementing painter. A packed row at the end of the plane cannot
  read the next row. Restore XP X12477 since medium width is a multiple
  of eight. Retire X12474 and return X12435 to the T496 intensity check.
  The NT register writer updates the cache together with AC10. The stale
  cache control forced an unsubstantiated state. Restore the existing
  independent text-mask and graphics-intensity fixture. The XP background
  mask alone had a documented EDIT.COM failure, so keep that earlier fix.
  The c_bsic, c_main, keyboard, mixer anchor and DSP comment edits created
  no extra XP lines. Undoing the anchor consolidations would add points.
- [P1](t499-s11-mixer.md) and [P2](t499-s11-p2-midi.md). Keep level zero,
  master and mapper reopen handling. The previous device got FFFEFFFFh
  on mute, treated WinMM success as failure and lost explicit mute on
  reopen. The BIOS macro move merged points at zero line cost. P3
  retains the InPort empty byte at registered ports. Retire X12491.
  The original trace macro is empty in production.
- P4 retained groups and controls follow. No dynamic buffer, guest,
  snapshot or public ABI change. The provisional IHPE and nt_graph.c
  storage-class changes were also discarded.

## P4 point and file reconciliation

Against P3, production Git +48/-66 in 12 files. Against XP, add 19
points and retire 3 for a net +16 and +101 lines. No unresolved
exclusions. 858 byte-identical files. Unsupported directives unchanged.
Use the existing two mirror registers for IDs. All provisional point
numbers were discarded before assignment.

| File | P3 | P4 | IDs |
| --- | ---: | ---: | --- |
| c_main.c | 91 (+184/-31) | 92 (+190/-31) | X12492 |
| ppi.c | 4 (+4/-0) | 5 (+6/-0) | X12493 |
| ica.c | 64 (+73/-0) | 67 (+81/-1) | X12494–X12496 |
| timer.c | 60 (+60/-0) | 61 (+61/-1) | X12497 |
| gfx_updt.c | 84 (+84/-40) | 85 (+85/-41) | X12498 |
| nt_sb.h | 0 (+0/-0) | 1 (+2/-0) | X12499 |
| nt_cga.c | 16 (+22/-21) | 15 (+21/-20) | retire X12491 |
| nt_cpu.c | 2 (+2/-2) | 3 (+9/-2) | X12500 |
| nt_graph.c | 60 (+166/-14) | 59 (+164/-14) | retire X12474, X12435 |
| nt_sb.c | 0 (+0/-0) | 1 (+1/-1) | X12501 |
| nt_sbmid.c | 8 (+18/-4) | 17 (+39/-58) | X12502–X12510 |
| nt_vga.c | 11 (+29/-5) | 10 (+28/-4) | retire X12477 |

### Display

Only X12498 remains from the six proposed display imports. The text
updater calls remove_old_cursor with a five-argument painter. XP omitted
height. The callback observed invalid arguments (old control exit 36).
Pass one row, verify position, two bytes, height and a single paint
across two erase requests. This verifies the callback contract without
claiming a visible guest reproduction.

Withdraw the other 72 points and 302 lines from the second proposal.
Synthetic AC13, split, pitch and clipping probes found differences,
including 13 failed assertions when restoring coupled dirty logic.
They neither establish a failing NT application nor isolate a minimal
correction for every dispatch path. The big/huge tests had also forced
scales absent from normal NT launch. Preserve P3 multi-scale and stride
tests. Future adoption requires a concrete NT failure and an isolated
fix. SoftPC has independent port and output evidence in its T102 S4
rounds 107, 113 and 114. It should retain proven behavior and assess
uncovered variants against XP separately.

### MIDI, timer and interrupt controls

- MIDI. In the old parser 90 3C C0 01 emitted a truncated note before
  the program change. Only 0001C0 should survive. F8 between data bytes
  must arrive immediately. A reset between 90 3C and 7F must discard the
  partial note. In both profiles the old parser test exited 20 and the
  physical command test exited 109. Changing only the parser left DSP
  reset failing at 110. The paired change passed. Preserve the XP ring, backward move, F7 completion and running status.
  Correct the move distance, reverse wrap and submission timing. Test
  witnesses cover dispatch, not physical MIDI output or arbitrary long
  SysEx device timing.
- PIT2. A zero port 61h gate previously advanced from 1128 to 991.
  In each profile the isolated baseline, timer-only, PPI-only and paired
  changes failed 2, 1, 3 and 0 checks respectively. In the integrated
  run the initial counter stays at zero, an enabled counter advances
  from 1128 to 991 and disabling it preserves 991. Periods are
  0/1128/1128/0. The clock and speaker output are controlled.
- PIC. The producer completes its line transition during an HLT quick
  event. Before the fix, IF set with IRQ1 or cascaded IRQ9 withdrawn
  executed the DEAD sentinel. Each CPU passed 6/8 before and 8/8 after.
  Keep the master scan and consume just the hardware event through the
  NT atomic primitive. Clear before master poll acknowledgement because
  automatic EOI can post the next IRQ during acceptance. Restoring the
  old order alone gave BEEF instead of 3445 on the 386 IRQ4 control.
  A real IRQ7 returns 87h, distinct from empty 07h. Cover IF clear,
  live, reasserted and alternate lines. Controlled ordering does not
  exhaust every possible thread interleaving.

The 11 MIDI points cost 79 XP lines, including removals of the old
SysEx truncation branch. Realtime during F0 01 FA 02 F7 produced three
short messages and no long message. Now FA is sent once and F0 01 02 F7
completes. Ring-origin F8 and 90 3C F2 02 03 test the backward move and
cancellation of an incomplete note. The WinMM non-stream interface
[allows running status](https://learn.microsoft.com/en-us/windows/win32/api/mmeapi/nf-mmeapi-midioutshortmsg).
Retain XP omission and reserved-byte policy. The independently observed
F0 01 F7 short-message classification predates this work and remains open.
No physical synthesizer or complete SysEx coverage claim.

## Three-way re-audit

Compare 471 matched files with the same selected arms and grouping as
P3. Column order is identical / SoftPC only / NT only / differing
overlap. Include all unequal files and files with changed groups.
Unmatched groups increase from 384 to 391, across 47 to 48 files.
Do not spend XP differences to reduce this number. Keep NT atomic event,
WinMM and registration ownership local. The peer should verify automatic
EOI poll and interrupted MIDI against its own sinks.

| File | P3 | P4 |
| --- | --- | --- |
| base/ccpu386/c_bsic.c | 0/0/1/0 | 0/0/1/0 |
| base/ccpu386/c_main.c | 19/18/24/4 | 19/18/24/4 |
| base/ccpu386/c_page.c | 0/14/0/0 | 0/14/0/0 |
| base/ccpu386/c_tlb.c | 0/2/0/0 | 0/2/0/0 |
| base/ccpu386/ccpusas4.c | 9/5/4/1 | 9/5/4/1 |
| base/ccpu386/zfrsrvd.c | 1/1/2/0 | 1/1/2/0 |
| base/comms/com.c | 0/2/0/0 | 0/2/0/0 |
| base/comms/printer.c | 0/2/0/0 | 0/2/0/0 |
| base/cvidc/ev_glue.c | 0/1/2/0 | 0/1/2/0 |
| base/cvidc/vglfunc.c | 0/1/0/0 | 0/1/0/0 |
| base/disks/diskbios.c | 1/3/0/0 | 1/3/0/0 |
| base/disks/fdisk.c | 0/8/0/0 | 0/8/0/0 |
| base/disks/fla.c | 0/15/0/0 | 0/15/0/0 |
| base/inc/dma.h | 0/1/0/0 | 0/1/0/0 |
| base/inc/egaports.h | 0/1/0/0 | 0/1/0/0 |
| base/inc/fla.h | 0/1/0/0 | 0/1/0/0 |
| base/inc/ica.h | 0/1/0/0 | 0/1/0/0 |
| base/inc/mouse_io.h | 0/0/2/0 | 0/0/2/0 |
| base/inc/sas.h | 0/1/1/0 | 0/1/1/0 |
| base/inc/sndblst.h | 0/1/0/0 | 0/1/0/0 |
| base/inc/tape_io.h | 0/1/0/0 | 0/1/0/0 |
| base/inc/timeval.h | 0/0/1/0 | 0/0/1/0 |
| base/keymouse/keyba.c | 1/2/8/0 | 1/2/8/0 |
| base/keymouse/mouse.c | 1/3/0/0 | 1/3/0/0 |
| base/keymouse/ppi.c | 0/2/0/0 | 0/1/0/1 |
| base/system/at_dma.c | 4/1/0/0 | 4/1/0/0 |
| base/system/ica.c | 0/6/3/0 | 1/5/5/0 |
| base/system/timer.c | 0/3/0/0 | 1/2/0/0 |
| base/system/unexp_nt.c | 0/1/0/0 | 0/1/0/0 |
| base/video/gfx_updt.c | 33/55/0/0 | 34/54/0/0 |
| base/video/v7_video.c | 1/0/1/0 | 1/0/1/0 |
| base/video/vga_prts.c | 5/6/0/0 | 5/6/0/0 |
| base/video/video.c | 15/1/0/0 | 15/1/0/0 |
| host/inc/host_def.h | 0/1/2/0 | 0/1/2/0 |
| host/inc/nt_graph.h | 0/1/0/0 | 0/1/0/0 |
| host/inc/nt_sb.h | 0/2/0/0 | 0/2/1/0 |
| host/src/nt_cga.c | 6/1/0/2 | 5/2/0/2 |
| host/src/nt_ega.c | 0/7/0/0 | 0/7/0/0 |
| host/src/nt_graph.c | 6/1/14/1 | 4/2/14/2 |
| host/src/nt_keycd.c | 2/1/0/0 | 2/1/0/0 |
| host/src/nt_munge.c | 0/5/0/0 | 0/5/0/0 |
| host/src/nt_sb.c | 0/20/0/0 | 0/20/1/0 |
| host/src/nt_sbdsp.c | 22/43/3/8 | 22/43/3/8 |
| host/src/nt_sbfm.c | 0/2/1/0 | 0/2/1/0 |
| host/src/nt_sbmid.c | 0/33/7/1 | 0/29/9/5 |
| host/src/nt_sbmxr.c | 3/2/4/0 | 3/2/4/0 |
| host/src/nt_sound.c | 0/9/0/0 | 0/9/0/0 |
| host/src/nt_vga.c | 9/0/0/0 | 8/1/0/0 |

## Large delivery

[Final receipt](t499-s11-p4-results.json). Only ntvdm.exe changed input
digest. The first prototype failed to compile the extracted BIOS fixture
(C2371). After adding declarations the broad candidate passed Full.
Those temporary declarations and the SAS extension have both been
withdrawn. Neither earlier package qualifies the final tree.
The final cached build produced package A5356C8C-CF7A-457A-BE25-D93478BE729D.
Both profiles passed 1078 audited runs in total. Preparation
3028 ms, builds 259260 ms, execution
136233 ms and elapsed 316098 ms. The
216 cases outside the unit selection include
the eight IRQ integration variants per profile. All 16 passed separately
on unchanged CPU, PIC and IRQ fixture inputs. The final Full passed
38/38 gates in 961032 ms. This checkpoint covers
15 distinct production files touched since S10 including 12 in P4
(14 net after the trace restoration). Zero
production files since this Full. T499 S11 remains open.
