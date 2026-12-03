# S26 file51 in progress: clmsg.c

Initial nonerror15points1997lines, raw20points2081lines;6original excluded
arms retained. First3points locally restored: current12points1989lines.
No full batch build, publication, final tests or commit until the complete
file and all coupled changes have been reviewed.

X07635 original12 +4: original userrtl declaration header had been inserted
after FindNCHit was redirected. Order original declarations before the existing
binding header in default-precomp.h instead; remove the mirror undef/include/
redefine/line sequence. Actual product-flag compilation passes.

X07636/37 original24/25 +2 each: retain the existing generated msgdef.tpl
PROTOS_ONLY profile through the per-unit build flag. Restore original messages.h
include without source toggles or line anchors. The only source uses of this
flag are the original generated template's function tables. Removing the profile
entirely fails on fnDWORD and other fn names. Original usercli.h defines these
through NtUserMessageCall; private thunk-table restoration is not inferred from
that missing-declaration error alone. This change preserves the admitted compile
profile and runtime code rather than inventing an alternate syscall provider.
The final first-three-point unit-profile control compiles successfully.

Evidence under build/t485-s26/clmsg: before.c/original.c, baseline.log,
header-order.log, full-table.log, unit-profile.log, measure-first3. Failed
full-table control is not a passing product test. Original guest/lib-nxvm are
unchanged. Counters distinguish3local restorations from156already delivered.

Remaining X07638-X07649 must be reviewed before the batch is built. In
particular inspect all code units inside the large omitted regions, not only
the first failing function; an unused harmless function is not deletion evidence.
Keep pending decisions reserved for demonstrated source/ABI/runtime boundaries.

## Complete-unit restorations and boundary controls

X07638: original UserCallWinProc/UserCallWinProcCheckWow/UserCallDlgProcCheckWow
require the native USER thread's Win32ClientInfo, activation-context and
USERAPIHOOK before/after callbacks. The actual support TEB is a finite carrier
with no native USER thread-info layout. Native USER dispatch reaches the current
WOW bridge in wow_window_words_binding.c, where the retained original-shaped
window view and guest callback lifetime are already explicit. Adding private
fields or a second hook lifecycle cannot safely recreate the native owner.
All three unmodified functions fail on the missing native owner/type contract.

X07639: full region compilation separately exposes server procedure arrays,
USER thread-info and hook ownership. Desktop/menu prefix with original
ValidateHwnd declaration compiles but real product linkage fails @ValidateHwnd@4.
Its original kernel-owned WND provider cannot be replaced with an unchecked
handle cast. Scrollbar helpers require private SBCalc and NtUserSBGetParms.
SendMessage/Timeout use original PTI, hook and client-worker tables and private
FNID sends; the admitted default-window provider accepts only its own FNID.
Init/Clear/Reset/ForceReset/EndUserApiHook require the native hook module, loader
lock, active-call count and delayed-unload owner; do not duplicate those states.
This does not justify deleting CopyMsgMask or DefaultOWP: both complete original
functions compile and their combined candidate links against238product objects.
They are now restored; remaining regions map to X07639/X08294/X08295.
The existing excluded LAME_BUTTON arms remain outside this review.

X07640: three original unused IME locals compile unchanged; restored directly.
Combined source/control link succeeds. Final whole-file tests remain pending.
Current file13points1946lines versus initial15/1997: net reduction2/51.
Four original point restorations and one partial restoration; do not count
X07639 as fully restored. Six of15original points reviewed; nine remain.
Additional evidence: blocks.cmd/logs, desktop-menu-link.log, copy-mask-link.log,
measure-units and original source ranges812-829/1072-1094.


## Latest local checkpoint

Also restored original LAME_BUTTON block780-811, adjacent to CopyMsgMask.
This was an unconditional deletion, not one of the6existing error replacement
arms. Its original conditional remains inactive; selected-profile compilation
passes and existing error restrictions remain. Current13points1914lines,
net reduction2/83 from15/1997. Six original points reviewed, nine remain;
X07639 is partial, with three remaining regions totaling921lines.
Main/pending registers and current positions refreshed. No full batch build
or publication yet. Evidence: lame-preserved.log and measure-preserved.

