# m0-t243 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t243-closure-20260822.md

# M0 T243 Closure — Headless BOP-5F Source Recovery

## Closed scope

T243 closes one deliberately narrow, source-shaped first-profile contract for
the reached NTIO `BOP 5F`. It recovers the `AX=BEEF` guard, the
`kb_setup_vectors` publication of the `useHostInt10` state byte, and the
original MONITOR CF return to `spckbd.asm`'s `JC isk_int9` branch.

The implementation is confined to bx-vdm source-mirror code plus a named
checked-RAM shim. It makes no Bochs change and adds no selector, DOS, OpenNT
or device vocabulary to bx-core or bx-mantle.

## Evidence

- [S1 source/ABI/lifecycle audit](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t243-s1-bop5f-source-abi-lifecycle-audit-001.md.txt)
  freezes the original table and selected one-byte subset.
- [S2 recovery result](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t243-s2-spckbd-headless-source-recovery-001.md.txt)
  records positive/negative fixture results, a fresh formal Ninja link and
  the bounded source-built observation: accepted `5F` at `8e08:45a6`, then
  independently unimplemented `66`.
- The live tracker rows `BOP-DEPENDENCY-104` and `BOP-TOP-5F` distinguish this
  closed headless sub-contract from the remaining PC device lifecycle.

## Explicit transfer

Physical keyboard input, IRQ1/PIC/timer behavior, monitor iret hooks, full
keyboard-table consumption, video/printer behavior and interactive guest
continuity remain with the separately admitted selector-blind PC
keyboard/IVT machine package. T243 neither claims nor substitutes for that
package.

