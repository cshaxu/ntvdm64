# S26 file50: clmenu.c

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
windows/core/ntuser/client/clmenu.c. Original SHA256
172d6d89d3307bd9ad6621f2d36c6ce3c84c1338faf51af3823bebc5b6cc4587.
Current SHA25676bdf92017a523e9fa41a8762673ddb10a1d1db9f16f0c385b0473154a5087e4.
Nonerror3points49lines ->1point36lines; reduction2points13lines.
No #error branches or #line remain. Current source is the exact original
658-line prefix; the only remaining difference is GetMenuInfo at659-694.

## Point conclusions

X07632 original14 -1/+3: restore precomp.h. The unit-specific menu-client
assembly header selects the same WOW menu resource/parser/native binding
headers and compile profile. No resource algorithm is moved or duplicated.

X07633 original359 -8/+1: restore original SetMenu wrapper. The first actual
restoration compiles with an implicit NtUserSetMenu warning; real product
linkage reports duplicate wow_menu_native_SetMenu and unresolved
NtUserSetMenu@12. The original kernel ntstubs.c:5873 validates window/menu,
locks the menu and calls xxxSetMenu with fRedraw. Current B native SetMenu
owns native handles and releases/restores the inherited data lock around the
host API, then refreshes the published menu view. B remains that mechanism's
owner; replacing it with a raw syscall would lose the existing guest boundary.

This does not justify deleting the original eight-line wrapper. The selected
assembly header names its entry wow_user_set_menu and maps its sole
NtUserSetMenu(hwnd,hmenu,TRUE) call to the existing two-argument native provider.
The redraw argument is fixed TRUE in this exact original source; the macro is
unit-local, not a general implementation of the three-argument syscall.
There is no new allocation, locking, callback, queue or menu algorithm. The
original wrapper currently has no production caller and may be removed by
link optimization; source retention does not require pretending it is active.
Both the final unit compilation and actual product-object linking pass.

X07634 original659 -36/+0 remains pending. Original GetMenuInfo obtains PMENU
from VALIDATEHMENU and directly reads fFlags, cyMax, hbrBack, dwContextHelpId,
and dwMenuData, including kernel-to-client conversions. The current parser
binding deliberately uses IsMenu, whose result is BOOL. The native menu
objects are owned by host USER32; a numeric HMENU or true result is not an XP
PMENU address. The unmodified restoration fails at PMENU and its fields.
Supplying a typedef alone would not establish address/layout validity.
Existing menu-client publication supplies guest observations through the page
provider; it is not a native USER32 PMENU pointer API. Introducing a second
native-object mirror, or casting IsMenu's result, is not an original restoration.
Retain this explicit object-ownership boundary pending owner decision.

## Evidence and verification

Diagnostic files are under build/t485-s26/clmenu: include/setmenu/getmenu
single-unit controls, setmenu-link.log and bound final compile/link. The first
response-file preparation failed to select the candidate object and its success
was discarded; only the corrected explicit setmenu.obj link proves the errors.
No malformed control is counted as product acceptance.

The complete file is reviewed before P17 cached full build. Final acceptance
requires dual independent publication, menu-resource/menu-cleanup native tests
and the real Win16 controls workload with normal exit. Source prefix equality
proves all retained logical line numbers without additional #line directives.
Original guest and lib-nxvm remain unchanged. Full only after all99files.

P17 first targeted attempt failed before execution: lifecycle-tests copied the
clglobal-only precomp include root into WOW fixture compilation. The test now
uses the shared cflags/control_user_flags include cohort instead of an unrelated
source unit's private overlay. Failure evidence: build/t485-s26/p17/menu-resource-attempt1.
The already published product is unchanged; targeted retries must pass before delivery.

## Final P17 verification

[Receipt](p17-result.json): final cached full build, dual26, menu resource/cleanup
and real Win16 controls pass. Original658-line prefix remains byte-exact;
one36-line object-ownership omission stays pending.
