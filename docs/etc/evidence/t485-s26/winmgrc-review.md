# File80: winmgrc.c

Fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, blob
998e102edb1d8a72d7e8f0038e8e196f77e19e1a; original SHA256
a9b31fd4a33659794731499dd086c24012aebb00fc78323c453ab9b1bb5c54dd.
Raw and non-excluded differences are identical: no original #error arms.
Before7points/1894lines(1887removed+7added); after8/1798(1789+9).
Delta+1point/-96lines. This is restoration of complete original units, not
source deletion to merge blocks. The extra point is the unavoidable separation
of surviving omitted units by restored original content. It fits the recorded
standing small-point/line-increment authority; no new functional mirror
adaptation is introduced. Final cached build0,dual26 and related targeted tests pass; see [P34 receipt](p34-result.json).

## Restored and already retained units

Restore original GetAppCompatFlags PTHREADINFO parameter, RealSetScrollInfo,
IsWindowUnicode, ShowWindowNoRepaint, IsWindowInDestroy and IsServerSideWindow.
Restore the ALPHASTART/ONEFRAME and MINSCROLL/MAXSCROLLTIME constant groups.
Restore the adjoining AnimateBlend documentation with its original constants;
remove a redundant #line760 instead of fragmenting those adjacent units.
Existing FChildVisible, GetAppCompatFlags2, RealAdjustWindowRectEx,
TakeWindowSnapshot, AnimInc/AnimDec and AW_HOR/AW_VER remain original.
No duplicated animation helper remains.

ShowWindowNoRepaint requires only SWP_CREATESPB from original
public/internal/windows/inc/winuserp.h:765. Add that exact constant to the
existing B private-USER declaration facade. Its call reuses the existing
NtUserSetWindowPos -> wow_native_SetWindowPos boundary; no algorithm, callback,
state, syscall or provider is added. Other restored functions reuse their
existing typed view/native providers. Existing native API imports are not
rebound by the final restoration set.

## Complete omitted-unit decisions in original order

These are unconditional source omissions, not invented excluded configurations.
A missing consumer is never the retention reason. Private service ABI and real
native ownership are distinguished from the incidental adapter definitions.

