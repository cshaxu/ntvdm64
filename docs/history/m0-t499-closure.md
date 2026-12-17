# M0 T499 closure

Closed by owner direction after S11. No successor admitted. The
[original scope](m0-t499-proposal-w9xfat-volume-refresh-001.md) and
[mirror extension](../etc/operations/t499-mirror-reviews.md) describe the
work admitted during this task.

## Results and limits

- S1–S2. On a 1032-entry input W9XFAT reduced lookup comparisons from
  533028 to 1086 and copied bytes from 9887376 to 582612. All 132 paired
  statuses and output checksums matched. Live directory checks remain.
  The private MBR and VBR are independent of full FAT reconstruction.
  S5 verified LBA 0 and 63 on the Me layout. LBA 64 still fails when
  the directory exceeds FAT16 capacity. The owner excluded capacity
  expansion. No physical drive access or general boot speed claim.
- S3–S5. The measured W9XLFN open cost was dominated by host CreateFileW.
  Retain that provider. Transfer ordinary RAM by page after preflight,
  preserving SAS for special memory. The 16 MiB DOS read loop median
  dropped from 440 to 110 ms. S4 also isolated the worker change with
  identical other inputs. The Windows 95, 98 and Me checks used private
  installed systems and separate Setup runs to the graphical welcome
  screen. They do not establish unattended installation or restart.
- S6–S10. Retain the public DMA interface and the Sound Blaster count
  fixes. Retire unexposed reverse WORD behavior. Keep the XP CHAIN2
  calls and the project-specific RAM boundary. Fix Video Seven damage,
  standard VGA clipping and AC10 selection.
- S11. Restore XP first. Keep demonstrated guest behavior and material
  performance improvements. No automatic adoption of peer changes.
  Fixed 80-column registration remains. After P6 the non-guest XP
  inventory is 3100 groups and 33170 changed lines, up 23 and 169
  over the pre-task inventory. Against SoftPC 887c4518 the projection
  has 84 NT-only, 281 peer-only, 280 identical and 24 different
  overlapping groups. No claim of absolute minimality.

## Final delivery

[Large receipts](../etc/evidence/t499-closure-results.json) cover the
cached build of 81a1caee4, both release locations and the same runtime
in Full. All 13 input hashes match P6. Publication restamped the package.
No source, fixture or guest installation change during closure.

## S11 evidence

Package B29125FB-C070-4B22-88B1-340EB7A3BBA0 passed 1078 unit runs across both
CPU profiles and all 38 Full gates. No production files since Full.

The [NT groups](../etc/evidence/t499-s11-audit-nt.csv),
[peer groups](../etc/evidence/t499-s11-audit-peer.csv) and
[unpaired register rows](../etc/evidence/t499-s11-audit-unpaired.csv)
preserve the initial 9a4d4f8e1 versus 18306b5d review for traceability.
P5 and P6 supersede the preliminary recommendations and counts.

[P1 review](../etc/evidence/t499-s11-mixer.md) and
[Small receipts](../etc/evidence/t499-s11-results.json). P1 completed.
Three distinct production files since S10 Full. Both releases and
1076 unit runs verified. No integration test or S closure in this P.
[P2 review](../etc/evidence/t499-s11-p2-midi.md) and
[Small receipts](../etc/evidence/t499-s11-p2-results.json). P2 passed
both releases and the dual-profile checkpoint. Three files through P2.

[P3 review](../etc/evidence/t499-s11-p3-alignment.md) and
[Small receipts](../etc/evidence/t499-s11-p3-results.json). P3 passed
both releases and the dual-profile checkpoint. At P3 there were
five distinct production files since S10 Full.

[P4 XP-first necessity audit](../etc/evidence/t499-s11-p4-imports.md) and
[Large receipts](../etc/evidence/t499-s11-p4-results.json). P4 passed
both releases, 1078 audited unit runs and Full 38/38 after
removing 82 points and 372 XP difference lines from the second candidate.
The P4 package was A5356C8C-CF7A-457A-BE25-D93478BE729D.
15 production files touched through P4 since S10, zero since this
checkpoint. P4 complete.

[P5 unilateral review](../etc/evidence/t499-s11-p5-unilateral.md) and
[Small receipts](../etc/evidence/t499-s11-p5-results.json). P5 complete.
NT-only groups fell from 86 to 85. Both locations verified package
DD050EE8-4412-4CB1-B36A-EC85BDC4AE57. All 1078 selected runs
passed. One production file since P4 Full.

