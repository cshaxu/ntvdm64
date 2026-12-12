# T495 S16 C-VID template convergence

## P1 joint rule and marker component

Baseline NTVDM64 99f58576d, SoftPC 5d78ddd3 including its LF change
(subsequently 66250fae), XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Read-only comparisons only. T496 S1 completed independently. No guest
change. The 37 original files, renderer and 38 adapted files matched the
peer byte for byte at P1. Five template tests checked all 34 XP Git blobs,
LF output, 1062 frame bindings and seven bounded initializations. P5 hashes
remain immutable. [Interval decisions](t495-s16-cvid.tsv) use the pre-edit
NT line and rule, not offsets in emitted C. A mixed interval is assigned
once to its primary change. The ten mirror inputs form one component
because the count producer, marker and active selector must agree.

| Template | Peer intervals | Add | Remove |
| --- | ---: | ---: | ---: |
| sevid000 | 63 | 89 | 95 |
| sevid001 | 30 | 39 | 38 |
| sevid016 | 8 | 14 | 59 |
| sevid017 | 56 | 79 | 212 |
| sevid018 | 56 | 83 | 213 |
| sevid019 | 59 | 132 | 434 |
| sevid020 | 17 | 29 | 72 |
| Total | 289 | 465 | 1123 |

- A0 selects the plane. A guest pair at 2n and 2n+1 maps to 8n and
  8n+1 in the four-plane allocation. Compound entries advance in guest
  bytes. Only physical loops use alternating 1/7 steps. Odd DWORD fill
  consumes the head, aligns the interior and leaves the tail in order.
  S_2702's fourth physical step depends on the initial parity.
- Normal entries save the caller pointer and bind LocalStorage. A local
  label inherits that activation including the SAVED IUH and FPH state.
  Re-entering crules via L21_19if_d alone skips enter with an empty
  CopyLocalIUH. The x86 fixture caught c0000005 at mode 0, parity 1,
  DWORD write. Cross-rule calls still enter normally.
- CHAIN4 previously stored the compare and ignore bits in the low byte
  only. With the paired rule this failed 320 of 512 WORD comparisons.
  ega_read.c now expands the bits once for all widths. The fixture checks
  the DWORD numerically, including the fourth byte at bit 24.
- gfx_updt.c selects the existing planar marker for CHAIN2. The same
  bitmap tracks guest bytes grouped by four, plus the bank. It does not
  index the interleaved plane buffer directly. The byte span ends on
  (offset + count - 1) / 4. Empty spans leave the counter and bounds alone.
  The dedicated case 4 and chain2_mark_string are removed. CHAIN4
  retains selector 3. Host presentation and the GDP layout are unchanged.

### Independent x86 controls

MSVC worker flags and fixture link inputs with isolated rule objects.
Same 1800 writes and fills, five modes, four alignments and five regions.
Compare every byte of 256 KiB, including untouched planes. Copy uses
independent address arithmetic. Modes 0 to 3 use byte transactions.
The old rules failed 1520 VRAM comparisons. A retained inline updates
with the corrected endpoint and missed all 1800 bitmap checks. B used
public dispatch with the inclusive endpoint and passed all checks.
C used public dispatch but kept the old dedicated conversion and endpoint.
Its bitmap and bounds matched, but 260 totals did not count actual bytes.
For example a four-byte Copy at 100h counted three. The final 3000-case
matrix increases fill counts through nine. The separate 96-case Copy
test covers zero and odd counts. All passed, as did 24 DWORD cases,
512 CHAIN4 reads and 3072 mode-2 writes covering the twelve sites.

### P1 delivery

Cached x64 and x86, dual package 1E8DDA0F-F5F5-41A5-B5D6-896145093CE7,
26 image and four manifest hashes matched. Audited units 878 passed
(620 default and 258 alternate, 198 outside the selection). P1 is a
Small checkpoint. Its extra Full run is not final acceptance.

Against XP the paired templates changed from 82 (+95/-93) to 325
(+507/-1163). The physical non-excluded change was +1 point and -16
lines. Combined census 3252/34166 to 3496/35632. Counts use zero-context
diff without whitespace suppression for templates and the project
inventory for physical files. S16 does not claim a reduction against XP.

### P2 admission

A subsequent independent check found that S_2110 and S_2124 lose three
planes in unchained Mode 1 on both projects. 64 of 144 string cases
failed. Owner scope includes correcting this shared defect, testing both
directions and reporting the remaining peer differences. P1 convergence
alone is insufficient.

## P2 verification

### Unchained and CHAIN4 Mode 1

S_2110/S_2124 must compare all four planes at the same column.
Keeping only one byte lost the other three before the AND reduction.
Loading all four bytes but retaining the Mode 0 read-map offset still
failed 48/144 cases. Dropping that offset as well passed 144/144.
SoftPC 9e4870da independently contains the same change.

