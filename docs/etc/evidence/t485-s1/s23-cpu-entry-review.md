# S23 P24: CPU files76-80

Reference: raw XP SP1 Git objects at
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89`.
Per-file blobs and raw/nonerror counts are recorded in the P24 delivery
receipt and census. Guest sources/binaries are unchanged.

| File | Stable points | Before | After | Disposition |
| --- | --- | --- | --- | --- |
| bound.c | X00809-X00810 | 2/2 | 0/0 | Restore original nonexcluded layout |
| bswap.c | X00811-X00813 | 3/3 | 0/0 | Restore original surrounding layout, retain SPC486 error body |
| c_bsic.c | X00814 | 1/10 | 1/10 | Narrow descriptor output bridge, pending |
| c_bsic.h | X00815 | 1/2 | 1/2 | Exact internal EFLAGS prototype, pending |
| c_debug.c | X00816-X00818 | 3/6 | 3/6 | Separate new debug event from retained DR6 status, pending |

## Descriptor bridge

F mvdm_dpmi_binding registers ccpu_read_descriptor_fields in the existing
B mvdm_cpu_access interface. Actual B consumers are dbg_registers,
mvdm_softpc_effective_address and mvdm_softpc_descriptor_fields (the latter
serves original BIOS move-block). The required operation is a fault-aware
descriptor read with base/limit/access outputs. Original read_descriptor_linear
already owns that algorithm and guest access but returns C's CPU_DESCR layout.
The10-line bridge calls it once and projects only the three scalar outputs;
no decoder, paging rule or lifecycle is duplicated.

Directly registering read_descriptor_linear does not match the callback ABI
and would expose the private layout to B. Reimplementing the decoder in B
or shifting the same wrapper elsewhere solely to hide mirror diff is rejected.
Keep the existing local adapter as pending; its presence is an approved
architecture boundary, not merely a dependency created by another adapter.

## c_bsic.h prototype: measured original candidate

Actual PUSHF, c_intr and c_tsksw use c_getEFLAGS through their internal CPU
headers. The original function is defined in c_bsic.c and returns IU32.
cpu4gen.h also declares it, but is not included in these internal contexts.
Restoring the raw original c_bsic.h in a build-owned include directory and
compiling actual pushf.c with its generated production flags yields C4013:
`c_getEFLAGS undefined; assuming extern returning int`. Current header has
no such diagnostic. Both compile; this is a proved missing-declaration/type
contract, not a falsely claimed link or runtime failure.

Evidence `build/t485-s23/p24/header-probe.py`, original/current logs and objects
preserves both candidates without modifying production. The single correct
prototype is smaller than adding the broad external CPU API include or copying
declarations into each caller. Keep X00815 pending. Numeric line mapping is
bookkeeping and is not its necessity evidence.

## Debug match and retirement

X00816 defines one pending-event latch; X00817 and X00818 set it exactly at
original data/instruction match points. Existing c_main consumes it at the
debug exception boundary; c_cpu_continue/reset clear it, and the CPU fault
path cancels unretired data matches. DR6 remains the architectural recorded
status and is not cleared merely to avoid another trap.

Original status-only scheduling cannot distinguish an old DR6 hit from a
new hit on the same breakpoint. [Recorded source/runtime investigation](../m0-t420-s38-dpmi32-capability-review.md)
contains a real repeated exception with DR6 still1 after the watched write.
This is separate from that document's historical DOSX query-result defect;
the latter is not claimed to characterize current XP guest binaries.

Current ccpu_debug_match_test links the actual c_debug object and tests old
DR6 with no new hit, repeated same-bit hits, disabled breakpoints and overlapping
accesses. ccpu_halt_reset_test executes the real CPU to test RF delivery and
fault cancellation while retaining DR6. These establish the needed distinction;
deleting the latch or clearing DR6 changes correct behavior. Three minimal
insertions remain pending; no extra dispatcher or second state machine.

## Progress and verification

80/429 files,823/7321 initial points reviewed;6498 remain. Pending295,
approved0. Delivered reduction5points/5lines; cumulative540points/851lines.
Non-guest1340 files,800 byte-identical,846 nonerror-identical,494 different,
7675points/44863lines (deleted32335/added12528).

The mandatory80-file checkpoint uses cached full build, dual publication,
selected CPU/descriptor/debug tests and final-package Full28, then commit/push.
Source review alone does not count as delivered verification. Original#error
markers and meaningful content are unchanged in both modified files; the
three residual files are reviewed without source edits.

Cached build0, dual26 hashes, four selected CPU fixtures and Full28/28 passed.
[Final delivery receipt](s23-p24-result.json).
