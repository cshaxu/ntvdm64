# S26 eleventh file: thoputil.cxx

Pinned XP blob685af99f8b30bdfb9c440e72aca4cf8b271e2e5e. Initial nonexcluded
22points/3936lines; current8points/1441lines, reduction14points/2495lines.
Original seven error-excluded arms remain; no new exclusion or provider state.
Source review is complete; final product build/publication/tests remain pending.

## What changed

Compile the original C++ source as C++, not C. Remove this unit's forced nt.h,
which imports unrelated native declarations with conflicting C++ linkage.
The original local const case labels now work without replacement macros.
Keep the exported ConvertObjDescriptor C/stdcall ABI and give its existing
imported APIs explicit C linkage. Five formerly C-compiled helper definitions
return to C++ linkage; source/test/tool searches find no cross-unit consumers.
Final link is still required; an object-only control is not a product pass.

Restore whole original COM allocation, HRESULT, string, pointer-validation,
scalar/handle/RECT/SIZE/MSG, HGLOBAL, metafile, device-description, integer-clamp
and independent 32-bit allocator code. Restore original inactive debug/Chicago
branches that had been omitted entirely, without inventing new #error guards.
Restore original comments with their code units and remove redundant #line
directives only after preserving the original logical extent. A unique-original
code-line check covers677 lines with0 mismatches before final build.

Six original declaration headers are added at their original relative paths:
com/ole32/ih/apcompat.hxx and valid.h; com/ole32/olethunk/h/wow32fn.h;
com/ole32/olethunk/olethk32/struct16.hxx; public/internal/base/inc/apcompat.h;
public/sdk/inc/wownt32.h. Every byte matches the fixed XP object: six additional
identical files, zero additional mirror points/lines. They are dependencies of
the restored code, not a new OLE product or guest component.

The B facade retains independent native ABI declarations and existing finite
records; it includes no C1/C2/D/E/F header. Original C1 code directly uses the
original WOW DLL API connections allowed by the architecture. No B runtime
provider, callback, queue, state machine or algorithm is added. The six new
headers stay in C1, rather than copying their declarations into B.

## Ordered dispositions

| Initial point | Initial minus/plus | Result and evidence |
| --- | --- | --- |
|X07366|0/1|Restore original file start; remove redundant line1.|
|X07367|2/2|Partial restore: original pragma restored; remaining8lines connect public Windows/WOW headers and the finite facade instead of headers.cxx. Original headers.cxx composes the entire olethk32 manager, stacks, proxies and interface tables. Keep this product boundary pending owner decision.|
|X07368|487/1|Restore all self-contained functions/declarations and original inactive branches; only original alias/interface table34lines and OLE16 allocator38lines remain. Second residual registered separately as X08292.|
|X07369|6/0|Restore the original base variable/conditional declarations even though the selected mapped-pointer implementation does not use the variable.|
|X07370|1/1|Restore original line extent; no residual point.|
|X07371|23/1|Restore original function documentation with the function.|
|X07372|0/1|Remove redundant line575 after original extent restoration.|
|X07373|0/1|Remove redundant line608, retaining the original conditional arm and error guard.|
|X07374|1/3|Reduce to1/1: use existing synchronous WOWGetVDMPointer segment-load provider; no explanatory shim/comment in mirror. Evidence below.|
|X07375|0/1|Restore excluded-arm extent; remove line668.|
|X07376|0/1|Restore excluded-arm extent; remove line680.|
|X07377|15/4|Reduce to15/2 including necessary line745. Use existing WOW mapped-pointer provider; evidence below.|
|X07378|0/1|Restore excluded-arm extent; remove line754.|
|X07379|17/1|Restore original GetReadPtr16 documentation.|
|X07380|133/1|Restore all three original pointer helper functions and their documentation.|
|X07381|1608/1|Restore validation, conversion, allocation and descriptor helpers. Only Task16 and Stack16 allocator wrappers remain11lines each; second residual X08293. No claim that the whole initial point is restored.|
|X07382|0/1|Restore excluded-arm extent; remove line2735.|
|X07383|18/1|Restore original ConvertObjDesc3216 documentation.|
|X07384|0/1|Restore excluded-arm extent; remove line2906.|
|X07385|1489/1|Restore inactive original debug functions and integer clamp functions. Remaining1320lines belong to the OLE16/proxy release and FORMATETC lifecycle described below.|
|X07386|2/3|Restore original C++ local constants; remove duplicate C facade macros.|
|X07387|106/0|Restore complete original inactive Chicago tail.|

