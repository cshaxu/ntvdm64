# S23 USER tail review

P100 begins with ordered files422-423. Fixed XP identities and complete-file
proofs are retained under build/t485-s23/p100. The completed delivery and its limits are recorded below.

| File | XP blob | Nonerror before/after | Raw before/after | Checked original nonblank lines |
| --- | --- | --- | --- | --- |
| wow32/wusercli.c | 4d734ad76a3d3d3868cae944b011e3dc5f311d71 | 1/1 -> 0/0 | 2/3 -> 1/2 | 480 |
| wow32/wutbl.h | 14eaab9925eff30b723745cc327ec650bddd164b | 1/1 -> 0/0 | 2/3 -> 1/2 | 17 |

X07287 is the redundant #line658 following the existing HACK32 alternative.
X07288 is the final #line25 following DEBUG_OR_WOWPROFILE with no subsequent
declaration. Original selected tokens and logical lines are unchanged;
original conditional boundaries and proved #error exclusions are preserved.
No pending retention is introduced. Pure layout changes accumulate per owner rule.

## wutmr.c X07289

File424 restored to raw XP object b41c0a17ff65d517f1d3d3d0f0ade24616eee6f7,
SHA2568cae5383bdea1b8590ba136759790b1f4279e522d8a2ab4bc13c87c8365cac4b.
Nonerror and raw1point/2lines to0/0. No exclusion or #line remains.

The old timer-specific wrapper paired task/USER borrow scopes. Current
compat/wow_user_native_extension.c::CallBack16 already pairs task callback
entry/leave. The original timer body reads native slot/list metadata and
copies parameters to its stack before calling that common entry; it does not
read guest/USER borrowed objects there or touch the timer record after return.
CallBack16 acquires ownership before the provider enters guest execution and
restores it on every return/exception. Its existing cleanup admission remains.
No timer-specific state, alias mapping or second scheduler is necessary.

Removed compat/wow_timer_callback.c and its private header, binding calls in
the DLL composition and CCPU fixture, build object and wrapper-only fixture.
The old mock test proved wrapper ordering, not necessity; it is replaced as
coverage by the existing independent win16_timer_probe.asm through the shared
Win16 probe runner's UserTimer option. Ordinary DispatchMessage and native
MessageBox each dispatch the original timer; the callback cancels its exact
ID, invokes nested EnumFonts and returns through the modal loop. The receipt
checks both phases, two cancellations, two font reads and final proc cleanup.
Original guest files are neither modified nor rebuilt. The independent probe
is a test input. The CCPU/window lifecycle regression remains required.

## Delivery

Cached full build0,dual26,actual original USER timer ordinary/modal callbacks,
exact cancellation2, nested font calls/reads2, normal exit0, real CCPU window
borrow/lifecycle and final-package Product8/8 passed. The dedicated former
wrapper is unnecessary for these actual paths; original timer code is restored.
Common CallBack16 scope is retained unchanged. No original guest is modified.
[Receipt](s23-p100-result.json) preserves guest phases, package/input identities
and limits; cancellation races beyond these explicit assertions are not claimed.

424/429 reviewed and delivered;5 unreviewed. Initial7289/7321 points examined,
32 unreviewed; pending1344 unchanged. Cumulative reduction6032points/7723lines.
Global1340files,799byte-identical,1064nonerror-identical,276different,
2264points/39358lines (deleted32347/added7011); batch-3points/-4lines.
Last Full420 remains P98; next Full is S23 closure.
