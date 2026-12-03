# File76: ntstubs.c

Pinned XP blob1debffc3f0955d76831a892d7205451c2341e3dd at
XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Original SHA2562cf4b5e78638b5782600e254792c3b797a6576b8a7460138bea742184ccf9448.
Initial nonerror30points/2236lines; local candidate17/2221, delta-13/-15.
Whole-file source review complete; candidate not yet delivered. Residual
retention decisions remain pending, not granted by compile checks.

## Original conditions and line restoration

Restore original excluded-arm heights at48-66,77-83,467-622,1007-1010,
1038-1040,1050-1054,1068-1145,1316-1356,2163-2421,2827-2832.
Their existing original conditions and #error remain. Remove redundant line
markers only where the logical next line already equals the original number.
No added exclusion condition and no functional code removed to merge points.
244 equal nonblank lines have correct original diagnostic numbers. Two repeated
preprocessor lines initially aligned against the wrong original occurrence;
checking their actual logical location against original bytes resolves both.
Both files are LF with final LF. Raw/masked census remains separately recorded.

## Actual producer evidence

The WOW32 build compiles this source three times: class query (default),
control text (WOW_ORIGINAL_CONTROL_TEXT), dialog word/long operations
(WOW_ORIGINAL_DIALOG_GETSET). Each current candidate compiles with its actual
Release x86 flags, exit0. Logs: build/t485-s26/p30/{ntstubs,control-text,
private-word-client}.log. These are compile checks, not a full build or runtime
acceptance; whole-file investigation must finish before the batch build.

Original-body countercheck keeps the current include boundary, then restores
all original bodies from line24. All three profiles fail, exit2. This is not
proof that every omitted function must stay omitted: individual ownership and
minimality checks remain required. Separate *-original.log files preserve the
failures. Examples include SetSysColors C2491 (modern USER32 dllimport owner),
UPUSP/ISHK private session initialization constants, and CheckDDECritOut.

## Call-chain findings to finish adjudicating

- GetClassWOWWords keeps the original body. Its PCLS contract is the scope-retained
  two-WOW-word class storage, with client delta zero; it cannot read a modern
  kernel CLS as an XP private object. See wow_class_query_bindings.h.
- _DefSetText keeps the original body; the control-client include binds its native
  provider through wow_edit_NtUserDefSetText and the existing native capability.
- _SetWindowLongPtr keeps the original common logic. Native dialog procedure
  ownership is selected only by WOW_NATIVE_DIALOG_PROCEDURE_OWNER; audit the
  provider lifetime together with the existing getsetc review before retaining.
- clglobal registration publishes registered_init_task and wow_native_FindWindowA;
  the omitted XP InitTask calls NtUserInitTask with12 XP task arguments, whereas
  WOWFindWindow calls InternalFindWindowExA with FW_16BIT. These are distinct
  modern-host ownership boundaries, not merely unreferenced functions.
- ConvertMemHandle/CreateLocalMemHandle exchange private server memory handles
  through NtUserConvertMemHandle/NtUserCreateLocalMemHandle. Public clipboard
  ownership and existing hdata review must be cross-checked, not replaced by an
  assumed equivalence to GlobalAlloc alone.
- ThunkedMenuItemInfo captures strings, fixes GDI handles, and invokes the XP
  private menu service. Existing clmenu consumers bind through
  wow_menu_parser_bindings.h; complete-chain minimality remains to be checked.
- fnEMGETSEL/fnEMSETSEL and the other message thunks invoke NtUserMessageCall
  using XP dispatch identifiers and private PWND flags. Review each complete
  thunk and modern sender boundary; the common syscall name alone is insufficient.
- RegisterDeviceNotificationWorker/UnregisterDeviceNotification dynamically use
  SETUPAPI CMP_RegisterNotification/CMP_UnregisterNotification and retain its
  returned context. Verify actual native export/handle ownership before deciding
  whether their original implementation can safely remain.

Remaining unconditional omissions, include selection and native dialog branch
are still being investigated. No blanket USER-kernel exclusion is asserted.

## Additional boundary checks

Native x86 probe (native-owner.log, exit0) confirms seven public USER32 exports
are present. The seven checked XP private NtUser names are absent from USER32;
this is not a claim about win32u exports or their ABI. SETUPAPI exports neither
CMP_RegisterNotification nor CMP_UnregisterNotification. Thus restoring the
original notification implementation would use a missing dynamic provider;
modern notification handles must continue to use the public paired owner.
The original device pair compiles in the control profile, but emits C4273 for
UnregisterDeviceNotification. Compile success alone does not establish correct
runtime ownership. No device operation was invoked by the export probe.

Original csrhlpr.h is retrieved as raw pinned bytes in p30. Restoring its include
fails in all three real profiles: PDBGHEAPSTAT and USERCONNECT are XP USER/CSR
contracts, not selected control/class contracts. The inline UserConnectToServer
also binds CsrClientConnectToServer to USERSRV_SERVERDLL_INDEX. Retaining this
omission requires that boundary rather than mere absence of the header file.
No new header mirror or made-up opaque layout was added.

