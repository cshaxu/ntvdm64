# S23 P31: IRET and descriptor instruction files111-116

Reference: raw XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 objects.
Continue the existing DIR cursor, without restarting prior file reviews.

| File | IDs | Before points/lines | After | Disposition |
| --- | --- | --- | --- | --- |
| invlpg.c | X01326 | 1/1 | 0/0 | Original nonexcluded layout |
| iret.c | X01327-X01328 | 2/3 | 1/2 | Original layout; narrow stack-width correction pending |
| jmp.c | X01329-X01331 | 3/3 | 0/0 | Original nonexcluded layout |
| lgdt.c | X01332-X01335 | 4/4 | 0/0 | Original nonexcluded layout |
| lidt.c | X01336-X01337 | 2/2 | 0/0 | Original nonexcluded layout |
| lldt.c | X01338 | 1/1 | 0/0 | Original nonexcluded layout |

## Mechanical restoration

The twelve restored points insert numeric line directives after original
excluded bodies. They implement no CPU operation. Restore the original layout
outside those bodies, retaining existing error directives under their original
conditions. Blank slots inside the excluded bodies preserve original diagnostic
positions without separate line fragments. No original declaration is removed,
no new exclusion is introduced, and no algorithm moves into autonomous code.
Raw differences, including excluded-body layout, remain separately reported.
Line drift is not evidence for retaining a source difference.

All six files preserve their meaningful code. IRET additionally has243 matched
original meaningful lines with correct logical positions. The other five have
byte-identical nonexcluded original content and positions. Original guest
sources and runtime binaries are not changed or rebuilt.

## X01328: outer-privilege IRET stack pointer

The production decoder invokes IRET, which checks the destination CS and SS,
loads the return frame through tpop, installs SS, then selects SET_SP or SET_ESP.
XP selects that final register write by operand size. The retained single
condition instead selects by the destination stack descriptor B bit. Frame
element width remains governed by the original operand-size logic.

This retention was rechecked independently of the existing fixture:

- Intel's [80386 notation](https://pdos.csail.mit.edu/6.828/2018/readings/i386/s17_02.htm)
  defines eSP by the current stack B bit; its
  [IRET outer return](https://pdos.csail.mit.edu/6.828/2018/readings/i386/IRET.htm)
  restores SS:eSP.
- AMD's [Am486 Software User's Manual](https://datasheets.chipdb.org/AMD/486_5x86/18497_1.pdf),
  printed page2-138, also specifies SS:eSP for outer return. This corroborates
  the historical interpretation; it is not a hardware measurement.
- The [existing actual-provider negative control](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0473-iret-review.json)
  uses the original condition in the production IRET object. Two of36 mixed
  operand/stack-width cases fail its historical contract: operand16/SS32
  preserves the stale high half; operand32/SS16 overwrites the high half.
  Current-condition control passes36. These are historical runs, not fresh
  P31 original-negative executions.

The responsibility is original CPU stack restoration. No host adapter can
repair the committed register after returning to guest without duplicating CPU
semantics. Under the documented historical interpretation, the original width
test selects the wrong register write in the two cases above. Replacing that
one condition is the smallest correction; no helper, state, callback or new
dependency is needed.

Modern Intel SDM pseudocode has different ESP/zero-extension wording. Neither
the historical notation nor these finite fixture cases proves modern x86 or
physical486 equivalence. Do not erase that limitation, change test expectations
merely to make the original pass, or claim an observed application crash from
the negative fixture. X01328 remains an explicitly scoped, evidence-backed
pending owner decision, not an approved universal CPU fix.

## Delivery

Complete all six files before cached full build, dual publication, related
actual CCPU stack/fault/DPMI tests, commit and push. No functional instructions
change in this batch. P30 Full28/28 at110files remains the most recent Full;
the next mandatory ten-file checkpoint is120files. The P31 receipt records
actual results, source/package identities, raw and nonerror statistics and
cumulative progress. Local restoration is not delivery until those gates pass.
