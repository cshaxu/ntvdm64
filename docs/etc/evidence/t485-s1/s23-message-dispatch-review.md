# S23 P87 message dispatch review

File372, src/mvdm-host/wow32/wmdisp32.c, fixed XP blob
891be69050fbce885848643750b111c56ee278a6. Source review complete; residuals await owner decision, not approval.

## Completed mechanical restoration

Nonerror110points/433lines becomes79/407 (-31/-26). Raw110/500 becomes97/503:
restoring original blank placement inside excluded bodies adds three raw diff
lines; the primary non-excluded measure decreases in both dimensions.
All10 original conditional exclusions remain. All2616 matched nonblank original
lines have correct diagnostic mappings. Nonblank, non-line-directive source
tokens are unchanged. Proof: build/t485-s23/p87/wmdisp32.c-proof.json.
Current SHA256:14b52b94bb28763e8a25c70910a9a7780093e268e8d2c461bb70f35e7df879f7.

## Actual providers and counterexamples inspected

- Construction helpers remain beside their original converters. The original
  malloc16/free16, GlobalAllocLock16/GlobalUnlockFree16 and task callback stack
  remain the authorities; no additional allocation table was introduced here.
- WM32Create originally reobtains window words during cleanup and may return
  FALSE before freeing acquired class/title/MDI objects if the window is dead.
  WM32MDICreate originally rereads the guest title pointer at cleanup. A guest
  callback can change that pointer; ownership cannot be inferred from its new
  contents. The current captured keys address these concrete counterexamples.
- wow_message_construction_fixture.c directly projects these production
  functions through wow-construction.cmake. Inspected cases include
  MDI_PARTIAL_ROLLBACK, MDI_TITLE_OWNERSHIP, NESTED_CREATE_ROLLBACK,
  CREATE_DEAD_WINDOW_ROLLBACK, TRANSACTION_CREATE_COPY_ABORT and nested-copy
  aborts, native-lock cleanup and stack/callback transaction cases. This turn
  inspected source coverage; it has not run tests on the final batch.
- COPYDATA fixture uses allocation failure at successive stages, a revoked
  original header, raised copy exceptions and nested header/payload roles.
  Its production-function projection is in wow-copydata.cmake. These are
  concrete failure cases, not evidence that every retained line is minimal.
- DDE registration failure/rollback contracts were already inspected in the
  P85 wdde review. wmdisp32 is their actual converter consumer. Reuse those
  valid provider findings; review each caller's exact acquisition and release
  before assigning this file's remaining-point decisions.
- fThunkDDEmsg is changed by GetMessage/PeekMessage and hook paths. Existing
  callers save/restore their entering value. Thread-local storage addresses
  cross-thread state, while nested save/restore addresses same-thread callbacks;
  neither alone proves all current adaptations necessary.
- prshtp.h was moved outside FE_IME. Actual notification-size code uses
  PSHNOTIFY and private PSN constants outside FE_IME. Compile/include provenance
  still needs checking before deciding whether the include move can be undone.

## Final source decisions

No original algorithm or additional function is removed by P87. Existing
unconditional omissions are the35-line CREATE normal release,7-line MDI title
reread/release and11-line COPYDATA release. Each is replaced with captured-key
release for the mutation/dead-window/partial-allocation counterexamples above.
Original normal output and cursor/result conversion remain in their functions.
The WinHelp output handle initialization is necessary: WOWGlobalAllocLock16
writes phMem only when vp is nonzero, but original WM32WinHelp reads it on both
outcomes. Notification constants PSN_HASHELP/LASTCHANCEAPPLY are defined only
in prshtp.h; actual product /DFE_SB flags do not define FE_IME.

Removed final trailing #line3517 as it maps no subsequent code. Other mapping
directives accompany functional differences; mapping alone is not the retention
reason. Exact final-code build/tests are pending; prior tests prove only their
recorded versions. No whole-file build was launched during partial review.

## Point dispositions

31 initial points fully restored;79 residual initial points pending owner
decision. Their individual current scales and necessity are below.

