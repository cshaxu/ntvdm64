# S23 P32: vector storage and thread boundary files117-120

Fixed XP SP1 raw objects: a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Complete-file DIR review; original guest remains unchanged.

| File | IDs | Before points/lines | After | Disposition |
| --- | --- | --- | --- | --- |
| localfm.c | X01339 | 1/3 | 1/3 | Two original layout headers remain necessary |
| lxs.c | X01340-X01344 | 5/5 | 0/0 | Restore original nonexcluded layout |
| mov.c | X01345 | 1/1 | 0/0 | Restore original nonexcluded layout |
| ntthread.c | X01346-X01350 | 5/36 | 5/36 | Native unwind and DPMI instruction completion boundary |

## Vector storage

Original localfm defines Gdp, Cpu, Sas and Video. The selected original C-VID
CpuH does not define the complete SasVector and VideoVector layouts needed for
these object definitions. The [real compiler/link controls](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0474-r0475-localfm-review.json)
show original-only C2079 failures, and the original layout headers supply the
missing definitions. They also establish the selected628-byte Cpu,324-byte
Video and232-byte Sas storage shapes and common-symbol link behavior.

The consumers are original SAS pointer registration and C-VID vector binding.
Deleting the original objects, inventing copied structures or moving the same
includes into a forced-header shim is not restoration or reduced complexity.
Retain the two explicit original header imports and their adjacent line reset.
The line reset is maintenance of a necessary insertion, not independent
evidence that the insertion is necessary. No vector implementation is replaced.
The controls are historical evidence; final current build and Full check the
current composition. They are not claimed as newly repeated negative builds.

## Thread state: complete call chains

X01346 imports ntthread.h, the declaration and return-code owner consumed by
the existing CPU and DPMI implementation. Original local declarations alone do
not declare the new boundary or CCPU_COMPLETED_INSTRUCTION. Copying declarations
or a numeric return value here creates a second ABI definition instead of
removing a dependency. The original declarations remain intact.

X01347 and X01348 add one completed flag per existing TLS simulation level and
initialize it when the original ccpu386SimulatePtr admits that frame. X01349
contains two separate operations:

- c_cpu_simulate's abnormal __finally path calls ccpu386AbandonSimulate with
  its exact saved frame. It retires only that top frame, updates original in_C
  state and preserves GetLastError across TLS lookup. Original Unsimulate
  both decrements and longjmps; it cannot clean a native frame already unwound.
  Normal FE has already retired its frame and must not be popped again.
- DpmiEmulateInstruction advances EIP after successful emulation and calls
  ccpu386CompleteInstruction, except STI whose existing one-instruction delay
  must remain. This marks the same active simulation frame, not a new queue or
  independent execution state machine. Calls outside simulation have no CPU
  instruction boundary to resume.

X01350 consumes and clears that completed flag before returning through the
existing exception jmp_buf with CCPU_COMPLETED_INSTRUCTION. c_main uses that
return to enter its existing instruction-retirement path. Ordinary fault
restart cannot stand in for completed instruction retirement: the next
instruction, TF trap and pending IRQ must have the correct boundary. Keeping
this state globally would lose nested-frame ownership. The reset on entry and
clear on consumption prevent stale completion from leaking between frames.

The [native unwind controls](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0476-r0478-ntthread-review.json)
record escaped-level failure without original-owner unwind adaptation and
passing nested/normal-FE/reuse/last-error controls with it. The negative run is
historical and restores several CPU-owner files; it is not represented as a
single-line isolation or fresh guest UI crash. The
[already reviewed CPU retirement chain](s23-cpu-main-review.md) records the
coupled instruction-completion contract. Current
test/mvdm-host/ccpu_monitor_boundary_fixture.c executes real DPMI dispatch:
completion cases check exact fault counts, preserved flags and TF trap EIP;
pending-IRQ case checks one delivery after STI's following instruction and
cleared PIC IRR/ISR. The native callback-abort fixture exercises real CPU/TLS
providers across three host threads and validates normal reuse.

Original TLS ownership and exception buffers remain. No algorithm is moved
outward, no provider callback or new state machine is added. Combining native
unwind with ordinary Unsimulate would violate the no-jump cleanup contract;
removing completion state would violate instruction retirement. These six
remaining points are pending owner decisions, not automatically approved.

## Restored layouts and delivery

LXS and MOV differ only by inserted numeric line directives. Restore whole
original nonexcluded layouts while retaining proved error branches under their
original conditions. Meaningful selected code is unchanged. No unsupported
branch is enabled; original instruction and descriptor algorithms remain.

At120 complete files run cached full build, dual publication/hash verification,
native unwind/DPMI targeted checks and Full against the final package, then
commit/push. The receipt carries per-file raw/nonerror changes, global census,
source identities and actual outcomes. Full retains its existing sealed Win95
input/exit1 boundary; a test failure requires a scoped retry, not erasing the
initial result or restarting passed gates.
