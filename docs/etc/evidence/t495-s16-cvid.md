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