The only mask writers in the selected host are the three pairs in
ega_read.c (619/620, 642/643, 655/656). Unchained and CHAIN2 keep
per-plane lookup masks. CHAIN4 expands bit zero of each register to an
inverted 32-bit mask. GC2 and GC7 writes refresh active Mode 1 in
vga_prts.c. Chain and read-mode changes re-enter ega_read_routines_update.
sinit013 stores IU32 at 1376 and 1380, sinit012 reads IU32. The last
byte, last half and entire word therefore represent the same mask at
their respective widths. This only holds for CHAIN4. evidfunc.c binds
read_mode1_evid[2] and ev_glue.c installs its five callbacks. Direct
callers need the same GDP state as the selected vector.

Isolated x86 objects, same optimized worker inputs and numeric VRAM
oracle. Only the two producers and twelve loads vary. Other fixes including
S_2105 assembly of the high byte stay constant. Each run switches from
unchained Mode 1, CHAIN2 Mode 1 and CHAIN4 Mode 0, checks the immediate
refresh and then changes both registers via the actual GC handlers.
16 x 16 register pairs x three previous states x eight starting offsets
give 6144 checks per scalar width and 12288 per string direction with
both destination steps. SAS checks all three scalar loads as one case.

| Variant | Bad mask checks / 1536 | BYTE | WORD | DWORD | Forward | Backward | SAS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| A XP masks and XP offsets | 1152 | 4608 | 4608 | 4608 | 9216 | 9216 | 4608 |
| B full masks and peer offsets | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| C full masks and XP offsets | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

Adopt C. All four case bodies match original bytes up to the next rule.
Relative to 9e4870da restore sevid000 S_2103 (1379/1383), S_2104
(1378/1382), S_2106 (1379/1383 twice) and sevid001 S_2123 (1379/1383
twice). Keep S_2105 at 1376/1380. The mask fix alone costs one XP
interval +2/-2 in ega_read.c. No consumer shim, ABI change or altered
continuation. The fixture drives the actual refresh routine with explicit
prior modes. It does not claim every VGA port sequence was replayed.

### Mirror accounting at the 9e4870da comparison

The P1 table describes historical intervals. The TSV groups 53 compound
steps, 51 comparison lanes, 41 Copy steps, 32 write widths, 28 dispatches,
27 shape changes, 25 read steps, 23 continuations, five combined stride
and continuation changes, three read widths and one span. P2 supersedes
ten of those P1 alignments for S_2104/2106/2123, plus two pre-existing
S_2103 differences against XP. It follows the peer's removal of local
comments and removes one redundant ev_glue.c line directive.

| Template | XP points | Added | Removed | Peer points |
| --- | ---: | ---: | ---: | ---: |
| 000 | 72 | 107 | 117 | 8 |
| 001 | 27 | 39 | 42 | 4 |
| 016 | 8 | 14 | 59 | 0 |
| 017 | 56 | 79 | 212 | 0 |
| 018 | 56 | 83 | 213 | 0 |
| 019 | 60 | 133 | 435 | 0 |
| 020 | 17 | 29 | 72 | 0 |

All template pairs together cost 315 points (+503/-1167) against XP.
The physical non-excluded census is 3170/33961, total 3485/35631.
Delta against P1 is -11 points/-1 line, against S15 +233/+1465.
Raw physical census including excluded branches is 9405/157291.
37 originals and render.cmake match byte for byte. 36/38 adapted
files match. The remaining 12 peer intervals (+12/-12) can all be
removed on the peer side after local tests. From initial to final
peer snapshots the gap fell by 277 points and 1564 lines.

Raw physical file U0 counts (points/changed lines, before to after)
against XP and the peer include line ending differences. These figures
are independent of the paired template ledger.

| File | XP | Peer |
| --- | --- | --- |
| ev_glue.c | 6/91 to 5/70 | 1/1692 to 1/1671 |
| ega_read.c | 46/392 to 47/396 | 16/23 to 15/19 |
| gfx_updt.c | 184/2982 to 183/2978 | 1/8477 to 1/8477 |

Worker bindings, exclusion boundaries, host updates and line endings
remain project-specific. This review does not certify every unrelated
difference outside the seven templates. See [delivery](t495-s16-result.json).

### Peer update during Full

SoftPC 45fcc538 plus its pending mask restoration now matches both
reading templates byte for byte. The peer applied the same twelve
restorations in its working tree. No further mask changes requested.
The peer separately restored six Mode 1 operand intervals in 017
and twelve terminal continuation calls in 019 (seven) and 020 (five).
The resulting NT-to-peer working diff is 18 (+31/-19), down 271
points and 1538 lines from intake. These new changes were outside
the frozen mask comparison. The peer cites latch-only data and callers
with no later local access. Validate both in our worker with the full
plane oracle and a per-caller lifetime check before changing them.
No evidence that permanent forks are necessary. Do not extrapolate
the L21_19if_d negative control to all twelve calls.
