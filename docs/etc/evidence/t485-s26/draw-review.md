# S26 file92: draw.c

Source review, cached build, dual publication and targeted acceptance complete; [P44 receipt](p44-result.json). Initial7points/495lines; local candidate6points/57lines (-1/-438).
XP blob16f15ca95b18b7efd7d05dd89e75f252bde85885; no excluded branches.

## Whole units recovered locally

FillRect, InvertRect, DrawEdge and the RealDrawFrameControl drawing body are
restored from the fixed original bytes. Two BitCount expressions also return
to the original spelling: the existing wow_edit_context union already exposes
the same captured value as both BitCount and screen.BitCount. No new state is
needed. Three gray-brush expressions still use the existing process-owned
brush because the invocation context has no hbrGray member.

The real product compiler profile first showed that missing UserPatBlt and
three font/background aliases were ordinary existing public GDI services,
not evidence for deleting their original callers. The aliases match XP
rtl/userrtl.h. Two private menu constants match winuser.w:3006-3007.
Local names for FillRect/InvertRect/DrawEdge prevent conflicts with native DLL
imports; the existing precompiled interface already uses this convention for
DrawText. No original geometry algorithm is copied into compat.

The four-body bounded compile passes after those bindings, without candidate
C4013 or pointer-conversion warnings. The two original-source files sharing
the product control-drawing interface (client/rtl drawtext.c) contain no calls
to these three renamed APIs. Full link and runtime verification are pending.

## Boundary still under final review

The outer DrawFrameControl USER API-hook wrapper is separate from its recovered
RealDrawFrameControl body. The original client/usercli.h BEGIN_USERAPIHOOK
checks native USER hook state, loader-lock context, invokes the load-hook
service and pairs _BeginIfHookedUserApiHook/_EndUserApiHook around guah's
provider. Those are native USER ownership, not GDI leaves. Restoring the
drawing body does not fabricate a parallel theme-hook lifecycle. The original
_USERK_ split wraps both public and Real entry signatures; the retained client
body uses the Real signature directly and records the omitted wrapper and
matching endif as source differences rather than inventing an exclusion arm.

The existing fixture now exercises the original functions instead of mocking
them. It checks edge geometry, pseudo-brush decoding, failed fill propagation
and two real GDI inversions. Its first link exposed a missing test-only
UserDeleteObject alias; the corrected fixture builds and runs with0 failures.
Final code cached build and dual publication pass. Character/state drawing
and real SOL Options verification also pass. Diagnostic mappings have
0 mismatches. No Full before all99 S26 files complete.

Evidence: build/t485-s26/p44/draw.original.c, draw.before.c, draw.diff,
draw-{fill_invert,frame_edge,resource_fields,three-restored,four-restored}.log,
their exit records, and draw-candidate2-census. Earlier trial warnings are
preserved; later compile success is not relabeled as final product acceptance.
