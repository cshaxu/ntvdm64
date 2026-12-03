# File81: user.h

XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/windows/core/ntuser/inc/user.h,
blob842143d337dd84330b25abb2ecc71a73262fb0dc,
SHA256 c5969b024b98c0bbe41a4f91ea278cd03bea59780d09a1f73377a96eb02993b7.

Restore the exact original bytes, including all original types, declarations,
conditional branches, LF and EOF. Raw and non#error differences18points/65lines
become0/0, delta-18/-65. No excluded branches or diagnostic resets remain.
All18 records X07899-X07916 are completely restored and verified. See [P35 receipt](p35-result.json).

## Cause, original feasibility and whole-file solution

All differences were additional subset/reentry guards and associated #line
resets. They allowed repeated inclusion of user.h, with WND/CLS, DIALOG and
control wrapper bodies revealed in later passes. This solved declaration
ordering in the current composition, not an original USER algorithm defect.
The existing adaptation's reliance on the passes is not necessity evidence.

The existing wow_user_client_view_layout.h already owns all forward declarations,
scoped private names and fixed x86 original layout assertions. Let it include
the existing private USER declaration facade and kbd.h prerequisites, followed
by the untouched original user.h once. Keep its existing scoped thread/process
pointer aliases and ordinary include guard. No original declaration body is
copied to B. Remove the subset selectors and the unguarded
opennt_user_multipass.h helper rather than relocating its conditional framework.

All active source/test/build consumers now include that existing layout owner.
The native control-client composition uses the existing PWOW_CLIENT_THREADINFO
spelling for PTHREADINFO after the scoped original include. This one type alias
is needed because the same source-shaped private name has a distinct cleanup/
input adapter meaning elsewhere. It does not create a thread, state or callback.
The first original-header compile exposed precisely the missing outer spelling
at GetAppCompatFlags; binding the existing type in that control composition
resolved it without altering any mirror function signature.

Remove obsolete selectors from the actual fixture/build entry points as well.
The declaration fixture still includes the owner repeatedly to verify the
original guard; it no longer forces that guard off. Generated dialog-finalization
source uses the same existing owner once. No second parser, layout implementation
or state machine is added, and modern host dispatch is unchanged.

## Point-by-point disposition

X07899 initial subset guard; X07900/X07901 WND body boundaries;
X07902/X07903 SBWND boundaries; X07904/X07905 CLS boundaries;
X07906/X07907 DIALOG boundaries; X07908/X07909 MDIWND boundaries;
X07910/X07911 DESKWND boundaries; X07912/X07913 BUTNWND boundaries;
X07914/X07915 IMEWND boundaries; X07916 ending flags/globals reentry.
All are removed, retaining the original declarations at their original locations.
No residual point enters pending decisions for this file.

## Verification

Exact raw-byte comparison and SHA256 pass. Eleven actual product compiler
profiles pass: EDIT, RTL initialization, dialog manager, private word reader,
private word setter, resources, chartran, random, control extent provider,
default-window bits provider and default client. Their original layout asserts
remain active. One profile-selection script named button.c (the real file is
btnctl.c); it stopped before running that extra batch. The corrected five-profile
extra batch completed. This script error is not a compiler result.

Evidence: build/t485-s26/p35/source-review.json, original bytes/preimages,
profile logs and associated-inputs.json. Final cached build0,dual26,controls42/42,
three class gates and real SOL Options pass. No Full repeated under S26 cadence.
S26 remains active at81/99 delivered.

## Final package test attempts

Cached full build and dual-location publication completed successfully. The
first test launcher used the system legacy PowerShell, which lacked Get-FileHash;
no product assertion ran. The current pwsh retry reached native fixture compilation
and found the modal lifetime fixture's synthetic WND conflicted with the restored
original WND. The fixture now uses the original WND/DLG, with synthetic liveness
kept as three fixture-local booleans and handles in the original HEAD field.
All modal retirement/control-flow assertions are retained. Product code and the
published package are unchanged by this fixture correction. Relevant retry passed:42/42 controls, three class gates and real SOL Options;
no Full is started. Original failures remain in the P35 evidence directory. The second fixture build also exposed its obsolete /DWOW_USER_CLIENT_VIEW_LAYOUT_H flag; removing that artificial guard skip completed the ordinary original-header composition.
