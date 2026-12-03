# m0-t237 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t237-closure-20260822.md

# M0 T237 Closure — XMS source mirror and BOP_NOSUPPORT

## Outcome

T237 closes the XMS source/ABI recovery package and its owner-directed P2
top-level `BOP_NOSUPPORT` follow-up. All `52:00..0B` entries use the imported
OpenNT XMS owner route or an explicit source-derived unavailable disposition;
no XMS-v1 provider remains on a product route.

## S ledger

| S | Closed result |
| --- | --- |
| S1–S3 | OpenNT XMS source mirror, dispatcher, local ABI and focused failures/regressions. |
| S4 | Manual per-slot owner/route audit and bx machine-semantic boundary correction. |
| S5 P1 | `52:06` checked AX:BX HIMEM-state binding plus original A20 writeback; `52:07/08` retain B1/B2 empty-map failures. |
| S5 P2 | `59` source-derived `MS_bop_9` route: low AX reaches a per-thread `nt_error.c`-shaped reason seam. Its non-WOW, single-session public Win32 dialog returns Ignore → RIP+3 resume or Terminate → typed bx-vdm controlled stop, with no guest-register mutation. |

## Verification

Fresh formal Ninja r7 rebuilt all 349 declared MSVC x64 `/MT`, CPU5/P-MMX
edges. `t237-s2-xms-source-mirror-fixture`,
`t237-s3-xms-a20-source-mirror-fixture`, the T237 v1-retirement gate, and the
machine-semantic boundary gate returned zero. Detailed evidence is in the
[S5 closure record](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/strict-topology/etc/operations/m0-t237-s5-xms-umb-a20-closure-001.md.txt).
P2 fresh formal Ninja r3 builds the corrected route and its
`t237-s5-bop-nosupport-fixture` returns zero for all seven documented AX
reason values, same-reason suppression, the Terminate typed-stop branch and
the non-59 negative route.

## Explicit transfers

- A successful UMB physical span/reservation lifecycle transfers to the
  selector-blind bx machine/BIOS owner; bx-vdm retains XMS policy.
- `52:09` transfers to the keyboard/BIOS/IVT owner; its current explicit
  decline is retained rather than a silent no-op.
- WOW hard-error dialogs, legacy console-window placement and the NT4
  CSRSS/BaseSrv worker product shell around `59` remain later top-level/console
  work. The non-WOW single-session Abort/Ignore contract is recovered now via
  public Win32 UI; Terminate stops the current VDM session, never the host
  process.
- Whole-guest continuity and all cross-family integration remain later work;
  T237 makes no such runtime claim.