## X07641 and X07642: original line anchors

Both points retain one added line and are pending owner disposition. Removing
the first anchor maps original statement1310 to1307; removing the second maps
original1350 to1330. The retained directives restore exact original logical
positions after the unchanged DBG and LAME_BUTTON error-excluded arms. Padding
with blank lines would enlarge the mirror difference. No production change.
Evidence: build/t485-s26/clmsg/audit-anchors.py and anchor-evidence.json.
Current file13points1914lines, reduction2/83; reviewed8/15, seven remain.
50/99files complete;321/881original points plus6replacement points reviewed;
156whole restored delivered,4local,0approved,164pending,3measurement corrections,
560unreviewed. Non-mvdm724/29706; total non-guest2093/36131. Cumulative source
reduction including local154/3202. Whole-file delivery remains pending.

## X07643: synchronous destruction during WM_MOVE

Keep1point/2lines pending owner decision. The native SendMessage boundary can
reenter terminal cleanup; wow_window_words_terminal marks the retained state
destroyed. wow_user_borrow_client_state deliberately accepts a previously
borrowed exact allocation after retirement. Thus a later borrow is not a
live-window guard. The original following GetClientRect/WM_SIZE path otherwise
continues after WM_MOVE has retired this window.

Existing wow_default_original_fixture has explicit boundary doubles and marks
the WND destroyed during WM_MOVE. Compile/link/run controls use the same six
fixture objects, substituting only current clmsg versus removal of this guard.
Current exits0/failures0; restoration exits1/failures2 (lines31,94). This proves
the finite reentrant contract, not real USER/guest acceptance. Command/process
and logs: build/t485-s26/clmsg/guard-control*, guard-current*, guard-original*.
Product source is unchanged at this point. The test's original_default compile
profile now also receives PROTOS_ONLY, matching the product-unit setting restored
earlier in this file; no duplicate source conditional is added.

File reviewed9/15; remaining6. Current13points1914lines, reduction2/83.
50/99files complete;322/881original rows plus6replacement points;156whole
restored delivered,4local,0approved,165pending,3measurement corrections,
559unreviewed. Non-mvdm724/29706; non-guest2093/36131; cumulative source
reduction including local154/3202. Batch delivery still awaits the whole file.

## X07644 call-chain findings (not yet a disposition)

The WND module field is populated from GetWindowLongA(GWL_HINSTANCE) by
mvdm_softpc_wow_page_domain.c::page_domain_window_info; do not confuse it with
the separate CLS projection whose module is zero. Original HMODINST32 in
mvdm-host/wow32/walias.h packs h16 and GetExePtr16; it is not a PE HMODULE.
Pinned XP clres.c::LoadIconW calls LoadIcoCur, which uses WowGetModuleFileName,
FindExistingCursorIcon and ObjectFromDIBResource. Some original resource helpers
already exist in current clres.c, and wow_menu_resource_bindings.h already uses
the original registered resource callbacks. Therefore absence of the entire
resource capability cannot be asserted.

WU32LoadCursor expects an actual guest LOADCURSOR16 frame, including selected
resource bytes; it cannot simply replace the host LoadIconW signature.
The existing wow_private_user_load_create_cursor_icon uses
CreateIconFromResourceEx when resource bytes are supplied, but its no-bits path
calls LoadImageW with the given module. That is not evidence of a working packed
NE-module fallback. The N022 record explicitly does not claim resource-1 drag
icon fallback. Next review must decide whether the original one-line call can
use an existing complete provider without a second resource loader/cache.
X07644 remains the next ordered point; it is not included in the322reviewed
count or pending-decision additions. No resource behavior changed this turn.
## X07644 disposition: restore original

Restore the exact original LoadIconW(KHANDLE_TO_HANDLE(pwnd->hModule),
MAKEINTRESOURCE(1)) call. The prior substitution was defended using a packed
module limitation, but no concrete evidence established that delegating to
native DefWindowProc supplied that missing resource-1 capability. Do not retain
a difference merely because the original private loader is unavailable.