Sixteen initial points are fully restored locally, not yet verified/published.
Six initial points have remaining differences, split into eight actual points.
Partial restoration is not counted as whole-point restoration.

## Remaining provider evidence

The original alias/IID table requires CAliases and aittIidToThi/THI_COUNT from
the original OLE thunk interpreter. The allocator requires gdata16Data and
CallbackTo16; original olethk32.cxx defines DATA16 at26 and receives its guest
function table during interoperability initialization at307. These are neither
public host COM allocators nor the existing guest global-memory APIs. A native
CoGetMalloc path was restored separately; no replacement OLE16 allocator is
invented to compile these functions.

Original inv16.cxx and cthkmgr.cxx implement that separate guest-call/proxy
protocol. Release-manager and STGMEDIUM code invokes CThkMgr methods,
ReleaseOnObj16, TlsThkGetAppCompatFlags and the Task16 allocators. Its lifetimes
require those initialized owners. The existing B descriptor provider merely
dispatches an HGLOBAL conversion; it does not duplicate that manager. Per-block
original-restoration controls fail on those actual records/functions, rather
than a changed spelling in an adapter. Expanding the product to initialize the
complete OLE16 interoperability subsystem is a different owner decision; the
residual removals remain pending, not approved.

The original line662 calls gdata16Data.fnTouchPointer16. Current wow32.c
WOWGetVDMPointer -> GetPModeVDMPointerAssert checks LDT presence and invokes
CallBack16(RET_FORCESEGMENTFAULT). This existing kernel segment-load path has
an owner even without OLE16's private DATA16 initialization.

For line730, dpmi32/dpmiselr.c SetDescriptor uses GetDescriptorMapping before
publishing FlatAddress. The mapping supports remapped DIB selectors whose
FlatBase differs from IntelBase+LdtBase. Original inline arithmetic bypasses
that mapping. WOWGetVDMPointer uses the maintained FlatAddress and segment-load
path. Keep that single provider, not a new arithmetic or mapping algorithm.

## Controls and verification limits

build/t485-s26/thoputil retains each control, compiler log and candidate.
Current C passes; changing only to C++ fails in forced NT declarations/linkage.
Removing the unnecessary forced header and fixing C ABI declarations passes.
Pointer, prefix, generic conversions and six-header restoration controls pass.
Restoring the remaining interface-table, guest-allocator and release-manager
blocks fails on the specific providers described above. These controls do not
replace final product link/runtime checks.

The first device-description control failed on missing declarations. That was
NOT accepted as proof for deletion: actual host OLE32.DLL exports and SDK
Ole32.Lib contain all four UtGetDvtd/UtConvertDvtd APIs. Their original
utils.h:1620-1637 layout plus explicit stdcall declarations in the existing B
facade compile the restored algorithms. DVTDINFO is16bytes. The complete
utils.h control fails on unrelated private INTERNAL declarations; only the
existing native DLL ABI is declared, no implementation is duplicated.

Build evidence and final package verification will be appended before delivery.

## Final independent P4 verification

Cached full build passed after adding the native ole32 import library to the
existing WOW32 link. The first final link failure1120 is retained as evidence;
no original function was removed to avoid it. Dual13image/26hash publication
passed. Real Win16 OLE forward/reverse conversion, invalid input/direction and
guest allocation ownership passed against the final package. The test does
not execute every restored unused helper. [Receipt](p4-result.json).
Sixteen full restorations are verified; eight residual points remain pending.