| Point | XP line | Remaining scale | Evidence and minimal choice |
| --- | ---: | ---: | --- |
| X06699 | 20 | +2/-0 | Lifetime declarations for call-owned cleanup; callers W32Win16DlgProcEx/W32Win16WndProcEx and CBT conversion must unwind partial allocations and callback stack on failure. |
| X06700 | 24 | +2/-0 | Non-FE_IME GetNotifySize uses PSN_HASHELP and PSN_LASTCHANCEAPPLY; only prshtp.h supplies them. Product flags omit FE_IME. Keep original header rather than duplicate private constants. |
| X06701 | 25 | +1/-1 | Non-FE_IME GetNotifySize uses PSN_HASHELP and PSN_LASTCHANCEAPPLY; only prshtp.h supplies them. Product flags omit FE_IME. Keep original header rather than duplicate private constants. |
| X06702 | 29 | +1/-1 | GetMessage/PeekMessage and hooks temporarily select DDE conversion ownership; worker task threads need independent values. TLS plus caller save/restore preserves both cross-thread and nested scopes. |
| X06705 | 44 | +3/-1 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06706 | 51 | +3/-0 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06707 | 161 | +2/-0 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06708 | 169 | +4/-0 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06711 | 185 | +5/-1 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06714 | 305 | +2/-0 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06727 | 414 | +2/-0 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06728 | 420 | +4/-0 | Message dispatch can reject or unwind after conversion/callback. Zero call scratch and finally cleanup release only acquired keys; completion distinguishes normal stack accounting from aborted conversion. Native EM_SCROLLCARET return must commit. Original success-only cleanup cannot cover these paths. |
| X06733 | 603 | +2/-0 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06735 | 621 | +2/-0 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06736 | 629 | +2/-0 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06737 | 642 | +1/-1 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06738 | 651 | +1/-1 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06739 | 653 | +2/-0 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06740 | 654 | +2/-0 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06741 | 691 | +2/-2 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06742 | 710 | +2/-35 | CREATE class/name and nested MDI allocations precede throwing guest copies and callback destruction. Capture each acquired key before copy; nested failure must propagate. Original cleanup rereads window/guest fields and can skip cleanup for dead HWND or free a guest-substituted pointer. Construction fixture covers five allocation stages and mutated nested fields. |
| X06745 | 842 | +2/-0 | SETTEXT acquires either parameter-map reference or guest buffer; record successful acquisition and consume it once. Finally cleanup cannot replay an already completed map deletion or infer ownership from nonzero message parameters. |
| X06746 | 859 | +2/-0 | SETTEXT acquires either parameter-map reference or guest buffer; record successful acquisition and consume it once. Finally cleanup cannot replay an already completed map deletion or infer ownership from nonzero message parameters. |
| X06747 | 864 | +3/-0 | SETTEXT acquires either parameter-map reference or guest buffer; record successful acquisition and consume it once. Finally cleanup cannot replay an already completed map deletion or infer ownership from nonzero message parameters. |
| X06748 | 913 | +3/-1 | GETTEXT/GETDLGCODE heap buffers require captured ownership across mapping/copy exceptions; allocation failure must not pass null to GETVDMPTR. Preserve original stack choice and normal copyback, release captured heap once. Construction/transaction fixture exercises allocation and copy failures. |
| X06749 | 915 | +2/-0 | GETTEXT/GETDLGCODE heap buffers require captured ownership across mapping/copy exceptions; allocation failure must not pass null to GETVDMPTR. Preserve original stack choice and normal copyback, release captured heap once. Construction/transaction fixture exercises allocation and copy failures. |
| X06751 | 1002 | +1/-1 | GETTEXT/GETDLGCODE heap buffers require captured ownership across mapping/copy exceptions; allocation failure must not pass null to GETVDMPTR. Preserve original stack choice and normal copyback, release captured heap once. Construction/transaction fixture exercises allocation and copy failures. |
| X06752 | 1170 | +1/-1 | GETTEXT/GETDLGCODE heap buffers require captured ownership across mapping/copy exceptions; allocation failure must not pass null to GETVDMPTR. Preserve original stack choice and normal copyback, release captured heap once. Construction/transaction fixture exercises allocation and copy failures. |
| X06753 | 1182 | +1/-1 | GETTEXT/GETDLGCODE heap buffers require captured ownership across mapping/copy exceptions; allocation failure must not pass null to GETVDMPTR. Preserve original stack choice and normal copyback, release captured heap once. Construction/transaction fixture exercises allocation and copy failures. |
| X06754 | 1765 | +2/-0 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06755 | 1766 | +3/-1 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06756 | 1779 | +2/-0 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06757 | 1796 | +2/-0 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06758 | 1808 | +1/-1 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06759 | 1825 | +2/-0 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06760 | 1829 | +2/-2 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06761 | 1836 | +2/-7 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06763 | 1847 | +1/-1 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06764 | 1852 | +1/-1 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06765 | 1857 | +4/-0 | MDICREATE class/title/record allocations can fail independently or guest can replace title pointer. Capture original keys, preserve original normal result conversion, unwind partially constructed records and continue releasing after a release exception. Construction fixture covers each stage and foreign-title mutation. |
| X06766 | 1995 | +3/-0 | Clipboard conversion owns guest allocation and native GlobalLock separately. Finally always unlocks native handle; guest cleanup uses captured handle and original lock/unlock/free sequence after normal unlock. Transaction global-lock tests inject copy faults. |
| X06767 | 1997 | +2/-0 | Clipboard conversion owns guest allocation and native GlobalLock separately. Finally always unlocks native handle; guest cleanup uses captured handle and original lock/unlock/free sequence after normal unlock. Transaction global-lock tests inject copy faults. |
| X06768 | 2003 | +1/-1 | Clipboard conversion owns guest allocation and native GlobalLock separately. Finally always unlocks native handle; guest cleanup uses captured handle and original lock/unlock/free sequence after normal unlock. Transaction global-lock tests inject copy faults. |
| X06769 | 2011 | +2/-0 | Clipboard conversion owns guest allocation and native GlobalLock separately. Finally always unlocks native handle; guest cleanup uses captured handle and original lock/unlock/free sequence after normal unlock. Transaction global-lock tests inject copy faults. |
| X06770 | 2022 | +1/-1 | Clipboard conversion owns guest allocation and native GlobalLock separately. Finally always unlocks native handle; guest cleanup uses captured handle and original lock/unlock/free sequence after normal unlock. Transaction global-lock tests inject copy faults. |
| X06771 | 2041 | +1/-1 | ASKCBFORMATNAME preserves original copyback but captures heap ownership before copy and consumes it once on normal or exceptional return. Same helper as GETTEXT, no new allocator. |
| X06772 | 2051 | +1/-1 | ASKCBFORMATNAME preserves original copyback but captures heap ownership before copy and consumes it once on normal or exceptional return. Same helper as GETTEXT, no new allocator. |
| X06773 | 2088 | +1/-1 | DDE initiation allocation can fail during nested same-HWND initiation. Delete only the acquisition that succeeded, otherwise unconditional deletion removes the outer initiator; original list remains authoritative. See P85 wdde provider review. |
| X06774 | 2091 | +5/-1 | DDE initiation allocation can fail during nested same-HWND initiation. Delete only the acquisition that succeeded, otherwise unconditional deletion removes the outer initiator; original list remains authoritative. See P85 wdde provider review. |
| X06775 | 2366 | +1/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06776 | 2370 | +6/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06777 | 2372 | +5/-0 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06778 | 2422 | +3/-0 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06779 | 2426 | +1/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06780 | 2434 | +2/-0 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06781 | 2446 | +1/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06782 | 2450 | +7/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06784 | 2516 | +3/-0 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06785 | 2520 | +1/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06786 | 2529 | +2/-0 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06787 | 2539 | +1/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06788 | 2543 | +7/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06790 | 2606 | +1/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06791 | 2610 | +5/-1 | DDE alias publication and nested object conversion can fail after allocation. Check actual provider result, roll back this conversion receipt and free its enclosing packet, retaining original ACK and FreeDDElParam ownership. See P85 exact DDE provider/rollback evidence; no second alias list. |
| X06793 | 2786 | +1/-1 | DROPSTRUCT allocation precedes guest mapping/copy/callback; record its heap key and release once before original cursor-result conversion. Transaction heap-family test covers abort. |
| X06794 | 2805 | +1/-1 | DROPSTRUCT allocation precedes guest mapping/copy/callback; record its heap key and release once before original cursor-result conversion. Transaction heap-family test covers abort. |
| X06795 | 2868 | +3/-1 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06797 | 2878 | +4/-0 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06798 | 2879 | +4/-0 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06799 | 2881 | +1/-1 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06800 | 2888 | +4/-0 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06801 | 2891 | +3/-1 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06802 | 2905 | +3/-1 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06803 | 2909 | +9/-11 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06804 | 2923 | +5/-0 | COPYDATA captures input before callback/allocation, distinguishes header from payload alias, records each successful acquisition and releases only those keys. Original unthunk rereads mutable/revoked native and guest headers and cannot release partial construction. Exact COPYDATA fixture covers four failure stages, revoked header, nested embedded headers and copy exceptions. |
| X06805 | 2939 | +1/-1 | WINHELP allocator writes output handle only on success; initialize it to zero on failure. Capture guest allocation before copy; release only that key. Keep foreground activation exclusively in original normal unthunk. WINHELP_FAILURE_HANDLE and transaction heap tests cover these paths. |
| X06806 | 2945 | +1/-1 | WINHELP allocator writes output handle only on success; initialize it to zero on failure. Capture guest allocation before copy; release only that key. Keep foreground activation exclusively in original normal unthunk. WINHELP_FAILURE_HANDLE and transaction heap tests cover these paths. |
| X06807 | 2958 | +1/-1 | WINHELP allocator writes output handle only on success; initialize it to zero on failure. Capture guest allocation before copy; release only that key. Keep foreground activation exclusively in original normal unthunk. WINHELP_FAILURE_HANDLE and transaction heap tests cover these paths. |
| X06808 | 3517 | +123/-0 | Shared cleanup implementation uses original allocators and existing message scratch/TD stack fields. Captured keys are cleared before release, nested finally releases remaining keys after exception; worker retirement prevents guest reentry. Restore stack only for same live task after abort; do not replay output converters. Actual consumers include wcntl32/wcommdlg/wowhooks/wmsg16/wmdisp32. Moving code into shim transfers identical C-layout dependency; original has no exceptional-call ownership cleanup. |

