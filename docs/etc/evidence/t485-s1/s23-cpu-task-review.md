# S23 P27: CPU segment, stack, TLB and task-switch files91-96

Fixed reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git
objects. All six files are complete before building. No original guest changes.

| File | Stable IDs | Before points/lines | After | Disposition |
| --- | --- | --- | --- | --- |
| c_reg.h | X01000 | 1/1 | 0/0 | Original nonexcluded bytes and positions |
| c_seg.c | X01001-X01011 | 11/11 | 0/0 | Original nonexcluded bytes and positions |
| c_stack.c | X01012-X01017 | 6/6 | 0/0 | Original nonexcluded bytes and positions |
| c_stack.h | X01018-X01019 | 2/2 | 0/0 | Original nonexcluded bytes and positions |
| c_tlb.c | X01020-X01030 | 11/11 | 0/0 | Original nonexcluded bytes and positions |
| c_tsksw.c | X01031-X01035 | 5/7 | 2/4 | Three mapping fragments restored; two narrow debug-event adaptations pending |

## Restored source and necessary residual

Five files differ only in numeric line mappings outside original excluded
branches. Recover the raw original layout, retaining each existing error marker
and padding only within that already excluded branch. The proof for each file
checks meaningful content equality, exact original bytes and positions outside
the exclusions, and the same error markers. No algorithm, constant, declaration
or executable statement is added or deleted. The main raw-byte-sensitive census
still counts line endings, EOF and line directives; raw and excluded counts are
separately recorded in the receipt, not combined as independent totals.

For c_tsksw.c, restore X01032/X01033/X01035 in the same manner. Preserve:

- X01031: include the existing c_debug.h declaration of debug_exception_pending.
  The definition remains in c_debug.c; task-switch uses the same single event
  latch as c_main retirement and instruction/data debug matching. Removing the
  declaration while retaining the assignment leaves an undeclared identifier;
  declaring another local latch would break the single CPU event owner.
- X01034: set that latch at the original TSS T-bit branch, immediately after
  original DR6.BT publication. The actual original switch_tasks sets sticky
  DR6 status; the CPU must deliver a new debug event before the new task's first
  instruction, without repeatedly treating old DR6.BT as another event.
  The [debug-event review](s23-cpu-entry-review.md) and
  [complete CPU dispatch review](s23-cpu-main-review.md) establish why reverting
  the consumer to DR6-only scheduling is not a correct smaller alternative.
  Deleting this producer alone instead loses the required task-switch event.

This is not justified only because another adapter calls it. The architectural
obligation is a single T-bit debug trap before new-task execution while retaining
DR6.BT status. The original status value alone cannot distinguish that event
from later execution with sticky status. One assignment at the original producer
and one precise header reference complete the existing mechanism; no new state
machine, callback, task manager or duplicate dispatcher is introduced.

The actual ccpu_halt_reset_test::debug_task_switch builds a protected-mode
machine and executes the original far JMP, 386 TSS load and IDT debug dispatch.
With T set, its handler verifies one trap before the task counter increments;
without T, no trap is expected. Both must finish with AX=BEEF, exactly one task
execution, correct retained DR6.BT and no pending event. This is actual CPU
execution, not a mocked task-switch callback. Current-source failure/retirement
and debug reset coverage is retained by the other selected fixtures.

Diagnostic line mapping is not evidence for keeping either residual. It is
bookkeeping inside the two minimal functional/ABI blocks. Both remain pending
owner disposition; reviewing them does not approve retention. There are no
unresolved investigations in these six file dispositions.

## Delivery and counters

The ordinary [P27 receipt](s23-p27-result.json) records actual cached build,
dual publication/hash checks, selected CPU/descriptor/DPMI tests and published
Win31 enhanced fullscreen roundtrip and NESticle results. Last Full is P26 at90
files; the next mandatory checkpoint is100. No claim of full x86 conformance.
Per-file raw counts, original object identities and current hashes accompany
the receipt. Source/architecture review confirms no dependency or ABI change.
