# S26 file49: clglobal.c

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89;
windows/core/ntuser/client/clglobal.c. Original SHA256
 a2df1035770b0ed7e258dbd02757583981453e713701266d24faae874072f85e.
Final source SHA2565363cac776b1475e47173393baf5a3791212f722e7cf555e851fdf1f3ebfba37.
Nonerror8points170lines ->5points161lines: reduction3points9lines.
Raw8points190lines remain; three original DBG/_JANUS_/MESSAGE_PUMP_HOOK
excluded arms retain their #error and are not counted as restored code.

## Per-point review

| ID | Initial original location and size | Conclusion |
| --- | --- | --- |
| X07624 | 19; -1/+5 | Restore original precomp.h spelling; unit-scoped assembly header selects the same two existing ABI/layout headers. No new implementation. |
| X07625 | 51; -1/+1 | Restore original PSERVERINFO gpsi. Unit-local build name wow_user_gpsi preserves separate original USER and WOW module storage. |
| X07626 | 100; +1 | Retain #line100: removing it misnumbers10 uniquely identified retained code lines. |
| X07627 | 112; +1 | Remove redundant #line112;87 retained-code checks show no mismatch. |
| X07628 | 125; -6/+1 | Pending: six original default DispatchLocal initializers require original native allocator wrappers, not Win16 callbacks. |
| X07629 | 157; -34/+1 | Pending: guah is private USER32 hook machinery, not a public native API table. |
| X07630 | 220; +1 | Retain #line220: removing it misnumbers10 retained code lines after the excluded hook branch. |
| X07631 | EOF251; +117 | Pending: typed original-layout callback storage and guest registration exchange. Original client.c return contract cannot directly serve guest address space. |

## Restoration and negative controls

Local diagnostics live in build/t485-s26/clglobal. current-final compilation
passes with actual product flags. Dispatch declarations were taken unchanged
from original usercli.h: the declared candidate compiles, but product linkage
fails all six DispatchLocal symbols. Original clinit.c:1166 onward provides
native LocalAlloc/ReAlloc/Lock/Unlock/Size/Free wrappers with hInstance and
additional output parameters. The current edit-memory binding consumes the
WOW32 registered W32Local callbacks, whose guest memory semantics differ.
Casting native Local functions to those callback signatures is ABI-invalid.
Importing full native USER initialization or adding six duplicate wrappers
would enlarge the implementation closure merely to erase this omission.
The six original globals cannot be restored alone; this is a pending boundary
choice, not evidence that the original algorithms are faulty.

Original clmsg.c ForceResetUserApiHook checks ghmodUserApiHook and
_InsideLoaderLock before ResetUserApiHook(&guah), then clears gpfnInitUserApi.
_EndUserApiHook coordinates gcCallUserApiHook/gcLoadUserApiHook, the hook
critical section, and deferred module release. Restoring guah alone fails
its private type and Real* provider references. Native USER32 export inspection
finds none of RealDefWindowProc, RealGetScrollInfo, ForceResetUserApiHook or
DefaultOWP. Aliasing these to public APIs would bypass the original hook lifecycle;
importing the native USER subsystem is outside this selected WOW closure.
The native system remains owner of its actual hook machinery. The omission
remains pending, not an approved blanket deletion of unused code.

The gpsi raw restoration both compiles and links: MSVC coalesces its tentative
COMMON symbol with the strong DWORD gpsi in mvdm-host/wow32/wow32.c:139.
That is not a linker failure. The latter receives the guest shared address at
WOW initialization, whereas this original USER variable is a native PSERVERINFO.
The per-unit compile name separates original module storage without source diff,
new state transitions or renamed public exports. Both candidates were linked;
final object confirms _wow_user_gpsi as its COMMON symbol; final linkage\nremoves this unreferenced variable while retaining _gpsi from wow32.c.\nNo two retained addresses are claimed.

Deleting X07631 compiles, then fails six actual entry-bridge provider symbols.
More importantly, original client.c:2782 UserRegisterWowHandlers copies incoming
callbacks into original USER globals, assigns private/native outgoing functions,
and returns &gSharedInfo. The current B registration bridge validates inputs,
requires a ready guest desktop/shared view, invokes the typed C exchange and
returns mvdm_softpc_wow_page_domain_guest_shared_info. Returning a host pointer
would violate the original guest consumer's address contract. WOW32 supplies
W32Local*, window and task callbacks; the C exchange retains their original
layout and the FNID class mapping. B uses narrow typed callbacks rather than
including private original layouts; F binds the immutable provider before attach.
Current setter/getter, lifecycle capture, window callback and edit-readiness
checks all read the same copied input table. No queue or parallel state machine
is introduced. Moving the117lines wholesale elsewhere would shift complexity,
not minimize it; restoring client.c alone would not preserve the guest mapping
and native provider boundaries. Keep the explicit residual pending owner decision.

## Verification scope

Three original excluded arms remain;87 uniquely identifiable retained code
lines match original logical positions. Conditional directives within excluded
replacement frames are excluded from this line-position test. Diagnostic
candidate failures are not passing product tests. P16 final cached build,
independent publication and targeted registration/lifecycle and real Win16
controls are required before the three restorations count as delivered.
Full remains deferred until all99files. Original guest and lib-nxvm unchanged.


## Final P16 verification

[Receipt](p16-result.json): cached full build, dual26, native lifecycle/class
and real Win16 controls pass. Final object separates USER pointer naming; the linker removes its unused
COMMON symbol and retains the WOW guest-address global from wow32.c. Three restorations delivered; five residuals remain
pending. Source census3101 and all published hashes rechecked.
