# T499 S6–S8 mirror review plan

The owner extended T499 after [S5 acceptance](../evidence/t499-s5-consumers.md).
[Current](../../states/CURRENT.md) controls activation, one S at a time.
Start from NTVDM64 4ea64aacf, SoftPC 540adadc and XP SP1 a2f6d7c93.
Record any later baseline changes before comparing results. Keep builds,
inputs and acceptance independent. Record peer findings here for handoff.
Changes to either project's protected source follow its own approval rules.

## S6 — Reduce NTVDM64 DMA differences from XP

Reconcile [the eleven at_dma.c points](../evidence/t495-s17-p192-scope.csv)
with live callers. Recheck [port and VDD controls](../evidence/t495-s17-p60.md)
and [reverse transfers](../evidence/t495-s17-p148.md). Trace the floppy,
Sound Blaster and VDD paths separately. Verify actual transfers through
VDDRequestDMA before citing a high-channel consumer. An export or a direct
synthetic dma_request test alone cannot establish production use.

- Compare XP three-argument helpers against X12004, X12005, X11478,
  X12010 and X12011–X12014. Aim to restore seven points and reduce X12014
  to the guest-decrement and device-buffer-increment correction. Preserve
  the original controllers, forward WORD transfers and public VDD ABI.
- Evaluate X12007 independently. Exercise startup BLASTER D1 and D3,
  polling both address and count during playback. Distinguish configured
  channels from observed guest effects. Check X12006 and X12009 with
  default playback and transfers through offset zero and wrap.
- Report before and after XP points and lines, actual device regressions,
  lost capabilities and existing interface alternatives. Preserve negative
  controls for unsupported reverse WORD transfers. Explain any retained
  delta beyond the three-point target. Avoid unrelated VDD changes.

## S7 — Evaluate SoftPC CHAIN2 shortcuts

Compare the mode 0 L21_1 exit in sevid016 and mode 2 L21_69 exit in
sevid017 separately and together with XP rule calls. Keep local binding
and odd-tail correctness independent of the timing decision. Consult
[the NTVDM64 controls](../evidence/t495-s17-p182.md) and SoftPC's
M9 T105 scalar review. Check both 386 and 486 profiles.

Measure rule hits, frame times or redraw latency and output equivalence
in actual EGA games, scrolling and Windows 3.1 redraws. Identify workloads
that never enter the paths. Recommend XP calls where correctness holds
and meaningful guest benefit is absent. Require independent local evidence
before adopting either shortcut in NTVDM64.

## S8 — Measure SoftPC RAM transfer costs

Trace SoftPC's actual RAM paths before trying page-bounded copies. Compare
DOS sequential reads, image I/O, Windows 95/98 Setup copies and startup.
Measure time spent copying alongside end-to-end elapsed time. Use the
[S4 DOS comparison](../evidence/t499-s4-transfer.md) as a reference.
Reassess NTVDM64 X01101 on its own results, separating the incremental
21 lines from existing buffer ownership. Check page crossings, wrap,
short reads, permissions and unchanged ROM and video dispatch.

Keep XP behavior in SoftPC if no meaningful benefit is demonstrated.
Report an independent retain or restore decision for each project. Do
not infer startup speed from the DOS loop or import NTVDM64 lease handling.

## Evidence for S7 and S8

Use matched builds, inputs and settings, alternating repeated trials and
uninstrumented timing controls. Report raw samples, medians, variation,
absolute user-visible differences, code size and correctness. Distinguish
local timing from whole workloads. Record missing coverage explicitly.
For each site give a recommendation and the evidence that would change it.