Native control with representative packed module12341234 returns NULL/error1812,
no exception. A separate invisible native window also returns NULL for both
native default and direct resource1 lookup; this limited result is not proof of
all icon behavior. Original loader analysis identifies the missing private
LoadIcoCur/cache/resource route, while existing registered resource helpers and
WU32LoadCursor are not a complete LoadIconW substitute. No new loader, parser,
cache or shim was introduced. Packed guest resource1 fallback is NOT claimed
verified by this restoration; the earlier N022 capability limitation remains.

The old fixture asserted a synthetic71 from the substituted provider. It now
expects the actual no-resource result0 after the unchanged XP compatibility
gates, with no additional native default call. Final fixture/guest tests await
completion of the entire file. Current production-profile single-unit compile
passes. Evidence: icon-boundary.c, icon-run-attempt1.log, icon-run.log,
icon-process*.json, icon-restored.log/exit, measure-icon in build/t485-s26/clmsg.

File15/1997 ->12/1912: reduction3/85, reviewed10/15. Completed files50/99;
323/881original rows plus6replacement points;156whole restored delivered,
5local whole restored,0approved,165pending,3measurement corrections,
558unreviewed. Non-mvdm723/29704; non-guest2092/36129. Delivered source reduction
152/3119, including local155/3204; separate measurement correction3/12.
All6excluded error arms remain; original call restores its own logical line.
No partial-file full build or publication.

## X07645 partial restoration checkpoint

Full original1763-2132 candidate fails the actual product compile. Errors include
support TEB lacking Win32ClientInfo and finite context lacking bKeyboardPref,
PUSIFlags and bLastRITWasKeyboard; some other errors are missing declarations,
which alone do not justify omission. Continue whole-unit/call-chain review.
Do not treat the first compile failure as a disposition for the entire region.

Restore the independent original WM_QUERYUISTATE branch2128-2132 (5lines).
It uses existing WND flag definitions and compiles unchanged. Existing outer
invoke_default routing still sends UI-state messages to native USER; retaining
this original branch does not introduce another state owner. No new provider,
guard or flag was added. Remaining omitted region stays one point; X07645 is
not fully reviewed, not wholly restored, and not newly pending a decision.

Evidence under build/t485-s26/clmsg: ime-full.log/exit (failure),
query-ui.log/exit (success), query-ui-range.json and measure-query-ui.
File12points1907lines, net reduction3/90. Non-mvdm723/29699,
non-guest2092/36124; cumulative source reduction including local155/3209.
Counts unchanged:50/99files complete;323/881original rows plus6replacements,
156whole delivered,5local whole restored,0approved,165pending,3measurement
corrections,558unreviewed. Current file10/15reviewed; X07645 ongoing.
All6error arms unchanged; query branch logical line2128 explicitly restored.
Whole-file build/publication/tests remain pending.

## X07645 completed review: independent branches restored

Restored original IME_CHAR1763-1787(25lines), IME_SELECT2044-2047(4),
IME_COMPOSITIONFULL2048-2062(15), QUERYUISTATE2128-2132(5). Total49original lines.
Existing wow_char_conversion_abi/OpenNtUserThreadCodePage supplies current-layout
code page; existing wow_edit_client_info supplies bound-task version. Headers
expose those existing contracts and SDK ime.h supplies legacy public constants.
No algorithm, private thread overlay or state owner added. The first char control
failed because original user.h overwrote the macro; explicit post-header binding
now matches the existing other control compile profile and succeeds.

Residual1788-2043(256removed+1anchor) couples composition/result forwarding to
default-IME selection, CLIENTINFO::dwTIFlags/TIF_DISABLEIME, private IMEWND.pimeui,
IMEUI.hIMC and parent/thread identity. Public ImmGetContext/CompositionString
already exist and are NOT the justification for this deletion. Native USER/IMM
owns these private windows and activation state; retained original WND views
cannot be interpreted as their IMEWND allocation. Recreating that state or using
a raw native HWND cast is not an ABI adapter. Original ImeWndProcWorker and
private validation dependencies have no selected runtime implementation.