## Accounting and delivery

Reviewed372/429 files, delivered370, local2. Reviewed6808/7321 initial points,
513unreviewed. Pending1126 rows; approved retained0. Local global1340files,
798byte-identical,1036nonerror-identical,304different,2527points/39663lines.
P87 local reduction32points/27lines; cumulative5768points/7416lines.
Delivered remains2559points/39690lines, cumulative5736/7389.
All changes so far are layout-only; batch delivery may accumulate per rule.

## File373 wmdisp32.h

Fixed XP blob1b0498438ffc34a15cde6d656819d15d7227adda.
Nonerror4points/6lines to2/4 (-2/-2); raw4/10 to3/10.
X06810-X06811 redundant mapping directives restored;121 original nonblank
line mappings match, original conditional exclusion unchanged.
X06809 retains host-only dwTmp[4]: CREATE consumes slots2/3 for nested MDI
title/record ownership; two slots cannot hold the existing acquired resources.
No guest message layout changes. X06812 retains TLS extern matching actual
definition and queue/hook consumers. Both residuals pending, not approved.
Evidence: build/t485-s23/p87/wmdisp32.h-proof.json; construction fixture and
production consumers described above. No new test execution claimed.

Latest local progress373/429 reviewed,370delivered,3local;6812/7321 initial
points reviewed,509remaining;1128pending. Global1340/798/1036/304,
2525points/39661lines; batch-34/-29, cumulative5770/7418.

## P87 delivery

Cached full build0, dual26 hashes, three targeted suites and Full32/32 passed.
[Receipt](s23-p87-result.json) supersedes local delivery status above.
380/429 delivered; batch -60points/-53lines;119 residual initial points pending.
