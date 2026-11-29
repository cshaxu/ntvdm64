# S23 P1 delayed IRQ mask repair

[Final package and targeted-test receipt](s23-p1-result.json).

## Scope and evidence

Owner requests the side-session sound-card defect be repaired and delivered
before resuming the ordered mirror audit. The user sees Win3.1 Sound Blaster
1.5 installation reject IRQ5. This installation symptom is not yet dynamically
attributed; existing S21 DMA/WOW success does not cover installation probing.

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/base/mvdm/softpc.new/host/src/nt_eoi.c,
blob 9f4e9dae836b054e3b43a179923cc0da20fb2ab1, contains the defect at
original line491. The argument contract explicitly says bit mask.
DelayIrqQuickEvent supplies 1 shifted by IRQ number; IRQ5 supplies0x20.
The original non-MONITOR implementation shifts that mask by3 and incorrectly
selects the slave PIC. nt_sbdsp.c DSP F2h requests delayed delivery, whereas
DMA completion requests immediate delivery. This explains why DMA-only
coverage cannot exclude the defect, not proof of the driver's exact path.

Repository call search finds one C caller, DelayIrqQuickEvent; header
declarations and export profile entries are not additional call sites.
The exported function continues to accept multi-bit masks.

## Minimal implementation

Keep the lock, delay-bit clear and actual PIC implementation. Select the
slave by mask bits8-15; if it does not dispatch, select the master by bits0-7.
This preserves the original monitor branch's slave-first, single-dispatch
ordering without importing its kernel operations. A slave dispatch already
feeds the master cascade through ica_interrupt_cpu, so do not repeat it.
Zero mask does not dispatch. No IRQ5, driver-name or system-version special
case, callback layer, queue, or additional state is introduced.

All8 excluded branches remain unchanged. Added line492 mapping preserves
original lines after the adaptation. Mirror delta is1point/5lines:
nt_eoi.c6points/10lines becomes7points/15lines. This is covered by the standing
owner approval for one necessary point below100lines.

## Verification and limitations

The existing softpc_ica_lock_fixture links the real production nt_eoi object.
Its PIC witness checks IRQ5, IRQ7/8 boundary, IRQ15, mixed masks, absent pending
input and zero mask. It checks delay bits before scan and no dispatch before
release, retaining the real lock contention test. Eight release cases pass.
This fixture witnesses scan/dispatch calls; it does not replace guest testing.

Extend the existing independent DOS audio probe with DSP F2h before DMA.
Require exactly one delayed IRQ, then separately count DMA completion and
observe actual500Hz/1000Hz output. No original guest binary is changed or built.
The existing guest-audio Full gate consumes this probe automatically.

Cached full build and dual publication completed;26 destination hashes match
build/t485-s23/runtime1. Published-package DOS probe reports DSP2.01,
reset170, F2 delayed IRQ count1 and DMA completion IRQ count1, with actual
500Hz/1000Hz output. WOW multimedia output/buffer lifecycle and Win16 timer
callback/cancellation also pass. Owner requests this small five-step delivery
and parallel manual testing, followed by resumed mirror audit. Win3.1 driver
installation remains for actual verification; do not claim it passed from
the native or DOS probe alone. No Full rerun is claimed for this P.

Full raw-object census under build/t485-s23/irq/census has zero unresolved
original/exclusion mappings. Non-guest total1340, byte-identical801,
nonerror-identical812, differing528, points8203, lines45669. Pre-commit values
are1340/801/812/528/8202/45664: delta0/0/0/0/+1/+5. All1746 guest originals
remain byte-identical to XP. No winnt.zip change.

This urgent point does not mark the whole nt_eoi.c audit complete. Resume
the DIR-ordered review at dbgdll/excptn.c after recording dbgdll.c's ABI result.