Original SetWindowStationUser/SetSystemCursor/FindExistingCursorIcon/
_SetCursorIconData compile as a group but five C4013 warnings identify undeclared
private operations (including Logon). This is not a passing integration test.
Native API availability and their XP object contracts are recorded separately.

Whole-function trial boundaries are69-139,2423-2772,2773-2900,2901-3050.
Earlier trials85-139,2423-2826,2834-3050 cut functions around excluded branches;
their syntax failures are invalid evidence and are explicitly discarded.
Only the corrected complete-unit trials may support subsequent dispositions.

Native dialog setter is wow_dialog_slots.c::wow_dialog_host_set, calling
Get/SetWindowLongA/W on the real HWND without retaining another procedure copy.
The paired getsetc review and its native lifetime test establish the same owner
for replacement and destruction; no new state or callback is introduced here.

Whole-file disposition remains incomplete; these checks do not close every
message, menu, keyboard, and creation omission automatically.

## Complete omitted-unit dispositions

All ranges refer to the pinned original, not current physical lines. The original
# error arms listed above remain separately excluded. The following are selected
unconditional bodies; none is hidden behind a newly invented condition.

| Original units | Concrete integration boundary and smallest disposition |
| --- | --- |
| SetSysColors | WU32SetSysColors uses modern public USER ownership. Original calls private NtUserSetSysColors with SSCF flags; restoring the public definition conflicts with dllimport (C2491). Keep modern import, not a replacement color store. |
| WOWFindWindow | clglobal publishes wow_native_FindWindowA; original uses InternalFindWindowExA/FW_16BIT, requiring XP server WOW window classification. Modern HWND association lives in the existing task boundary. Keep that public call boundary. |
| UpdatePerUserSystemParameters | Original initializes global IME hotkeys, preload keyboard layouts, resource cache and NtUser per-user state under XP logon flags. The control process does not own the modern session's USER initialization; importing old globals would create a second session state. Original constants/providers are absent in real profiles. |
| Event | Calls NtUserEvent with private EVENT_PACKET and DDE critical-state bookkeeping. Modern DDE/clipboard transport owns that server packet, as detailed by hdata review. No compatible public event-packet ABI exists in the selected boundary. |
| InitTask | Original marshals12 arguments into XP NtUserInitTask. clglobal uses registered_init_task and the current task/lifecycle owner instead. Its launch, teardown and native HWND association are not the XP kernel task record. Keep the existing sole lifecycle owner. |
| ConvertMemHandle, CreateLocalMemHandle | Original converts between client memory and XP server clipboard handles via NtUserConvertMemHandle/CreateLocalMemHandle. Modern clipboard handles stay with the public USER provider (wuclip and hdata). Native USER exports do not supply those private names. |
| _SetWindowsHookEx, SetWinEventHook, NotifyWinEvent, RegisterUserApiHook | Original captures module strings/offsets and invokes XP private kernel registration/notification; NotifyWinEvent reads XP event-hook state. Actual wuhook and wow_hook_native_binding use public USER hooks and module lifetime. SetWinEventHook also fails C2491. No copied hook table is introduced. |
| ThunkedMenuItemInfo | clmenu's selected callers insert native menu items through InsertMenuItemW in wow_menu_parser_bindings. Original private call consumes a separate captured string plus XP menu/GDI-handle normalization. The native menu owner performs its own capture/validation; restoring the body is not merely adding an unused parser, and would require the unavailable private service or another adapter. Existing parsing/validation remains in clmenu, not reimplemented here. |
| DrawCaption, RealDrawCaption | Original uses guah.pfnDrawCaption and private GDI DC normalization before NtUserDrawCaption. Modern USER/GDI owns those handles and API hook state. Real compilation rejects the XP USER hook fields; retain the public native owner. |
| GetAsyncKeyState, GetKeyState | Original reads XP CLIENTINFO/server cache generations and key bit arrays before its NtUser fallback. wusercli/wstruc consume the modern queue's state. The retained task view is not the modern kernel input cache; copying the old arrays would not recreate its updates. |
| OpenClipboard | Original private call returns an extra fEmptyClient output and conditionally purges USER's clipboard cache. wuclip uses the modern clipboard owner; public OpenClipboard does not expose that private cache protocol. |
| _PeekMessage | Original reads/writes XP CLIENTINFO DBCS pending-message state around NtUserPeekMessage. Modern message retrieval owns queue and ANSI conversion; using the retained task view would add a competing conversion/pending store. |
| TranslateMessageEx, TranslateMessage | Original private NtUserTranslateMessage plus IME module function pointer implement USER input routing. Actual wumsg/wow32fax/wuser31 use public TranslateMessage. Preserve native IME/queue ownership rather than substituting XP global function pointers. |
| SetWindowRgn, RealSetWindowRgn | Original API-hook dispatch and private NtUser transfer explicitly DeleteObject on success; modern public API owns the transferred HRGN. The original private path cannot be layered onto public SetWindowRgn without changing ownership. |
| InternalGetWindowText | Calls the XP private NtUser text operation; modern HWND text ownership remains native. No private text store is supplied by this file. |
| ToUnicode, ToUnicodeEx | Private NtUserToUnicodeEx owns keyboard layout/dead-key state. Modern public input provider is retained; no duplicate XP keyboard state is constructed. |
| SetWindowStationUser | Original changes the station's user identity then calls Logon to reset console/NLS state. This process does not own the host logon station lifecycle. Its private provider and Logon are unresolved in the actual profile. |
| SetSystemCursor, FindExistingCursorIcon, _SetCursorIconData | Original uses private cursor-search/data structures and server calls. Modern HCURSOR and system cursors remain owned by USER32. Group compile emits unresolved-provider warnings; the private names are not USER32 exports. |
| _CreateWindowEx | The actual combo caller is constrained to atom class/null title/non-MDI in wow_control_create_window_ex. Original full path additionally requires private MDI parent views and CreateMDIChild/MDICompleteChildCreation, which have declarations but no selected implementations. Modern creation also resolves task class/words and reentrant lifetime through create_bound. Restoring the full function alone would leave unresolved MDI helpers and cannot replace the native ownership boundary. Do not claim that macro substitution and a successful object compile prove this boundary removable. |
| _LoadKeyboardLayoutEx | Original takes hFile, table offset and PKBDTABLE_MULTI_INTERNAL, then passes the private layout table to NtUserLoadKeyboardLayoutEx. Modern layout installation/loading owns that format and lifetime; the private provider is unresolved in the selected profile. |
| mouse_event, keybd_event | Original sends INPUT through NtUserSendInput. The host public input owner already handles these operations; no private syscall declaration/binding is added merely to duplicate that entry. |
| fnINWPARAMDBCSCHAR | Uses XP CLIENTINFO achDbcsCF and NtUserMessageCall; compile fails on the missing private DBCS state. Public native sender owns conversion. |
| fnCOPYGLOBALDATA, fnINPAINTCLIPBRD, fnINSIZECLIPBRD | These lock a client global-memory payload and pass its address to the XP private message dispatcher (COPY additionally frees it). Native message transport must own the matching capture/release contract; a public SendMessage alias is not equivalent. |
| fnINDEVICECHANGE | Converts three device payload layouts then passes them to NtUserMessageCall and frees temporary buffers. The original dispatch ABI and lifetime cannot be inferred from message ID alone; modern native sender retains this boundary. |
| fnIMECONTROL | Captures/converts LOGFONT/SOFTKBDDATA and uses private NtUserMessageCall. Host IME/message owner remains native; no private soft-keyboard state is added. |
| fnEMGETSEL, fnEMSETSEL, fnCBGETEDITSEL | Translate byte/character selection offsets using private PWND ANSI flags and repeated NtUserMessageCall. These complete units compile only with an implicit unresolved private dispatcher warning. Modern control message delivery already owns its encoding and procedure; no second conversion path is introduced. |
| BroadcastSystemMessageWorker | Constructs BROADCASTSYSTEMMSGPARAMS and calls CsSendMessage/FNID_SENDMESSAGEBSM, with private BSM/BSF bits. Public broadcast owns recipient validation and kernel dispatch; actual profile lacks these private contracts. |
| RegisterDeviceNotificationWorker, UnregisterDeviceNotification | Original dynamically calls two absent SETUPAPI CMP exports. Public modern register/unregister own the notification context. The direct export probe establishes the actual mismatch, not lack of callers. |

The original CalcCharacterPositionAtoW, UnicodeToMultiByteSize and
CalcCharacterPositionWtoA remain intact in the class profile. GetClassWOWWords,
_DefSetText and _SetWindowLongPtr retain their original algorithms except the
previously evidenced native dialog slot boundary. Prefix selection prevents
three objects from defining the same exported functions and supplies each real
ABI view; merging profiles would either duplicate definitions or impose the
private control layout on the two-word class view. No new profile is added.

The13 eliminated points are redundant line directives at original66,83,622,
1010,1011,1040,1041,1054,1055,1145,1356,2421,2832. Two surviving boundary points
at1067/2162 lose one line each. Seventeen residual points remain, comprising
include/profile boundaries, unconditional modern-owner omissions, and two
native dialog branch insertions. They remain pending owner retention decision.
Candidate tests: three current production compile profiles pass; raw original
body and original-header trials fail as documented. Delivery/tests are pending.

Final P30 cached build0,dual26,native control tests and real SOL Options pass;
see [receipt](p30-result.json). Source review and delivery are complete; remaining
retention decisions still require owner disposition.