Residual2063-2127(65removed+1anchor) reads original SERVERINFO keyboard preference,
PUSI flags and last-RIT-input state, then changes child/parent UI policy. Existing
invoke_default delegates UI state to native USER; the finite context does not
own the host RIT state. Missing constants alone are not the boundary evidence.
The four restored independent branches remain retained source even where the
outer native owner currently handles their messages.

X07645 remains partial; residuals X07645/X08296 total2points323lines versus
initial1point371lines (+1point,-48lines). Entire file15/1997 ->13/1864 (-2/-133).
All6error arms unchanged; anchors2044/2128 preserve restored original positions.
Current-file compile succeeds and replacing only its object in238product objects
links successfully (ime-fullnotice-link.exit0); no full batch/guest test claimed.
The finite default fixture now aborts unexpected task-version requests rather
than fabricating a task. Final tests will use completed-file source identity.

50/99files complete; file51 reviewed11/15;324/881original rows plus7replacement
points;156whole restored delivered,5local,0approved,167pending,3measurement
corrections,557unreviewed. Non-mvdm724/29656; nonguest2093/36081.
Delivered source reduction152/3119, including local154/3252.
Evidence build/t485-s26/clmsg/ime-full*, ime-select*, ime-char*,
ime-fullnotice*, measure-ime-final; prior failed control preserved.

## Final four points: source review complete, delivery pending

X07646 restores original MenuWindowProcA/W and comment,33lines. Remaining
CallWindowProc body2143-2226 is84removed+1anchor. The declaration-complete
control compiles, but real product link reports duplicate CallWindowProcW
against USER32 and absent HMValidateHandleNoRip, ValidateHwnd and
UserCallWinProcCheckWow. Native CPD/activation contexts remain owned by USER;
the current previous-procedure path preserves native handle and guest callback
identity. A missing prototype alone is not the retention evidence.

X07647 restores the original GetCPD comment and removes the test-only selection
frame. Remaining291removed+1anchor comprises native dispatch/queue operations,
using CLIENTINFO, PTI, activation contexts and thread-state selectors. Existing
finite foreground-thread binding is not a provider for the other selectors.
GetCPD itself now compiles unconditionally with its existing B native provider.
X07648 is fully restored locally. Existing control_slice generates the exact
GetCPD test projection from current mirror text; no maintained duplicate or
new product state. The attempted whole-object test link failed and its extra
/Gy setting was withdrawn. Final native fixture verification remains pending.

X07649 preserves the original GENERIC_INPUT logical line after the unchanged
BUILD_WOW6432 error exclusion; final-anchor.json proves the mapping changes
if removed. All six error arms remain. X07638 also loses its test-only opening
frame. No new runtime algorithm or outward provider has been introduced.

Final local file15points/1997lines ->12points/1817lines: reduction3points/180lines.
51/99files source-reviewed,328/881original rows plus7replacement points;
156whole restored delivered,6local awaiting final verification,0approved,
170pending,3measurement corrections,553unreviewed. File51 not delivered yet.
Non-mvdm723points/29609lines; nonguest2092/36034. Cumulative actual reduction
155points/3299lines including local; delivered remains152/3119.

Final current-source native controls: final2-controls-build.exit=0;
final2-default.exit=0 (original-default failures=0), final2-getset.exit=0
(dialog_getset_failures=0, conversions=4, style_writes=4). The first configure
failed on the obsolete clglobal '#line 112' projection terminator; use its
original following resource-table comment instead. No mirror was changed to
satisfy the test. Prior failure logs remain. P18 cached full product build
started; process identity is build/t485-s26/p18/process.json. Publication and
post-publication targeted acceptance are not yet claimed; no Full run.

## P18 final delivery evidence

[Receipt](p18-result.json): cached full build, independent dual publication
(13images,26hash checks), native control cohort and real Win16 guest controls
passed against this final code/package. File clmsg15/1997 ->12/1817, reduction
3points/180lines. Six whole restorations verified; partial restorations remain
in their residual decisions. 51/99files;328/881original rows plus7replacements;
162restored verified,0local,0approved,170pending,3measurement corrections,
553unreviewed. Non-mvdm723/29609; cumulative actual reduction155/3299.
All3101source identities checked. No Full or main integration.
