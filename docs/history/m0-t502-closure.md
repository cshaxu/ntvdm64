# M0 T502 closure

[Results and decisions](../etc/evidence/t502-runtime.md), 801d2add7, Large t502s1a.
Package 81475331-FA10-4FCB-862B-81B536C3C140. No compiler option changes. The two CPU experiments
remain outside the product to preserve XP closure and the owner's mirror budget.
The existing project font adapter and tests are the only code changes.

## Historical plan

### Scope and order

Use SoftPC revision `48618762` as read-only research evidence. Follow the
[source policy](../etc/operations/policy/source-policy.md). Keep NTVDM64
independently buildable and testable without a sibling checkout.

At admission, recheck the current implementation and establish local timings
for repeatable DOS and Windows 95, 98 and Me workloads. Hold CPU profile,
affinity, cache conditions and measurement intervals constant within each pair.
Measure host CPU time and elapsed time separately.

| Priority | Candidate and reference | Required behavior |
| --- | --- | --- |
| 1 | Ordinary physical RAM DWORD reads and writes in ccpusas4.c (`5fd3cba7`) | Try one four-byte copy after address wrapping and owner translation. Require the entire access to fit one mapped 4 KiB RAM page and the backing store. Preserve split handling for boundaries, A20 wrap, mixed mappings, ROM, VGA, EMS and device accesses. |
| 2 | One x87 status read per result in PostCheckOUP and CheckOUPForIntel (`c3adc79f`) | Share a local sample only where no intervening operation can change status. Preserve exception masks, pending exceptions, delivery, clearing, rounding and precision. |
| 3 | Identical VGA font banks in original_text_video_copy (`2e43c586`) | Gather once and copy the padded bank within the frame when both selectors resolve to the same source. Preserve distinct fonts, glyph and height updates, both output slots and the NTCON protocol. |
| 4 | Scoped MSVC whole-program optimization experiment (`3ff98873`, GCC evidence) | Check existing compiler coverage and generated code for CPU dispatch, paging and TLB paths before extending /GL and /LTCG. Preserve debugging and DPMI behavior and report build cost. |

### Acceptance

Evaluate each change independently on SPC386 and SPC486 where applicable.
Keep only reproducible gains beyond normal variation. Distinguish routine
timings from workload gains and record rejected experiments. SoftPC timings
do not establish NTVDM64 gains. Report XP mirror differences and physical
source size changes per round. Cover changed semantics in the existing tests
and run the applicable layered Large delivery on the combined result.
