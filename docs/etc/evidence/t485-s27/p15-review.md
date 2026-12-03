# S27 P15: parallel DIR48–62 review

The parent owns DIR48 and the ordered integration; three agents own contiguous
DIR49–52, 53–58 and 59–62. Parallel allocation is not delivered progress.
Original reference is XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Guest originals are unchanged. Final measurements and delivery are recorded
separately; the source review is not a claim of runtime acceptance.

## DIR48: c_main.c, 47 points / 195 lines unchanged

The complete remaining changes were checked against the actual producers,
consumers and CPU continuation contracts. No original algorithm is omitted by
this batch. Line anchors do not establish necessity; they remain within the
functional adaptation spans below.

- X00834–X00836 provide the actual address/segment, ICA/timer and host-wait
  declarations. Historical removal produced implicit-int diagnostics, not a
  claimed compiler failure. The required argument/return contracts are those of
  the real providers; copying them into a forced header would hide the same
  dependency rather than restore an original boundary.
- X00844, X00915–X00918, X00924–X00929, X00933, X00940, X00948–X00952 use atomic
  operations on the original event bitmap. nt_timer, nt_cpu and nt_sbdsp really
  publish from outside the CPU execution thread. Concurrent read/modify/write
  otherwise loses a different producer's bit. Consumption before acknowledgement
  or callbacks preserves reassertions. No extra event queue is introduced.
- X00920/X00953 connect HALT to the existing host event. The bitmap is still the
  authority; the producer publishes before signalling, and HALT waits only when
  neither bitmap nor quick events can advance it. Worker setup creates the wait
  object before producers; cleanup follows producer/CPU retirement. Reverting
  would remove the admitted host wait and restore busy spinning.
- X00858/X00923 and X00960/X00961/X00963 connect the original TLS simulation
  frames to completed-instruction retirement and native unwind. Successful
  DPMI emulation has advanced EIP: its continuation must retire that instruction
  through the existing TF/IRQ boundary, not decode the next instruction first.
  Native unwind cannot call original Unsimulate, which longjmps; abandonment
  verifies the exact current frame and preserves LastError. The agent's
  ntthread.c review independently checked both consumers and STI's separate
  one-instruction delay.
- X00934/X00935 retain the signed ICA acknowledgement and DOSX dispatch. The
  actual ica_intack returns ICA_INTACK_REJECT when the master or slave has no
  accepted IRQ. Casting that to a vector would dispatch a nonexistent interrupt.
  Accepted events call the existing host hook once; refusal uses original
  guest dispatch. No system-name or interrupt-vector exception is added.
- X00851/X00852, X00930/X00931, X00938, X00956, X00964/X00968 distinguish a new
  debug event from sticky DR6 status and restore actual DR0–3/6/7 context.
  Resume handles reset before debug delivery, before the first resumed
  instruction. Reusing sticky status as the event recreates repeated delivery;
  clearing status instead loses architectural guest information.
- X08280–X08286 keep fall-through EIP separate from operand-sized taken targets
  for Jcc/LOOP and decode relative displacements as relative operands. The
  original update helper truncated EIP before the conditional handler decided
  whether to branch. In a 32-bit code segment with a 16-bit branch operand and
  an untaken branch above 64 KiB, that incorrectly truncates sequential EIP.
  The existing handler still owns the taken target. The shared macro avoids
  four separate corrections; historical 2304-case evidence corroborates this
  contract, rather than defining it.
- X08287/X08288 consume the audio SIGIO event on the CPU thread in both HALT and
  ordinary execution. The audio provider publishes the original bitmap bit;
  host_sigio_event calls the existing PCM service. Removing either consumer
  loses service in that CPU state; calling service from the producer reinstates
  the cross-thread device ownership problem. No new queue is required.

Existing source-linked evidence: s23-cpu-main-review.md, the preceding debug
review, current ntthread/DPMI providers, and win95-softpc-sound evidence. Those
historical successes are not represented as tests of this batch.

## Ordered file results

| DIR | File | Before points/lines | After | Outcome |
| --- | --- | --- | --- | --- |
| 48 | c_main.c | 47/195 | 47/195 | CPU integration |
| 49 | c_oprnd.h | 9/31 | 9/31 | Operand mapping, width and bit-index fixes |
| 50 | c_tsksw.c | 2/4 | 2/4 | New task debug event |
| 51 | c_xcptn.c | 11/22 | 11/22 | Conditional-scope and trace fixes |
| 52 | call.c | 1/2 | 1/6 | Correct full TSS pointer load |
| 53 | ccpusas4.c | 14/288 | 14/288 | Mappings, access semantics and lease boundary |
| 54 | fpu.c | 1/4 | 1/4 | Rounding before integer conversion |
| 55 | iret.c | 1/2 | 0/0 | Restore original |
| 56 | localfm.c | 1/3 | 1/3 | Complete original vector types |
| 57 | ntthread.c | 5/36 | 5/36 | Completed retirement and native unwind |
| 58 | ntthread.h | 1/3 | 1/3 | Shared continuation declarations |
| 59 | ret.c | 1/2 | 0/0 | Restore original |
| 60 | printer_.c | 1/1 | 0/0 | Remove line-only difference |
| 61 | ev_glue.c | 4/86 | 4/86 | CHAIN2 and vector integration |
| 62 | evidgen.h | 3/8 | 3/8 | Direct accessors at async boundary |

Detailed group evidence: [operands](p15-operands-review.md),
[memory and continuation](p15-memory-review.md),
[return and video](p15-video-review.md). Batch102/687 becomes99/686:
net minus3points/minus1line. Three full points restored (5lines), with CALL's
necessary replacement increasing4lines. Review62/237,390/1809initial points;
175files remain. All62 reviewed files have now completed final-package verification.
Global nonguest1407:870byte-identical,1174nonerror-identical,233different,
1798points/33060lines (26721removed/6339added). Cumulative net reduction11/36;
gross restoration12/43. Guest1746 remains byte-identical.

## Cross-file corrections

The original IRET and RETF operand-width predicates are restored. Their former
tests used the replacement SS.B predicate as their expected outcome; that is
not independent proof of an original defect. Return-frame width and the later
RETF parameter adjustment are distinct. The latter still uses stack width.

CALL is different: its new pointer comes from the TSS. Intel's CALL operation
loads that pointer into ESP for both gate widths; SS.B controls subsequent
push addressing. Neither the old operand-width condition nor the local SS.B
replacement expresses that complete contract. The minimal correction uses one
SET_ESP and the existing descriptor, validation and push algorithms. The test
now covers both TSS widths, both gate widths and both target stack widths.
Source-level reasoning is independently documented in the agent review below.

printer_.c has no functional adaptation outside its empty excluded NEC arm.
The sole line-reset directive is removed under the owner's latest rule that
diagnostic displacement cannot justify retention. The original condition and
required #error remain. Consequently diagnostics after that empty arm shift by
one physical line: this is explicitly not claimed to preserve exact diagnostic
mapping. No exclusion is invented to hide the change.

## Verification status

Whole-file review and coordinated test changes are complete. Cached build and dual publication succeeded; stack48 and DPMI62 targeted cases
passed. Final-package Full33/33 passed, including desktop, audio, COMMAND,
WOW and DOS4GW gates. This closes the ten-production-file checkpoint.
Unrelated proposal, gallery and Win95 sound-test edits are preserved separately.
