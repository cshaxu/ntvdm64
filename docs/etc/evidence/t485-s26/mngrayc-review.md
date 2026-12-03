# File74: mngrayc.c

Pinned XP SP1 blob a0107f672ad707b0c02448c26e71ce8af3d7405a.
Nonerror9points/20lines ->3points/9lines, minus6/11. The two original #if0
arms remain excluded with #error at original height.491 retained nonblank
original lines retain their logical numbers; original LF/EOF remain.

## Restored and simplified points

X07801/X07805/X07806: remove the added C __try/__finally and restore the
original RtlEnter/LeaveCriticalSection sequence. Both production and fixture
compile the state drawing body with control-draw-state/precomp.h, which
defines those calls as no-ops: scratch DCs/bitmaps are invocation-local.
The real resource owner is B wow_control_draw_state, whose existing outer
__finally restores TLS/viewport and releases owned objects on exceptional
callbacks. C's extra finally protected no resource. It was not necessary
merely because an older adaptation had used it. Existing nested, concurrent,
exception and borrowed-bitmap checks verify the actual owner.

X07802/X07803: restore excluded-body heights and remove redundant markers.
X07807: merge the two added selection frameworks into one
!WOW_ORIGINAL_BUTTON_BLIT_ONLY range around DrawStateA/W and BltColor.
There are exactly two product compositions: state drawing and Button blit.
The former includes the whole body, the latter only BitBltSysBmp. Remove the
now-unused WOW_ORIGINAL_STATE_DRAWING flag from product and fixture builds.
No algorithm or equal-complexity implementation is moved elsewhere.

## Three residual points

X07800/X07808 are the single compile-profile boundary. Button invocation
resources are not DrawState resources, including when one is nested inside
the other. The two existing headers bind original BitBltSysBmp to the
appropriate current atlas; the Button profile renames only that symbol.
Compiling DrawState/BltColor again in the Button object would duplicate
symbols and bind their private drawing state to the wrong resource owner.
One contiguous conditional is sufficient; the prior extra framework is gone.

X07804 retains the bitmap-selection failure branch. On successful selection,
wow_control_draw_select transfers the new bitmap into the current owner's
owned_gray_bitmap. On failure it deliberately does not transfer ownership.
The newly allocated bitmap must therefore be deleted by this original-body
call site before leaving. Without the branch the old bitmap remains selected,
the new bitmap leaks, and the reported scratch dimensions advance falsely.
This is a concrete ownership failure, not a general desire for extra checks.

The existing real-GDI fixture now injects both NULL and HGDI_ERROR at the
scratch-growth selection, asserts that the exact untransferred handle has no readable bitmap entity after deletion, and verifies unchanged GDI object count and restored TLS. It reuses
the existing draw-state-failure.h seam, adds no product failure path, and
retains nested/concurrent/exception tests. Original functions still provide
the drawing algorithm. The remaining9lines stay pending S26 owner decision.

## Delivery

P28 builds the complete cumulative batch, publishes both locations and runs
the existing control cohort and real SOL Options gate. Final results belong
in the P28 receipt; the source audit alone does not assert delivery success.

P28 validation passed after correcting the test liveness query: GetObjectType
can still return the deleted handle type; GetObjectW returns no entity.
Both failure results and total resource counts pass. Initial failure logs retained.
