# S23 P98 USER entry and selector declaration review

Ordered files419-420: wumsg.h and wuser.c. Fixed XP objects, source hashes,
raw/nonerror metrics and checked line mappings are in final-proof.json under
build/t485-s23/p98. The native GetDC control is getdc-proof.c/.cmd and getdc.log.

| File | XP object | Nonerror before/after | Raw before/after |
| --- | --- | --- | --- |
| wumsg.h | 28f6a6e01133a9de6923c5b849642bab7e3ee92f | 1/2 -> 1/2 | 1/2 -> 1/2 |
| wuser.c | c016f1ad0d790357df269b5b240d3c67530c8851 | 5/14 -> 2/11 | 6/24 -> 4/27 |

Raw-only line growth is blank layout in the proved original excluded
DOESNT_USER_DO_THIS branch; no excluded algorithm is restored/compiled.
Original RISC branch remains unchanged. No guest source/media is modified.

## Every initial point

| Point | Disposition and evidence |
| --- | --- |
| X07278 | Keep the one TLS declaration pending owner decision. It matches the native-thread selector owner audited in P97. Actual native_call_begin can relinquish the current task and runtime owner while its native stack is suspended; wow_original_thunk_capture/restore preserves per-thread nested mode. A global declaration is not the same ABI. |
| X07279 | Keep the declaration for the existing guest SERVERINFO color publisher, with adjacent line correction consolidated. |
| X07280 | Independent line fragment eliminated by restoring original include-area layout. No functional adaptation removed by this classification. |
| X07281 | Restore the complete original GetDC call expression. The independent private-desktop Win32 control passes both full HWND and original sign-extended SHORT HWND to GetDC, and verifies WindowFromDC returns the same actual window. Both succeed. Thus lack of short-HWND support is not evidence for this wrapper. GetDC obtains an HDC without introducing a new window or message transaction; retain the original GETHDC16 conversion and desktop-DC cache handling, remove this extra scheduler/publication boundary. Final actual WOW tests remain required. |
| X07282 | Restore original-length excluded layout and remove standalone #line. |
| X07283 | Keep the existing success-only guest color publication. WU32SetSysColors calls native SetSysColors first. The original USER16 direct SERVERINFO reader cannot see host-only color updates in its separate SAS mapping. mvdm_softpc_wow_page_domain_publish_system_color reuses the existing guest view and validates active owner, mode, CR3 and index. wow_page_domain_fixture.c system-colour-publication checks changed COLOR_WINDOW bytes through CCPU and rejects index25 without corrupting them. No parallel palette or algorithm. |

The native control initially failed at compilation because /TC treated the
library argument as a source; corrected /link placement then compiled and ran
with exit0. This preliminary command error is retained as attempt1 and is not
a product failure. The control checks native handle/DC semantics, not guest
execution or all window classes. Existing real CCPU color evidence is reused
from the unchanged provider; final Full supplies actual product/guest gates.

## Delivery state

Cached full build0, dual26 hashes and final-package Full32/32 passed.
Native full/SHORT HWND GetDC control passed; original GetDC is restored.
[Receipt](s23-p98-result.json) records actual package, controls and limitations.
420/429 reviewed and delivered;9 unreviewed. Initial7283/7321 points examined,
38 unreviewed; pending1344. Cumulative reduction6026points/7715lines.
Global1340files,798byte-identical,1060nonerror-identical,280different,
2270points/39366lines (deleted32349/added7017); batch-3points/-3lines.
1746 original guest files remain exact. Next Full is the S23 closure.