| Original unit(s) | Concrete boundary and countercheck | Disposition |
| --- | --- | --- |
| GetWindowWord | WU32GetWindowWord calls modern USER32 for native extra bytes. Whole original restoration compiles but the actual238-object WOW32 link reports LNK2005 against USER32.lib. Original _GetWindowWord reads XP WND-private extra storage; native general windows retain USER-owned extra bytes. | Keep native public entry; keep recovered private word algorithms for their existing owned-control callers. |
| AdjustWindowRectEx | Actual link reports duplicate USER32 export. Native public calls keep host metrics; original private RealAdjustWindowRectEx remains available for recovered controls and their XP metrics. | Preserve public/private boundary. |
| GetClassNameW | Original builds UNICODE_STRING and invokes NtUserGetClassName; actual link reports missing NtUserGetClassName@12. Current public SDK GetClassNameW owns native class identity, not XP kernel syscall ABI. | Preserve native class query. |
| GetFocus/GetCapture/GetActiveWindow/GetCursor | Original queries NtUserGetThreadState and gpsi->cCaptures. Raw-original product compile reports unavailable cCaptures; grouped actual link reports missing NtUserGetThreadState and duplicate native discovery wrappers. Real native focus/capture belong to USER desktop/input queues. | Preserve native discovery plus existing identity publication. |
| AnyPopup | Generated wowit.c entry161 takes the native AnyPopup address. Original restoration changes that binding in the actual map. It instead traverses XP shared desktop WND links, unchecked for a null desktop. Current _GetDesktopWindow resolves an already-borrowed projection; wow_user_borrow_enter sets a scope, not a fresh desktop graph. A scope without desktop publication cannot meet the original shared-table precondition. This is the modern USER desktop ownership boundary, not a compile failure claim. | Preserve native desktop query; do not add a parallel desktop observer or fabricate a graph merely to restore this export. |
| GetInputState | Original consumes GETCLIENTTHREADINFO/fsChangeBits and private NtUserGetThreadState. Raw original compile fails at missing pClientThreadInfo. Native input queue change bits are owned by USER; existing WOW task info is not that kernel-maintained queue record. | Preserve native input query. |
| MapWindowPoints | Actual restoration link reports duplicate USER32 export. Original maps shared WND coordinates; modern public mapping retains native window/desktop and DPI semantics. | Preserve native public mapping; private _MapWindowPoints remains for existing scoped views. |
| GetLastActivePopup | Actual restoration defines wow_native_GetLastActivePopup twice. Original reads shared window relations; existing native discovery obtains current full identity and publishes it before USER16 consumes it. Kernel-maintained last-active-popup state cannot be replaced with an arbitrarily aged projection. | Preserve native discovery ownership. |
| PtiWindow/GetWindowThreadProcessId | Original directly reads gSharedInfo.aheList, cHandleEntries and THREADINFO owners, then private NtUserQueryWindow. Raw original compile lacks cHandleEntries; modern host does not expose the XP shared table/THREADINFO layout. Existing native query resolves historical short HWNDs then calls actual USER for thread/process IDs. | Preserve native identity validation; do not synthesize THREADINFO or bypass short-handle normalization. |
| GetScrollPos/GetScrollRange | Actual restoration duplicates the existing native lifecycle providers. Original reads XP WND->pSBInfo; native window scrollbar storage belongs to USER. The existing wrappers preserve task callout/return around real native scrollbar APIs. | Preserve native scrollbar storage access. |
| SetScrollInfo/GetScrollInfo | Raw original compile fails at wSRVIFlags and USERAPIHOOK/guah fields. Those are original USER hook-table state, owned by native USER rather than this recovered control implementation. | Preserve native public entries; RealSetScrollInfo independently restored. |
| RealGetScrollInfo | Supplying original SIF_MASK solely in a diagnostic build resolves the missing constant but actual linking still fails on NtUserSBGetParms@16. Its pSBData parameter is a pointer into the XP server scrollbar layout, not modern GetScrollInfo ABI. | Preserve native scrollbar query; do not copy a kernel service into B. |
| TestWindowProcess/IsHungAppWindow | Actual links fail on NtUserQueryWindow@8. The private process check's existing getter callers deliberately use retained local-state ownership; the public hung-window predicate belongs to native USER scheduling. | Preserve respective native/owned-control boundaries. |
| CreateSystemThreads/PtiCurrent | Raw original compile fails with imported CreateSystemThreads definition and incompatible PtiCurrent/GetCurrentThreadId type; scratch TEB has no Win32ThreadInfo. Original creates USER system threads and retrieves kernel-owned THREADINFO. Modern GUI thread/session infrastructure is not created by WOW32. | Preserve native system/thread ownership; do not manufacture XP TEB fields. |
| AnimateBlend | After supplying original constants, real link still lacks NtUserUpdateLayeredWindow@36. This is the XP internal service signature; native animation/composition already owns the real layered-window effects. | Keep modern public animation provider; helper deletion is not justified solely by lack of callers. |
| AnimateWindow | Native product provider is wow_native_AnimateWindow. Original body couples AnimateBlend, private DC handling, NtUserCallHwndParamLock with SFI_XXXUPDATEWINDOWS and server update-region semantics. Those XP dispatch numbers/layouts are not a supported modern syscall contract. | Keep native animation and existing callout boundary; no copied animation or extra dispatcher. |
| SmoothScrollWindowEx/ScrollWindowEx | Diagnostic constants allow helper compilation, but actual link lacks NtUserGetDCEx@12 and gatomReaderMode. Original reader-mode/DC handling uses USER private ownership. Current ScrollWindowEx wrapper preserves native/task boundary around modern scrolling. | Keep existing native scrolling; no second reader-mode state machine. |
| IsGUIThread | Actual link has duplicate USER32 export and missing NtUserGetThreadState. Original checks its own GetClientInfo and USERTHREADCONNECT; modern native thread conversion is used by wow_native_environment.c. | Preserve real native thread conversion. |

## Remaining functional adaptation

_AdjustWindowRectEx directly calls original RealAdjustWindowRectEx instead of
entering guah.pfnAdjustWindowRectEx. Raw-original compilation demonstrates the
missing private USERAPIHOOK contract. Native USER owns its loader/plugin table;
recovered controls do not register a second native hook table. The original
rectangle algorithm remains intact; the adaptation only removes the unavailable
private hook dispatch. Its necessity is not diagnostic line numbering.

## Evidence and validation scope

build/t485-s26/p34 keeps original/before bytes, real compile command profiles,
individual unit and grouped public/private link counterchecks, symbol maps and
final census. The constants used by private-helpers.c are diagnostic-only; they
do not implement missing services or count as a successful restoration.
The first multi-unit script stopped on repeated VS environment expansion;
rerunning each CMD child independently completed the counterchecks. One local
range trial duplicated already-retained helpers and included a comment opener;
it was corrected. Its stale-object link result is explicitly discarded. Final
compile deletes its previous owned object first. No failed experiment is a
product acceptance result.

No new #error branch, original guest change or shifted algorithm complexity.
Raw LF/EOF are retained. Original line mapping must pass the final alignment
check:294 matched nonblank original lines, zero mismatches. Whole-file source
classification and scoped delivery are complete; remaining decisions are not
automatically approved by test success.

## Standalone fixture boundary correction

The first native-control attempt failed before fixtures executed. Two synthetic
fixtures linked restored sibling helpers but do not exercise their native
position/scroll services. An /OPT:REF trial did not resolve these external
references and was withdrawn; it is not claimed as a working fix. Preserve
native-controls3/build.log and native-controls4/build.log.

The existing view fixture already aborts on unrelated sibling services. Extend
that fail-fast convention for highest-user-address, native SetWindowPos and
SetScrollInfo; the navigation fixture needs only the latter two. Each typed
test function aborts rather than returning a fake success. This makes any
unexpected new dependency fail the test immediately. All existing asserted
original window geometry/visibility/navigation paths remain unchanged.
Production providers and published binaries are unchanged. Final retry uses
native-controls5; no production rebuild or Full repetition is required.
