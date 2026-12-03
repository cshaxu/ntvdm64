# File75: ntcftxt.h

Pinned XP SP1 e1fad45a3432fb5b1f3dfd59e74ed9163958738b, original SHA256
893b1b8aa8313173654ccd732c2c379c7d772300ca935cb248aa18b70488ab39.
Initial nonerror14points/1338lines; candidate10/1305, delta-4/-33.
This is a whole-file source review, not yet a delivery or owner retention approval.

## Restored units and conditions

X07809/10/11/14/15/16: original height in both excluded Unicode arms removes
six unnecessary line directives. The original _WIN64 alternative at711-721
is restored with its unsupported x64 body replaced by#error at original height.
The sole production include is the x86 WOW class-client object; lifecycle
fixtures link that same object. No x64 consumer selects this file.

Original MapVirtualKeyEx comment and hMVKCachedHKL/uMVKCachedCP declarations,
and hVKSCachedHKL/uVKSCachedCP declarations, are restored. Their lack of a
selected consumer is not a deletion reason. They introduce no runtime work.
Both declarations compile with actual product flags. Splitting two prior
omissions adds two residual rows, while six whole markers disappear: net-4.
No original text is removed to merge blocks, and no new exclusion guard exists.
379 equal nonblank lines have correct original diagnostic numbers; LF and EOF
match the original. Raw diff and masked diff are separately recorded by census.

## Omitted function-by-function boundaries

The actual modern public USER32 import owns HWND, keyboard/input queue,
clipboard atom, property and display state. Raw XP NtUser signatures are not
public ABI substitutes. A native x86 export probe finds all25 named public
operations and none of22 corresponding XP private operations in USER32.
This is evidence about the selected import boundary, not a claim that win32u
or a particular kernel cannot contain similarly named private entry points.
Raw system-call use would require a new version-dependent ABI binding.

| XP functions | Exact reason original body is not the current host provider |
| --- | --- |
| InternalFindWindowEx, FindWindowEx, FindWindow | Capture counted strings then call five-argument XP NtUserFindWindowEx; WOW wuwind uses modern public FindWindow and native HWND namespace. |
| GetClipboardFormatName | XP private wide clipboard call plus ANSI conversion; wuclip calls the existing public API, which owns modern clipboard registration. |
| GetKeyNameText | XP NtUserGetKeyNameText backend; public API supplies current host keyboard state and conversion. |
| GetMessage | Private NtUserGetMessage plus XP DBCS message stash/macros and conversion state; current public queue boundary must remain the authority. Existing GetMessage import cannot be replaced by this partial private queue implementation. |
| GetKeyboardLayoutName | XP private call uses counted-string/TEB scratch; public implementation owns current host layout. |
| MapVirtualKey, MapVirtualKeyEx | XP four-argument NtUserMapVirtualKeyEx, followed by old ANSI conversion; modern public API is the supported layout boundary. The independent cached declarations are restored. |
| PostMessage | XP NtUserPostMessage and process/WM_COPYGLOBALDATA marshaling plus DBCS state. Full-body compile confirms WM_COPYGLOBALDATA absent; defining that constant would not establish its modern server protocol. |
| PostThreadMessage | XP private queue submission and DBCS conversion, same host queue ownership as GetMessage. |
| SetClassLongPtr | Passes private CLSMENUNAME aggregate to XP NtUserSetClassLongPtr; modern SetClassLong public contract takes menu-name/value, not this private ownership-transfer aggregate. x64 SetClassLong arm is now explicitly preserved/excluded. |
| RegisterWindowMessage | Counted-string XP NtUserRegisterWindowMessage; modern public API owns registered message namespace. |
| RemoveProp, SetProp | XP packed atom/ownership flag protocol to NtUserRemoveProp/NtUserSetProp; public operations own the modern HWND property namespace. |
| SendMessageCallback, SendNotifyMessage | CsSendMessage with private SNDMSGCALLBACK/FNIDs. Existing local default/EDIT CsSendMessage adapters explicitly reject these operations, so they are not interchangeable providers. Public async operations own callback completion. |
| VkKeyScan, VkKeyScanEx | XP three-argument private call and layout/codepage conversion; modern public API owns layout translation. Independent cache declarations restored. |
| EnumDisplayDevices | XP counted device string and NtUserEnumDisplayDevices with old output conversion; modern public enumeration owns current display topology. |
| EnumDisplaySettingsEx | XP NtUserEnumDisplaySettings and old DEVMODE allocation/conversion. Retained original EnumDisplaySettings wrapper already delegates to the public Ex API; restoring this body would replace that valid boundary with an unresolved private call. |
| ChangeDisplaySettingsEx | XP NtUserChangeDisplaySettings, private GdiConvertToDevmodeW conversion; retained ChangeDisplaySettings wrapper delegates to modern public Ex API. |
| CallMsgFilter | BEGINCALLCONNECT reads private TEB.Win32ThreadInfo and calls UserThreadConnect, then XP client hook bitmap and NtUserCallMsgFilter. Actual compile fails on TEB field/connection. Modern hook dispatch is already public USER32-owned. |
| DrawCaptionTemp | XP GDI conversion and private NtUserDrawCaptionTemp counted-text call; modern public operation owns valid native HDC/HWND processing. |
| RealGetWindowClass, GetAltTabInfo | Private NtUserGetClassName/GetAltTabInfo contracts. Actual full-body compile rejects their explicit WINUSERAPI definitions as dllimport; selected imports are modern public providers. |

All omitted bodies are still registered as unconditional differences, not
hidden behind an invented #error branch. Actual full-file compile also records
missing private declarations. These errors alone do not establish necessity:
the ownership/contracts above and actual public consumers are the substantive
reason. Restoring private declaration names without an implementation would
only turn compile warnings into unresolved symbols; copying the native service
or adding private adapters for unused APIs would not reduce overall complexity.

## X07817 retained failure cleanup

InitClsMenuName first allocates ANSI/Unicode menu copies, then COPYLPTSTRID
calls original RtlCaptureAnsiString with forced allocation. That call can fail
on allocation, conversion or length. Its error branch frees its own capture,
not the two existing menu copies. RegisterClassExWOW immediately returns FALSE
when InitClsMenuName fails, before its later cleanup. The two LocalFree calls
therefore close an explicit leak; their removal is not harmless original
restoration. Resource IDs never allocate and never take this failure label.
There is no second ownership table or changed success path. Keep the two calls
and one #line,3lines total. This conclusion is source ownership evidence, not
an assertion that a new runtime failure-injection test was performed.

## Evidence and verification

build/t485-s26/p29 contains raw XP bytes, before-image, full-body failed compile,
current-client successful compile with real product flags, native-owner x86
export results, line-map check and unchanged census algorithm outputs.
Final complete cached build, dual publication and class-client/query/lifetime
plus real SOL tests belong in the P29 receipt; not claimed by this source audit.

P29 final cached build0, dual26, class-client/query/lifetime and real SOL Options
all pass; see [receipt](p29-result.json). Remaining differences await owner
retention decision; passing tests do not grant that approval.