[P6 minimization](../etc/evidence/t499-s11-p6-minimization.md) and
[Medium receipts](../etc/evidence/t499-s11-p6-results.json). P6 complete.
Both locations verified package 6A1E994A-7A89-4E76-9A44-5422175DB04D.
All 1078 selected runs and both CPU monitor and callback controls
passed. Four production files since P4 Full.

## S10 Closure Record

[Standard VGA, AC10 and joint review](../etc/evidence/t499-s10-vga.md)
and [Large receipts](../etc/evidence/t499-s10-results.json). Cached build,
dual publication, 1076 selected runs and Full 38/38 passed. The peer
handoff covers the last medium-mode group, DMA direction and the two
distinct PCM and WaveOut stores. No guest or peer changes.

## S9 Closure Record

[Shared XP anchors and Video Seven bounds](../etc/evidence/t499-s9-video7.md)
and [Large receipts](../etc/evidence/t499-s9-results.json). Two diagnostic
blocks merged and one clipping block added. Cached build, dual publication,
1076 selected unit runs and Full 38/38 passed on the same host package.
No guest or peer changes.

## S8 Closure Record

[Independent RAM transfer review](../etc/evidence/t499-s8-ram.md)
retains both projects' page copies at their own service boundaries.
No further production changes. No general startup or Setup speed claim.
The S6 package and both release locations were verified unchanged.

## S7 Closure Record

[CHAIN2 comparison](../etc/evidence/t499-s7-chain2.md) and
[samples](../etc/evidence/t499-s7-results.json). Retain both XP calls.
No product changes or new release. Peer restoration requires independent
workload checks. Delivered in a90eb67ab.

## S6 Closure Record

[DMA review](../etc/evidence/t499-s6-dma.md) and
[release receipts](../etc/evidence/t499-s6-results.json) record 11 to
4 functional differences. Reverse WORD order in private calls retired.
Both CPU profiles, D1 and D3, the public VDD negative controls and Full
38/38 passed on the documented scope. Cached host build and both releases
verified. Delivered in 2992a3131.

## S5 Closure Record

[Setup and installed consumer verification](../etc/evidence/t499-s5-consumers.md)
passed on the S4 release. No production or installation changes. Capacity
remains outside the approved scope. The owner extended T499 through S8.

## S4 Closure Record

[Page transfer, DOS comparisons and Full](../etc/evidence/t499-s4-transfer.md).

## S3 Closure Record

[W9XLFN and shared DEM measurements](../etc/evidence/t499-s3-s4-file-services.md)
include the native first-open control. Retain W9XLFN unchanged.
[S4](../etc/evidence/t499-s4-transfer.md) addresses guest buffer transfer. S5 Setup coverage remains separate.

## S2 Closure Record

[Refresh, boot sectors and targeted verification](../etc/evidence/t499-s2-refresh.md).

## S1 Closure Record

[Baseline and diagnosis](../etc/evidence/t499-s1-baseline.md).

## Verification and retained exceptions

The previous Full covered P4. P5 and P6 touched four production files,
so closure required fresh coverage. All 21 mirror files touched since
ad28b1b50 were checked against pinned XP bytes and with line endings
normalized. None differed solely in line endings or final newlines.
See the [P6 inventory](../etc/evidence/t499-s11-p6-minimization.md)
and preceding per-stage records for retained differences.

The first run passed 33 gates. Windows 3.0 enhanced stopped before
desktop observation. The win31-dosonly producer exited successfully,
then the prepared input CMD exceeded its ten-second deadline. The
private desktop preflight was ready. The delay remains unexplained.
With unchanged tests and the same published runtime the continuation
passed that gate and the four unreached gates for W9XCORE version and
XMS, W9XFAT and guest LFN. This is cumulative coverage across two runs.

Preserve the twelve pre-existing non-cache roots listed by the
[T498 cleanup review](m0-t498-closure.md). The global residual check
remains blocked by materials outside this closure, including Me and
earlier audits, handoff patches and shared private-drives. Remove the
T499 closure staging and log root, the archived audit export root and
the nine identified Full FAT fixture sets. Preserve stable caches.
