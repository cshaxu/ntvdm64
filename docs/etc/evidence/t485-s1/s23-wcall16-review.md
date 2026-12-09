# S23 P84 callback owner review

File349 src/mvdm-host/wow32/wcall16.c; fixed XP object
a21a33595afbd7a75cd429286fb9aef071f85e36. Nonerror12/72 becomes5/66,
61added/5deleted. Raw21/240 becomes30/349 because excluded-body padding
restores original retained-line positions. Nine existing #error directives and
all nonblank non-line source tokens are unchanged. This is a format-only edit.

## Dispositions

X06469/71/72/75/77/78/79: restore original conditional extent, removing
standalone line-compensation fragments. X06471 joins the necessary diagnostic
correction attached to X06470; it is not an independently retained adaptation.

X06470 (now4changed lines) and X06473 (5): original WOWCallback16 ignores
CallBack16 failure and returns its initialized argument length; original
WOWCallback16Ex returns TRUE unconditionally after the call. The selected
modern host CallBack16 in compat/wow_user_native_extension.c can refuse
wow_task_callback_enter/resource_cleanup_enter before calling guest code.
These predicates enforce actual task lifetime, not a fabricated alternate
execution path. Preserve explicit failure propagation. The existing
wow_public_callback_rejection_fixture.c exercises the real public bodies with
a rejecting dependency and checks zero/FALSE, last error, original output
store, invalid-size prevalidation and no guest entry. This is a concrete
source counterexample, not a claim that the fixture was rerun in P84.

X06474 (2): retain the original body under wow_original_CallBack16 so the
public-shaped CallBack16 can own the modern lifetime admission scope. The DLL
entry bridge binds wow_original_callback_guarded to that original body. Direct
renaming back would collide with the B public entry or bypass its lifetime
scope. The original frame algorithm remains in its original file.

X06476 (1): retain #line706 after the original empty FASTBOPPING arm. The
unselected arm is explicitly rejected with the existing #error; unlike other
arms, it has no original body slot that can hold this directive without
inserting a line. No new exclusion condition is invented. This diagnostic
line supports the existing architecture-profile exclusion; it is not a
justification to retain any functional deviation. The #else directive itself
is physically displaced from705 to706, but the selected statement SaveIp and
every other matched retained non-directive line preserve original diagnostic
positions. The layout checker examined568 matched nonblank lines; its sole
directive displacement is explicitly accounted here, not hidden as zero.

X06480 (54): the two appended providers preserve synchronous call lifetime.
The resource-ID classification is consumed only when the current task has
TIF_INCLEANUP; it permits original kernel resource services through the
existing cleanup scope, not application callbacks/launches. IDs correspond to
original wow16cal services and include directory services. The guarded provider
captures the current caller's stack/control state, invokes the original
CallBack16, and restores that continuation only on abnormal termination and
only while the worker remains active. Original CallBack16 changes TD frame
pointers before executing the guest and restores them only after normal
return. A native exception bypasses that tail. Moving the same wrapper to B
would expose the original TD fields there or require an equivalent callback
surface; folding it into the original function would spread mirror changes
through its frame algorithm. Current wrapper keeps the original algorithm
intact and does not snapshot devices/CR3 or introduce a second scheduler.

Five residual blocks remain pending owner decision. Original-first review
does not approve retention. There are no unconditional original omissions
introduced by this batch. Verification targets: existing
verify-wow-native-extension-boundaries.ps1, verify-wow-original-callback-frame.ps1
and verify-wow-callback-abort-ccpu.ps1 under test/integration/observation. Runtime/build
verification remains pending until the cumulative batch delivery.

## Mechanical experiment

The initial generic layout helper assumed excluded bodies were nonempty.
Its token check rejected a candidate before writing. A later candidate was
withdrawn to the exact before image because the directive mapping check needed
the empty-arm case above. Final restoration applies all edits in descending
original offsets and preserves #line706. No failed candidate was built or
published. The final meaningful-token comparison passes.

## P84 delivery

Cached full build0,dual26 hashes,six core groups and Full32/32 passed.
[Receipt](s23-p84-result.json) supersedes local delivery status above.
350/429 delivered; batch-8points/-7lines;42 residual rows pending.
