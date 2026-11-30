# S23 P50 keyboard controller review

Ordered file219: softpc.new/base/keymouse/keyba.c, fixed XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89. Original blob and all original/current
point identities are in [point record](s23-keyba-points.json).

## Complete-file disposition

The 220 initial nonerror points contain numeric line fragments, misplaced
line/error fragments around existing exclusions, and24 functional groups.
Restore original layout in one whole-file pass, preserving82 original #error
branches and every selected nonblank code/comment line. No conditions,
exclusions, interfaces, functions or alternate implementation are added.
Line anchors remain only where actual adaptations change the original layout;
they are not independent evidence for retaining a functional adaptation.

The two independent flags describe read60h and normal IRQ1 acknowledgement for
the same existing controller slot. No queue, secondary controller or new input
state machine is introduced. All existing algorithms remain in their owners.

| Initial IDs | Responsibility and necessity | Smallest retained form |
| --- | --- | --- |
| X02329 | Imports B's neutral history carrier/reset interface, used by the groups below; B implementation owns nt_keyboard_history and reset uses the existing C callbacks. | One include and two actual provider declarations, no F dependency. |
| X02333 | Current slot needs both read and EOI facts; one can precede the other. | Two controller-local flags. |
| X02382,X02383,X02384,X02387 | Identify actual raw input across the existing 6805 ring, distinguish internal replies, and clear obsolete metadata. Original byte counts cannot identify the raw event after translation. | Parallel metadata on existing slots, no second byte queue. |
| X02391 | nt_event.c CalcNumberOfUnusedKeyEvents needs the actual unused raw selection before reset/return. Consumed output awaiting EOI is not unused input. | One accessor over original ring/held/prefix/output state and B's bounded selector. |
| X02392,X02403 | Original reset empties device state but can leave a delayed/PIC user-origin IRQ which replays a returned key. | Capture the user-origin predicate before clearing; call existing B reset after clearing. No unrelated internal response is cancelled. |
| X02416,X02421,X02463,X02464 | Scan-disabled held input must keep its raw origin across replay; later internal activity must not inherit that origin. | Tags on existing held slots, replay binding and clearing. |
| X02467 | After early EOI, do not issue a duplicate interrupt for the unread output slot. | Include the acknowledged fact in the existing delay guard. |
| X02471,X02472,X02473 | Original EOI unconditionally retires unread output; Win95 VKD/VPICD can EOI before port60h. Negative reset cancellation is distinct from normal EOI. | Preserve the slot until both facts hold, retaining existing continue_output/delayed IRQ sequence. |
| X02475,X02508 | Each newly latched byte and reset start fresh read/EOI facts; output carries its origin. | Reset facts in the original slot lifecycle. |
| X02490,X02498 | C0 needs input_port_val, and direct controller replies must update the NTVDM-visible output/status. Otherwise port60h sees stale data. | Existing reply variable and output latch assignments. |
| X02494 | CCPU40 owns a LOCAL cpu_interrupt_map; original direct map mutation is not its exported reset ABI. | Existing cpu_interrupt(CPU_HW_RESET,0), no CPU30 profile or exported private map. |
| X02501 | A translated break prefix is still pending raw input before its second byte arrives. | Existing prefix-origin field, cleared by the existing selector lifecycle. |
| X02516 | If EOI happened first, the actual port60h read must retire the slot exactly once. Port64h status reads must not consume it. | Read fact and existing continuation at the data read site. |

All24 groups remain pending owner disposition. Their count is not a blanket
approval. No new ABI/algorithm retention is justified solely by another local
adapter's need. The histories answer a modern Console handoff requirement;
read/EOI and reply latching repair concrete device behavior; CPU reset uses the
selected original provider's public operation. Removing functionality with no
equivalent owner would break these independently observable contracts.

## Evidence and limits

Reused evidence remains valid for unchanged selected bodies:
[S10 actual controller/PIC90 and original alternatives](../t485-h-repair/s10-p3-keyba.md),
[early EOI experiment and production contract](../m0-t460-s3-keyboard-early-eoi-plan.md),
[input handoff/reset chain](../m0-t423-s16-typeahead-handoff.md), and
[bounded origin/return contracts](../t484-s3-keyboard-contracts.md).
Actual current source confirms nt_event calls PendingKeyboardHistory before
reset/return and B owns the carrier. mvdm_keyboard_reset_pending_irq invokes
existing registered delay/cancel operations, without an F symbol or new queue.

Fresh current-function projection tests: build/t485-s23/p50/keyboard-contracts-final
passes return, BIOS join, device-origin and unused-key return after the final
mapping correction. These compile actual current projections and B history,
with bounded event/device dependencies. They do not replace final-package or
actual-object controller/PIC verification, which remains required at delivery.
The earlier keyboard-contracts run is preserved as pre-final-anchor evidence.

The layout comparison proves selected nonblank text and all82 error markers
unchanged. One moved output_full assignment is explicitly remapped to XP2460.
The equal-text alignment tool finds a duplicate CPU reset call at XP2847 in an
excluded CPU30 branch; the selected replacement correctly maps to XP2849,
the original direct-map operation. This is not a reason to restore CPU30.
No guest source/media change or runtime behavior change is claimed.

Product cached build, publication and final-package tests are still pending;
this layout-only change accumulates with the eight preceding headers. The next
file is keybd_io.c; complete it before the220-file Full checkpoint.

## Current complete-file counts

220points/308lines become24points/81lines: -196points/-227lines.
Local batch files211-219 totals -227points/-258lines.
Global1340/797/953/387 files,6265points/44601lines (33275removed/11326added).
Progress219/429 files,2547/7321 initial points including five coupled points;
4774initial points remain. Pending530, approved0. Delivered reduction remains
1803points/2220lines; local batch is not delivered. No unresolved conclusion
remains within this completed file. Product gates remain pending.

## Final P50 checkpoint

[P50 receipt](s23-p50-result.json) records cached full build0, dual26 verified hashes, source3086/guest1746 identities, UUID-only test derivation, actual controller/PIC90/0 and Full32/32. Earlier local/pending wording records the pre-validation checkpoint. Whole batch restores299points/330lines; cumulative delivered2102points/2550lines. Remaining adaptations are not claimed owner-approved.
