# S23 P25: CPU files81-84

Reference: fixed XP SP1 raw objects at a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Whole-file review precedes cached compilation. Guest files remain unchanged.
Per-file object identities, hashes and raw/excluded counts are in the delivery
receipt; current census includes line endings, EOF and numeric line directives.

| File | Stable points | Before points/lines | Disposition |
| --- | --- | --- | --- |
| c_debug.h | X00819 | 1/2 | Exact pending-event declaration; pending |
| c_getset.c | X00820 | 1/1 | Original nonexcluded layout restored |
| c_intr.c | X00821-X00831 | 11/11 | Original nonexcluded layout restored |
| c_main.c | X00832-X00968 | 137/269 | Remove standalone mapping fragments; retain evidenced CPU integration |

## Restored units and mapping

No original algorithm is replaced or deleted. Restore original placement of
includes, declarations and instruction/event code separated only by redundant
numeric line directives. Original excluded branch bodies remain excluded by
the same error markers. Remove the six-line DIV-214 explanatory comment from
the mirror; its concurrency rationale is recorded below. No behavior or
complexity moves to a shim. X00837's mapping merges into the preceding include
adaptation: line52 before the original blank line still maps the next original
include to53. Mapping is bookkeeping, never evidence for retaining adaptation.
Build-owned main-proof.json and original/current source preserve the exact
restoration. Final source, not the earlier candidate, is compiled and tested.

## Residual contracts and minimal choices

Each stable ID below remains pending owner disposition, not approved retention.

- X00819: c_debug.h declares the new-event latch used by actual CPU execution,
  debug matching and fault retirement. The [preceding review](s23-cpu-entry-review.md)
  records why retained architectural DR6 cannot substitute for a new event.
- X00834-X00836: exact internal address/segment, PIC/timer and host-wait
  declarations. Build-owned main-declarations probe compiles actual c_main with
  real product flags. Removing these declarations yields C4013 for force_yoda,
  d_mem, limit_check, address_add, EDL_fast_bop, TakeNpxExceptionInt,
  host_timer_event, wait_for_event, ica_intack, wait_signal and load_pseudo_descr.
  Both candidates compile: this is concrete prototype/type evidence, not a
  claimed compile failure. Includes reuse provider declarations; no copied ABI.
- X00844, X00915-X00918, X00924-X00929, X00933, X00940, X00948-X00952:
  actual timer/device threads raise the original CPU event bitmap while the
  CPU consumes it. Nonatomic read/modify/write can erase a concurrent different
  bit. Snapshot/raise/take preserve the original bitmap and ownership rather
  than adding queues. HALT observes reset; normal handling consumes reset once.
  Hardware notification is consumed before acknowledgement so reassertion
  during acknowledgement survives. Timer/SAD are consumed before callbacks.
  [Reset investigation](../m0-t412-s1-reset-consumer-repair.md) records real
  CPU reset A/B and source-extracted ordering assertions. Current notification
  and event-consumer fixtures validate the retained implementation.
- X00920, X00953: the existing auto-reset host event waits only when neither
  CPU notifications nor quick events can advance HALT. Producers set the bitmap
  before signalling; the bitmap remains authoritative. compat owns only host
  waiting, with begin before producers and end after CPU/producers retire.
  Removing this bridge restores spinning instead of the supported host wait.
- X00858, X00923: DOSX successfully emulated instructions return through the
  existing completed-instruction retirement boundary. ntthread returns
  CCPU_COMPLETED_INSTRUCTION; dpmiint requests it. Reusing the ordinary setjmp
  restart repeats an already completed instruction and loses retirement/trap
  timing. Existing monitor cases cover the real DPMI dispatch and completion.
- X00934-X00935: signed ica_intack result rejects no-interrupt (-1) before
  vector conversion; host_hwint_hook handles DOSX-owned events and FALSE falls
  through to original guest dispatch. No global IRQ bypass or system-name test.
  [DPMI ownership review](s23-dpmi-dispatch-review.md) and real desktop/DOS4GW
  tests establish the supported ownership boundary.
- X00851-X00852, X00930-X00931, X00938, X00956, X00964, X00968:
  capture/apply/restore DR0-3,DR6,DR7 and pending event through the existing
  registered CPU interface. Resume checks reset first and then debug delivery
  before the first restored instruction; RF suppresses the appropriate match.
  Old DR6 status is retained without causing a new trap. Original status-only
  behavior cannot represent this distinction. Current monitor cases109-115/117
  execute actual restored contexts; real CPU debug and reset fixtures cover
  repeat matches, cancellation and reset priority. No second scheduler added.
- X00960-X00961, X00963: ntthread owns a thread-local setjmp frame stack.
  __finally abandons only its current frame on abnormal host unwind, preserving
  LastError; normal original unsimulate remains unchanged. Without cleanup,
  subsequent simulation can jump into a dead frame. The real-CPU abort fixture
  covers escape/reentry, nested contexts and multiple threads; see
  [abort evidence](../t484-s3-ccpu-abort.md). This is the smallest owner cleanup,
  not blanket exception swallowing.

The actual call chains, type contracts, concurrency and failure cases above
justify the responsibilities and why raw restoration is insufficient. The
retained local changes preserve original algorithms; their necessity is not
inferred solely from another adapter calling them. No new callbacks, queue,
provider layer, CPU privilege bypass or guest modification is introduced.

## Delivery

Final counts and verification are recorded in [P25 receipt](s23-p25-result.json).
This is an ordinary targeted P after the80-file Full checkpoint; the next
mandatory ten-file checkpoint is90. Review and local restoration do not by
themselves mean publication or owner approval of residual differences.
