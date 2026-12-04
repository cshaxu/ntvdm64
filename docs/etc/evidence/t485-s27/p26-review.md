# S27 P26 DIR199–223 complete-unit review (validated delivery)

25 files; 223/237 reviewed; 1691/1809 admission points. Current global 1728 points / 32623 lines, batch -2 / -42; cumulative -81 / -473, including prior delivered −79 / −431. Four format restorations plus one original-function restoration. Cached build, dual26, targeted checks and consolidated Full33/33 pass; see the final receipt. Stable pending approvals stay pending; partial recovery is not full-point recovery.

The five final file changes are clmsg −1/−2, ntstubs 0/−1, res.rc 0/−1, class −1/−8, getset 0/-30. Raw/exclusion-aware identities and counts are in [the receipt](p26-result.json); exact exclusion pairing is the finalized reference census, not the superseded ordinary matcher.

## Current corrections superseding historical paragraphs

clmsg: ValidateHwnd is provided by the current validation macro. That does not provide private queue state or the specific default/FNID services required by the omitted units. The deleted tail #line has no following retained C token; it is not justified by later mapping. clres: upOldIcoCur aliases upbih; capture the original bitmap before redirecting upbih to Fake. This is an alias-order repair, not pointer-width adaptation.

getset: MapClientToServerPfn is restored verbatim. Existing control-client selector now explicitly declares wow_user_gpsi and binds gpsi to it, preventing accidental linkage to WOW guest DWORD gpsi. Both mapper units use this binding. No current caller invokes the restored function, and SERVERINFO tables are not initialized. The inverse mapper is referenced by the reader, but its sole actual provider rejects negative GWLP_WNDPROC indices; class query has no production entry. This preserves original source and correct storage ownership, not tested runtime mapping capability. Final rebuilt objects and link confirm the independent typed symbol; The final package passed Full33/33; this does not establish the unused mapping branch as a new runtime capability.

## 199 clmenu.c

Current first658lines byte-identical to XP; only36line GetMenuInfo omitted. It calls ValidateMENUINFO, VALIDATEHMENU and reads PMENU fFlags/cyMax/hbrBack/dwContextHelpId/dwMenuData with kernel pointer conversion. Current native validation is IsMenu BOOL, never an XP object allocation. Real USER32 owns HMENU and public GetMenuInfo. Declaring PMENU or casting true/handle does not supply valid memory. Prior S26 exact restoration compilation fails at private layout; direct source independently demonstrates wrong ownership. Original SetMenu and resource parsers already restored with existing native provider boundary; no extra omitted harmless helper in this file.


## 200 clmsg.c, every retained omission unit

- UserCallWinProc, UserCallWinProcCheckWow and UserCallDlgProcCheckWow require native Win32ClientInfo, active-context activation and USERAPIHOOK before/after callbacks; same-thread guest callback bridge keeps scoped native/guest identity without interpreting modern TEB as XP. Restoring complete bodies cannot use the finite support TEB.
- DesktopWndProcWorker/A/W and MenuWndProcWorker/A/W use native ValidateHwnd/private server procedure arrays. The former absent-ValidateHwnd justification is withdrawn: a current macro provides validation. The specific private default/server procedure table and dispatch FNID ownership remain distinct prerequisites. ScrollBarWndProcWorker/A/W additionally use SBCalc/NtUserSBGetParms. SendMessageWorker/Timeout use original PTI, workers, hook tables and FNID message calls. Host USER is real send/scheduling owner; exposing missing declarations does not establish this state.
- InitUserApiHook, ClearUserApiHook, MDIRedrawFrame/RealMDIRedrawFrame, Reset/ForceReset/_EndUserApiHook use the same actual loader/module/active-call/unload owner. Independent CopyMsgMask, DefaultOWP and original inactive LAME_BUTTON units already restored. No broad justification is used to remove these harmless units again.
- Existing synchronous retirement guard after WM_MOVE is necessary under current real boundary: native SendMessage can destroy window and terminal code in compat/wow_window_words_binding.c979 marks borrowed WND retired; borrow lifetime keeps memory readable, not window alive. Continuing original WM_SIZE after this crosses retired object state. Existing fixture corroborates this permitted native callback sequence, not an arbitrary test-only mutation; no claim of new GUI failure reproduced here.
- Remaining IME_COMPOSITION/START/END and related notification forwarding use CLIENTINFO.dwTIFlags, private IMEWND.pimeui/IMEUI.hIMC and native default-IME activation identity. Public ImmGetCompositionString itself is available and is not omission justification. Independent IME_CHAR/SELECT/COMPOSITIONFULL/QUERYUISTATE are already restored. UI-state update region reads native SERVERINFO keyboard preference/PUSI/last-RIT-input, owned by actual USER; current native default path owns those operations. No new duplicate input tracker appropriate.
- CallWindowProcAorW/A/W need native call-proc data validation, activation contexts and UserCallWinProcCheckWow; exact declaration-complete control linked duplicate USER32 CallWindowProcW plus unresolved private providers. MenuWindowProcA/W already retained original. Native previous-procedure API is the real owner.
- DispatchMessageWorker and message time/extra-info/InSendMessage queries use CLIENTINFO/PTI and native queue/send state selectors. Restoring getters against partial local thread view would report wrong runtime state. Existing GetCPD source and comment are restored, not removed for lack of product use.
- Added #line after existing excluded branches is diagnostic-only; not proof original functions need deletion. Correctness-only code delta remains single retirement guard. No smaller functional change identified.


## 201 clres.c, omitted complete units by boundary

Accelerator group: CreateAcceleratorTableA/CopyAcceleratorTableA, DestroyAcceleratorTable, LoadAcceleratorsA/W, LoadStringA/W. Original FindAccResource/AddAccResource/LoadAcc and SplFind/FreeResource helpers remain restored. Full original group compiled with declarations but linked duplicate public USER32 APIs and unavailable private NtUserCreate/Copy/DestroyAcceleratorTable/LoadStringOrError. Native accelerator handles and cache/string loaders are actual owner; original cache wrappers must not intercept public calls with uninitialized alternate cache. No missing-prototype-only justification.

Cursor construction group: DestroyCursor, CreateIcoCur and frame/data helpers, CreateCursor/CreateIcon/CreateIconIndirect, GetIconInfo/GetCursorFrameInfo require private USER allocation, NtUserCallOneParam, _SetCursorIconData and object/module/resource metadata. Original modern opaque cursor handle cannot become XP private PCURSOR by typedef/cast. Their native allocation rollback is not supplied by existing finite DIB conversion.

LookupIconIdFromDirectory/Ex: an especially important actual runtime control—restoring these public definitions intercepted WOWEXEC calls and reached original RtlGetIdFromDirectory without its required bitmap display context; same-token P18 passed and P19 failed in mapped function RVA. Withdrawing wrappers restored real host public provider. Merely earlier compile/link success did not prove unused. Original lookup algorithm still retained for scoped callers; no second context/cache created.

LoadCursorIconFromResource/CreateIconFromResourceEx, LoadBmp, LoadBitmapW, LoadCursorA/W, LoadIconA/W, LoadImageW, LoadIcoCur/ObjectFromDIBResource, ConvertDIBIcon, WowServerLoadCreateCursorIcon, CopyImageFromRes/CopyIcoCur/CopyImage/InternalCopyImage all traced to private original FindExistingCursorIcon, OEM gpsi bitmap data/NtUserBitBltSysBmp, file-map/ANI allocation and cursor metadata commit. Existing production B boundary uses native public CreateIconFromResourceEx/LoadImage/CopyImage for actual host handles and scoped original DIB/menu algorithms. Restoring public LoadBitmapW over LoadBmp->LoadBitmapW binding creates recursion; not ordinary harmless helper restoration. S26 declaration-complete linked controls separately establish missing CreateIcoCur and native duplicate symbols. Keep those units omitted; do not claim all APIs absent. Independent GetIconIdEx/LoadDIB, LoadBitmapA/LoadImageA, CreateIconFromResource, original dialog creation and WowServerLoadCreateMenu were already restored and remain present.

Old icon-header alias fix is genuine source semantics: upOldIcoCur is a macro cast of upbih. Assigning upbih=&Fake before reading upOldIcoCur->abBitmap points at converted stack header rather than original bitmap. Current ordering captures input bits before redirect, preserving sizes and original doubled icon height. Keep two reordered statements and their mapping anchors. No system/name special case. Runtime bitmap fixture checks input+14 independently; it is not a made-up provider contract.

Four remaining exclusion anchors diagnostic-only, unchanged after rejected padding trial. No new complete restoration found without changing actual native provider ownership or adding parallel resource owner.


## 202 combo.c

All selected algorithmic code matches XP. Three differences are only diagnostic reset directives after existing COLOR_HOTTRACKING/LATER error exclusions. Classified as diagnostic material, NOT three functional repairs. Source changes unnecessary for runtime correctness. Rejected blank-padding alternative exposed+19 rawdiff lines rather than hiding them. Six error exclusions unchanged; no production branch selection change.


## DIR203 src/non-mvdm/windows/core/ntuser/client/dlgbegin.c

Raw 14/70; nonerror 10/42; exclusions 3; delta0/0.

- X07686 XP853 -0/+2: DS_CENTERMOUSE reads original gpsi cursor at placement after preceding callbacks; local retained SERVERINFO is not continuously updated native shared USER state. Existing GetCursorPos query supplies current datum without replacing placement algorithm.
- X07687 XP1003 -0/+6: Native HWND already exists when retained ValidateDialogPwnd allocation/promotion fails. Original failure label only frees font/menu; destroy the owned window and clear attached menu ownership before existing label.
- X07688 XP1004 -0/+2: Closing scope belongs to the same failure cleanup; original goto remains intact, with no second failure state machine.
- X07689 XP1041 -1/+9: Writing private PDLG.lpfnDlg does not populate actual modern native dialog slot. Use existing A/W SetWindowLong slot owner; distinguish successful zero old value via LastError and retire HWND once on failure.
- X07690 XP1081 -0/+2: Root WM_SETFONT is synchronous application dispatch; native destruction can finalize PDLG before outer creation resumes. Check existing exact terminal state before further PDLG use.
- X07691 XP1186 -1/+7: GetEditDS invokes registered guest GlobalAlloc callback, potentially entering notification/compaction application code. Acquired segment has not transferred to destroyed PDLG; release it once and use original return path.
- X07694 XP1265 -0/+3: Child native creation synchronously runs application creation callbacks that may destroy root; stop before original parent PDLG continuation.
- X07695 XP1287 -0/+2: Child WM_SETFONT can synchronously destroy parent; stop before subsequent parent/default-button use.
- X07696 XP1292 -1/+4: WM_GETDLGCODE result is not safe to publish into parent PDLG until parent lifetime is rechecked after callback. Existing fSuccess carries result; no added persistent state.
- X07697 XP1372 -0/+2: WM_CHANGEUISTATE callback may retire dialog; next original PDLG.fEnd access requires exact terminal check. Original return compatibility for16-bit callers retained.


## DIR204 src/non-mvdm/windows/core/ntuser/client/dlgend.c

Raw 9/67; nonerror 1/3; exclusions 3; delta0/0.

- X07700 XP76 -0/+3: EndDialog enables owner before writing dialog result. Native EnableWindow synchronously sends WM_ENABLE and application may destroy dialog. Original WND borrow is still valid storage but PDLG is finalized; return FALSE before first write. No added guard after later original focus/hide/activation edges.


## DIR205 src/non-mvdm/windows/core/ntuser/client/dlgmgr.c

Raw 10/189; nonerror 9/173; exclusions 1; delta0/0.

- X07705 XP221 -0/+3: First promotion initializes actual modern USER dialog storage through native DefDlgProc while original retained lookaside owns only its separate XP PDLG. Provider temporarily clears/restores existing callback slot so WM_NULL is not extra application dispatch.
- X07706 XP497 -1/+5: WM_NOTIFYFORMAT and DWL_MSGRESULT belong to actual native dialog owner; private resultWP is not that slot. Native notify is dispatched once, and private WM_FINALDESTROY must bypass an already retired native HWND.
- X07707 XP505 -1/+1: Actual A/W native DLGPROC slot is sole procedure owner; original private lpfnDlg remains unset, so use existing slot lookup.
- X08308 XP511 -3/+2: Invoke native procedure with actual A/W CallWindowProc binding and existing guest/native callback wrapper, preserving original subsequent destruction check and message result policy.
- X07708 XP773 -1/+3: Default-button check synchronously sends messages; parent may finalize before result assignment. Existing exact terminal check protects PDLG while retaining original successful result.
- X07709 XP937 -3/+1: Original private MB_DlgProc symbol has no actual linked provider; WOW MessageBox uses native USER implementation, whose private procedure is not in retained PDLG.lpfnDlg. Restoring original comparison either fails link or requires importing incompatible private MessageBox ownership; do not fabricate zero stub.
- X07710 XP991 -1/+2: Return actual native DWL_MSGRESULT, not separate retained resultWP; real native owner probe establishes nonzero native result while private field stayszero.
- X07711 XP1091 -0/+2: WM_CANCELMODE can synchronously destroy modal target before original disabled-parent/PDLG accesses. Check existing terminal state once at return boundary.
- X07714 XP1451 -0/+144: Appended original units TellWOWThehDlg/GetEditDS/ReleaseEditDS from client.c, SetDialogPointer from miscutil.c, _GetDlgItem from wow.c are actual notification/allocation/private-layout providers. Three narrow owned/set/finalize operations adapt retained layout and exact original finalization. Original whole-file owners are not selected mirrors; moving these to F creates forbidden outer provider coupling, moving private layouts to B violates boundary. Original algorithms remain unchanged and attributed.


## DIR206 src/non-mvdm/windows/core/ntuser/client/dlgmgr2.c

Raw 13/121; nonerror 4/19; exclusions 3; delta0/0.

- X07721 XP638 -0/+5: WM_GETDLGCODE can destroy queried target; original WND lock retains allocation, not live native control. Unlock exact target and use existing processed-message return before focus/click.
- X07722 XP647 -0/+4: Original PBUTN stays referenced across DlgSetFocus; inner button destroy scope cannot retain it beyond inner return. Enter existing outer same-control lifetime scope before taking this pointer.
- X07723 XP652 -2/+6: Finally clears original BST_DONTCLICK and releases outer scope on normal/exceptional return. Existing scope defers original lookaside physical free, not logical cleanup or messages.
- X07724 XP724 -0/+2: Single label reuses original caller unlock/return cleanup after target retirement; no independent state machine or resultpolicy.


## DIR207 src/non-mvdm/windows/core/ntuser/client/dmmnem.c

Raw 6/54; nonerror 3/18; exclusions 2; delta0/0.

- X07735 XP348 -0/+2: Stack-local existing button lifetime scope for original PBUTN held by mnemonic selection.
- X07736 XP350 -0/+3: Enter outer scope before PBUTN reference and focus callbacks; original inner button procedure lifetime ends tooearly for caller's subsequent bitclear.
- X07737 XP358 -3/+10: Finally clears BST_DONTCLICK and releases retained allocation; after focus callback destroys target, unlock exact WND and return original no-target value before further search/click. Uses original terminal flags and current scope, no new registry.


## 208 editec.c (all4 blocks)

Two omissions touch only INPUTCONTEXT.fdw31Compat/F31COMPAT_ECSETCFS, one clear and one set. Original pointer locals already restored; native SDK immdev.h supplies public INPUTCONTEXT, while XP private immp.h extends it beyond dwReserve[3], uSavedVKey/fChgMsg/fdwFlags. The production fpImm* aliases use actual host IMM contexts, not allocated XP private context structures. Writing the old extra offset into native context is not justified by reinstating a typedef. S26 editec-review.md actual same-profile C2039 proves public layout does not expose the field, but native HIMC ownership is the stronger reason. Public notify/cancel/font/composition/release paths remain original. This is an explicitly limited legacy compatibility behavior, not proof all East Asian IME paths passed.

ECGetControlBrush foreign-thread path passes private PWND in LPARAM to original DefWindowProcWorker. Current wow_edit_default_control_color preserves recipient and thread routing: messages other than WM_CTLCOLORSTATIC and controls with known creation facts still use original default algorithm. Only genuinely absent native creation facts (ERROR_NOT_FOUND) use host native default; other lookup errors propagate. That path retains exact source/recipient borrows and converts PWND to HWND before native call. Native WM_CTLCOLOR LPARAM expects HWND, so blind restoration would cross the actual API with wrong object identity, not simply fail a fixture.

The appended finalizer is consumed through generated wow32-dll-entry-bridge.c131 control_entry_provider and B wow_control_finalize_window. B owns task/borrow scope; C owns WND/EDIT/COMBO/LBIV/FNID layout. Uninitialized/previously-cleaned states succeed without manufacturing resources; deleted/wrong-type states fail. Existing original WM_FINALDESTROY handlers free recovered private control state, then C verifies CLEANEDUP. Native DestroyWindow alone cannot release an independent recovered LBIV/PED allocation; copying layout into B or creating another cleanup state would be worse. Literal0x0070 matches original WM_FINALDESTROY; no separate lifecycle machine. Preserve error on success. Actual owner allocation survives callbacks through existing borrow contract. No unused helper in this tail.


## 209 getsetc.c (four points)

Two original cases each have selected modern branch plus intact original else: DWLP_DLGPROC and DWLP_MSGRESULT. B wow_dialog_host_get in wow_dialog_slots.c is a direct GetWindowLongA/W call, no parallel store. Original DIALOG.lpfnDlg/CPD token and resultWP cannot represent native USER's registered procedure and actual result slot. Current dialog procedure replacement uses same host getter; real modern USER supplies A/W conversion. DWLP_USER and complete original GetWindowData remain source intact. Original negative-index implementation was restored earlier because native selector already routes ownership before it; this review does not re-add a redundant refusal. Keep narrow two branches, original algorithms in else, and associated #line. Diagnostic offsets are not the functional reason for branch selection.


## 210 hdata.c (two difference points, nine omitted complete functions)

Boundary is native HDDEDATA instance/handle namespace, NOT all DDE support or absence of callers.

|Original unit|Actual required owner|
|---|---|
|DdeCreateDataHandle|ValidateInstance plus instance error state and DDE critical section|
|InternalCreateDataHandle|DDEMLDATA allocation, instance-bound CreateHandle and HTYPE_DATA_HANDLE|
|DdeAddData|ValidateCHandle, PciiFromHandle, private flags/backing allocation|
|DdeGetData|Same native instance/handle validation, size, error owner|
|DdeAccessData|Private entry lookup before exposing backing memory|
|DdeUnaccessData|Private entry lookup before unlock|
|DdeFreeDataHandle|Private entry flags and InternalFreeDataHandle|
|InternalFreeDataHandle|Private flags, registry destruction plus backing-data ownership|
|ApplyFreeDataHandle|DDE critical-section wrapper around same private free|

Every unit was read in original difference; even short ApplyFreeDataHandle delegates the same private namespace and is not an independent HGLOBAL utility. Original ddemlcli.h defines gcsDDEML/CL_INSTANCE_INFO/DDEMLDATA and typed table. Native public DdeInitialize/Create/Get/Free use native namespace; S26 hdata-review.md actual native probe confirms real roundtrip and private registry providers unexported, plus original-body control's missing type/contract. Importing those private tables would introduce second DDEML service, not bind old entries to native ones. Cannot fix with missing-prototype declarations or opaque-handle casts.

Retained FreeDDEData instead takes DDE wire HGLOBAL and GDI objects. clglobal registration exports it and actual WOW wumsg.c928/1246 invokes it. Retained CopyBitmap/CopyPalette/CopyDDEData original bodies remain even without demonstrated product users. wow_dde_data_bindings.h supplies actual published DDE_DATA wire format, retail assertions and normal host allocation/lock/GDI calls, and original w32w64 pointer macros. Replacing spelling with a new precomp wrapper would transfer identical declaration complexity rather than restore private USER compile environment. No new copied algorithm or exclusion needed.


## 211 lb1.c (one15line insertion)

Two actual C-layout providers, original body otherwise unchanged. wow_original_list_caret_ready is registered in generated bridge and called in compat/wow_edit_entry_bindings.c307 after existing state/task borrow. Original lboxrare.c frees lookaside LBIV then sets FNID_CLEANEDUP_BIT; original xxxLBoxCaretBlinker obtains pLBIV immediately. Retaining WND allocation does not keep freed LBIV valid. Exact FNID_LISTBOX predicate rejects cleaned/deleted status without another timer registry. No claim that a fresh crash was reproduced here.

NtUserGetListBoxInfo serves actual original LB_GETLISTBOXINFO atlb1.c733. It reads borrowed original LBIV and returns itemsPerColumn for multicolumn else cMac, matching final field choice in original kernel/winable2.c xxxGetListBoxInfo. Kernel attachment/probing/private-class validation is not reusable in a standalone client object. Host native getter refers to different control allocation; re-sending same LB_GETLISTBOXINFO would recurse. Current ValidateHwnd participates in existing borrow ownership. Two tiny callbacks beside C layout are the minimal actual ownership boundary, not an external provider moved here solely for aesthetics.


## 212 lboxctl2.c (one6line deletion)

Original same-position WM_MOUSEMOVE filter requires SERVERINFO.bLastRITWasKeyboard, an RIT-global last-input source fact. Message type or position alone cannot distinguish synthetic move after keyboard navigation from real mouse input. Current finite control context has no such owner; no B duplicate field is available to remove in favor of original. User explicitly approved omitting this filter during XP migration; no new claim of exact XP keyboard-hover compatibility. Introducing desktop input hooks/state merely to restore this legacy filter contradicts the approved boundary and adds unrelated lifecycle. Preserve original remainder of mouse processing. #line1341 keeps diagnostic location but does not itself justify the omission.


## DIR213 src/non-mvdm/windows/core/ntuser/client/mngrayc.c

Raw 5/31; nonerror 3/9; exclusions 2; delta0/0.

- X07800 XP76 -0/+2: Two actual product compilations have distinct atlas/resource owners: DrawState and Button BitBltSysBmp. Compiling full DrawState/BltColor into Button profile duplicates symbols and uses wrong invocation resource. Keep one contiguous profile boundary, not another implementation.
- X07804 XP313 -0/+5: Scratch bitmap selection failure does not transfer newly created bitmap to current owner. Delete that exact untransferred handle before original leave; otherwise bitmap leaks and scratch dimensions advance while old bitmap remains selected. Actual wow_control_draw_select transfers only on nonzero/non-HGDI_ERROR success.
- X07808 XP617 -0/+2: Closes the single real Button-blit-only composition boundary. Original drawing functions remain selected in full DrawState object.


## DIR214 src/non-mvdm/windows/core/ntuser/client/ntcftxt.h

Raw 16/1339; nonerror 10/1305; exclusions 3; delta0/0.

- X07812 XP25 -63/+1: InternalFindWindowEx/FindWindowEx/FindWindow capture strings into XP five-argument private NtUserFindWindowEx namespace. Current actual WOW consumers call public USER FindWindow and modern HWND namespace, not XP FW_16BIT server classification. Keep visible omitted complete wrappers.
- X07813 XP179 -237/+1: GetClipboardFormatName, GetKeyNameText, GetMessage, GetKeyboardLayoutName, MapVirtualKey use private XP clipboard/layout/queue providers. GetMessage additionally owns XP CLIENTINFO DBCS pending state; modern USER queue already owns that conversion. Original declaration/cache units outside bodies retained.
- X08309 XP428 -154/+1: MapVirtualKeyEx, PostMessage and PostThreadMessage require private layout/queue services and XP DBCS/WM_COPYGLOBALDATA protocol. Existing public send/layout owners do not accept that protocol; adding names alone cannot bind it. Original cache declarations retained.
- X07817 XP641 -0/+3: InitClsMenuName allocates two menu strings before COPYLPTSTRID capture can fail. Existing error macro frees capture, not menu copies; caller returns immediately on failure. Two LocalFree calls release actual owned allocations, resource IDs do not enter allocating failure path.
- X07818 XP643 -67/+1: SetClassLongPtr transfers private CLSMENUNAME aggregate via XP syscall, unlike public native value/menu-name ownership. Original _WIN64 alternative preserved as original excluded arm. RegisterClassExWOW retained complete.
- X07819 XP899 -146/+1: RegisterWindowMessage, RemoveProp, SetProp require native namespace/packed atom protocol; SendMessageCallback/SendNotifyMessage require XP CsSendMessage function IDs and asynchronous callback ownership. Current CsSendMessage providers explicitly support only default/control conversion, not these operations; public native async API is owner.
- X07820 XP1093 -37/+1: VkKeyScan uses private layout/codepage state; public native owner already provides selected layout translation. Independent hVKSCachedHKL/uVKSCachedCP declarations remain.
- X08310 XP1135 -162/+1: VkKeyScanEx and EnumDisplayDevices use private layout/display topology calls and counted-string/structure conversion. Current public API owns actual modern layout/topology; no private equivalent bound.
- X07821 XP1318 -167/+1: EnumDisplaySettingsEx requires private DEVMODE conversion/service. Retained original EnumDisplaySettings wrapper already delegates to actual public Ex API; restoring this body replaces valid provider with private unresolved service.
- X07822 XP1503 -261/+0: ChangeDisplaySettingsEx uses private display/GDI conversion; CallMsgFilter needs XP TEB.Win32ThreadInfo/UserThreadConnect/hook bitmap; DrawCaptionTemp private text/DC service; RealGetWindowClass/GetAltTabInfo private object queries. Modern public import owners exist and whole-body trials fail at actual private fields/imported definitions. No harmless independent declaration lost in this final function group.


## DIR215 src/non-mvdm/windows/core/ntuser/client/ntstubs.c

Raw 62/3239; nonerror 17/2221; exclusions 10; delta0/0.

- X07823 XP12 -0/+2: Three selected objects need class-query, control-text and dialog-getset views without defining each other's symbols. Original precomp alone does not supply two-word native class view; preserve one composition selection.
- X07824 XP13 -0/+8: Class profile binds actual current borrowed class words/capture ABI; control profiles retain original private precomp. No duplicate class state created.
- X07825 XP21 -1/+1: csrhlpr.h includes inline UserConnectToServer into XP USERSRV CSR protocol and private USERCONNECT/PDBGHEAPSTAT, not standalone native USER client. Actual restored header fails all three profiles; private connection ownership is reason, not missing file.
- X07826 XP24 -24/+1: SetSysColors uses XP private SSCF service while WU32 uses actual public USER system-colour owner; WOWFindWindow requires FW_16BIT kernel classification whereas current registration publishes native HWND association. Keep original disabled IMM branch separately.
- X07828 XP68 -9/+1: UpdatePerUserSystemParameters initializes XP logon/IME/layout/resource session state. Standalone worker must not replace native session authority with second USER initialization.
- X07830 XP85 -55/+2: Event consumes XP private EVENT_PACKET and DDE critical bookkeeping; native DDE/clipboard owns actual server transport. Retained GetClassWOWWords uses separate admitted borrowed two-word view.
- X07831 XP169 -298/+2: InitTask12-argument XP kernel task contract replaced by existing registered task lifetime. ConvertMemHandle/CreateLocalMemHandle require private server clipboard handles; _SetWindowsHookEx/SetWinEventHook/NotifyWinEvent/RegisterUserApiHook require XP hook registration/state. Modern public providers own corresponding task/native hook/clipboard lifetimes. No fake private service stubs.
- X07833 XP624 -284/+2: ThunkedMenuItemInfo needs private captured menu/GDI protocol; actual clmenu inserts native items via public owner. DrawCaption/RealDrawCaption require XP guah and private DC mapping. GetAsyncKeyState/GetKeyState require original CLIENTINFO cache generations; OpenClipboard extra cache-empty result; _PeekMessage XP DBCS pending state. Native owner contracts are not reproduced by restoring these wrappers.
- X07834 XP939 -0/+4: Native dialog DLGPROC actual owner uses public A/W slot exchange. Original private PDLG.lpfnDlg/CPD algorithm retained under original-ownership alternative; using it in selected native profile would create second procedure state.
- X07835 XP1006 -0/+2: Closes native ownership alternative without deleting original setter body. Remaining original window-long behavior preserved.
- X07842 XP1067 -1/+1: Ends dialog-getset object selection; original BUILD_WOW6432 error arm retained, not newly hidden source.
- X07844 XP1147 -169/+1: TranslateMessageEx/TranslateMessage require XP IME routing; SetWindowRgn/RealSetWindowRgn private region ownership differs from public API transfer; InternalGetWindowText private server text; ToUnicode/ToUnicodeEx private layout/dead-key state. Native USER queue/GDI providers remain sole owners.
- X07846 XP1358 -136/+2: SetWindowStationUser/Logon owns host logon-station initialization, unavailable in worker; SetSystemCursor/FindExistingCursorIcon/_SetCursorIconData require private cursor server records and services. Current modern USER owns native cursors, not retained XP layout. _DefSetText remains exact original selected body.
- X07847 XP1519 -588/+3: _CreateWindowEx has private MDI helpers and kernel class ownership absent from modern creator; current actual combo consumer uses constrained native creation. _LoadKeyboardLayoutEx takes XP private keyboard file/table format. mouse_event/keybd_event call private input dispatcher. Message thunks fnINWPARAMDBCSCHAR, fnCOPYGLOBALDATA, fnINPAINTCLIPBRD, fnINSIZECLIPBRD, fnINDEVICECHANGE, fnIMECONTROL require XP CLIENTINFO and private capture/release/message dispatch. Public SendMessage alias is not equivalent; modern input/message transport remains owner.
- X07848 XP2162 -1/+1: Ends class-profile original CalcCharacterPositionAtoW/UnicodeToMultiByteSize/CalcCharacterPositionWtoA helpers; all three remain original, not deleted for lack of callers.
- X07850 XP2423 -404/+1: fnEMGETSEL/fnEMSETSEL/fnCBGETEDITSEL use private PWND encoding flags and repeated NtUserMessageCall, not modern public control conversion. BroadcastSystemMessageWorker adds XP private BSM parameter/FNID dispatch. Native message/broadcast API owns current recipients and conversion.
- X07852 XP2834 -217/+0: RegisterDeviceNotificationWorker/UnregisterDeviceNotification dynamically load CMP_RegisterNotification/CMP_UnregisterNotification from SETUPAPI. Actual recorded native export probe finds neither; native public registration pair owns contexts. Compilation alone with implicit/import warnings is not runtime compatibility.


## DIR216 src/non-mvdm/windows/core/ntuser/client/res.rc

Raw 3/13; nonerror 3/13; exclusions 0; delta0/-1.

- X07853 XP14 -0/+2: Existing RC-only ABI supplies exact original OEM IDs not exposed by selected private-header composition; real original image resources all remain at original IDs/paths. No resource loader duplicate.
- X07854 XP29 -1/+2: Original USER32 common.ver conflicts with WOW32's VERSION1 resource, confirmed CVT1100. Keep omission, remove one unnecessary blank replacement line before #line30. Public product version owner remains WOW32.
- X07855 XP72 -7/+1: Original low-ID strings2/13/14 collide in STRING block1 with actual WOW32 critical error strings. Real same-product resource link fails CVT1100; changing IDs would break original consumers. All nonconflicting original resource blocks remain.


## DIR217 src/non-mvdm/windows/core/ntuser/client/rtlinit.c

Raw 7/20; nonerror 2/6; exclusions 4; delta0/0.

- X07857 XP16 -1/+3: Native process heap/critical section and scratch TEB supply original ANSI capture/lookaside algorithms. Original USER precomp implies private CSR/kernel setup absent in modern worker. Existing two bounded interfaces retain original structures and algorithms, not duplicate pools.
- X07858 XP18 -1/+1: Original ntimage.h duplicates SDK IMAGE structures already provided by real forced nt.h/windows.h. Full pinned original header trial fails C2011 in both actual profiles; not retained merely because header was missing. No IMAGE consumer in these original capture/lookaside units.


## 218 usercli.h

Two units: three original includes; three inline loader-lock helpers. The retained includes already restore DDEML tracking, original callproc/usercall/w32err and generated scf declarations. wowuserp is already supplied by the shared ABI owner before WND layouts with software-CPU callback convention; direct reinclusion repeats unguarded original records. immstruc/immuser conflict with SDK tagINPUTCONTEXT supplied to the actual native HIMC implementation. Historical S26 compiler checks identified C2011 rather than relying only on an absent consumer. The loader helpers access NtCurrentPeb()->LoaderLock and compare real TEB thread identity; the current scratch PEB intentionally holds worker environment and has no native loader lock. Adding a dummy field/lock would not lock the Windows loader. No standalone recoverable body exists among these three helpers. Evidence: usercli-review.md plus current usercli.h.current.diff. Restoring unused independent declarations is allowed; these omissions are not justified merely by unused status.


## 219 winmgrc.c

Actual retained algorithms include FChildVisible, RealSetScrollInfo, GetAppCompatFlags/2, RealAdjustWindowRectEx, IsWindowUnicode, ShowWindowNoRepaint, IsWindowInDestroy and IsServerSideWindow. P21 changed the dlgbegin.c:847 binding to native-frame/precomp.h: ResearchNativeAdjustWindowRectEx calls native AdjustWindowRectEx. The original RealAdjustWindowRectEx remains retained here; this caller replacement is native integration, not original algorithm restoration. The original hook entry still calls the retained body directly instead of a second guah hook lifecycle. Full-file omission inventory checked against winmgrc-review.md and raw original:

* GetWindowWord and AdjustWindowRectEx public bindings are native USER32; replacing them publishes a projected XP private window implementation in place of real host extra bytes/geometry. Prior actual link check reported GetWindowWord duplicate definition.
* GetClassNameW calls private NtUserGetClassName; native class ownership cannot be supplied by merely declaring that missing private syscall.
* GetFocus/GetCapture/GetActiveWindow/GetCursor/GetInputState/IsGUIThread access private native input queue/thread state. Worker shared views are not the authoritative current Windows queue.
* AnyPopup traverses private desktop root; MapWindowPoints and GetLastActivePopup use private window geometry/identity. Existing native bindings own these facts, including host desktop/DPI. GetWindowThreadProcessId/PtiWindow require private handle table and THREADINFO, not HWND casts.
* GetScrollPos/GetScrollRange/GetScrollInfo/RealGetScrollInfo require original pSBInfo/private NtUserSBGetParms; native scrollbar storage belongs to USER32. Original RealSetScrollInfo already restored.
* SetScrollInfo hook entry requires guah private hook lifecycle; original retained real implementation remains available.
* TestWindowProcess/IsHungAppWindow require private NtUserQueryWindow; CreateSystemThreads/PtiCurrent require native thread construction/private TEB state.
* AnimateBlend/AnimateWindow require private NtUserUpdateLayeredWindow and native drawing ownership; ScrollWindowEx/SmoothScrollWindowEx depend on private DC and reader-mode atom state. Prior declaration-complete checks still showed unavailable private imports, not only missing includes.

No independently safe omitted complete function established. Do not restore by changing its name/signature into another parallel implementation. S26 report contains per-unit private provider and countercheck paths; current source hash is unchanged.


## 220 kernel/class.c

Read actual wow_class_words_binding.c: RegisterClassExA at lines34/451 publishes native classes; UnregisterClassA at521 must succeed before metadata detachment. Original four retained registration/removal/lookup algorithms use explicit invocation contexts. The C helpers initialize original CLS identity/menu fields and commit unregister output only on success; these avoid B interpreting the private original layout. An original void DestroyClass cannot express native UnregisterClassA failure; treating failure as success would detach a live class and transfer its menu ownership incorrectly.

Complete omitted units and real contracts (not lack of callers): ClassAlloc/ClassFree need kernel desktop allocation; ValidateAndLockCursor needs PCURSOR handle-table validation/locking; InternalRegisterClassEx needs kernel process/desktop atom and clone publication; _GetWOWClass/_GetClassInfoEx need kernel desktop clones and CPD; _SetClassWord/xxxSetClassLongPtr need process ownership and clone writes; UnlockAndFreeCPDs needs native handle-table destruction flags; DestroyClassBrush/DestroyClass need kernel shared brush, pool, desktop, cursor and clone destruction; GetClassIcoCur returns PCURSOR rather than HICON; SetClassCursor/xxxSetClassData need kernel object locking and clone propagation; ReferenceClass/DereferenceClass need desktop clone ownership; DestroyProcessesClasses drains kernel-owned lists with void destruction semantics. Current host class APIs own these operations. Merely adding declarations cannot make user-mode projected CLS a kernel allocation.

All three existing compile profiles and original condition exclusions are preserved. The previous harmless LPWNDCLASSVEREX spelling restoration is already present. No new framework proposed. Evidence class-kernel-review.md enumerates each original line and actual declaration-complete compiler boundary. #line at detached excluded branches only records original diagnostics, not a functional claim.


## 221 kernel/cleanup.c

All three original traversal algorithms retained. Read actual wow_cleanup_bindings.c in this audit: builds a transient tree from enrolled native windows via GetAncestor(GA_PARENT), detects native procedures versus guest dispatch entries, invokes original cleanup synchronously, then restores old root and clears links in __finally. This is an invocation view, not another persistent desktop tree. Context parameter is needed to identify that view without ambient current state.

Original assignments to projected lpfnWndProc/class procedure do not change native dispatch. Existing setters call SetWindowLongA or wow_class_words_restore_procedure and update matching identity; setters reject invalid/mismatched enrolled windows. The guest-procedure discriminator prevents interpreting arbitrary native pointer bits as a guest module. Native class destruction can fail, unlike original void kernel DestroyClass, so object_release_failed and the early return avoid endlessly revisiting an unchanged live entry. Actual lifecycle callers at wow_user_task_lifecycle.c:1633/1695 consume failure. Original loops and ordering remain. No complete omitted function to restore.


## 222 kernel/exitwin.c

Six omitted complete functions: PrepareForLogoff needs PETHREAD/PROCESSINFO job state; NotifyLogon needs windowstation LUID and logon PWND; InitiateShutdown needs kernel session privilege/windowstation/thread locks; EndShutdown frees session desktop/clipboard/font/atom state; xxxClientShutdown2 and xxxClientShutdown require kernel revalidation/thread locks/global notification/window timers and desktop BWL traversal. A worker must not pretend to own those host session objects. Original registration allocation, failure free, callback storage and list insertion are retained.

The sole retained registration now receives its actual process context. Original ObReferenceObjectByHandle returns a kernel event object pointer; user-mode consumers wait/signal with a HANDLE. Read wow_task_event_binding.c: DuplicateHandle with DUPLICATE_SAME_ACCESS, NtQueryObject validates Event type and EVENT_ALL_ACCESS, failure closes copy. taskman.c signals the retained event; wow_user_task_lifecycle.c:1858–1859 closes it. This preserves a durable reference independent of the original caller handle and cannot be replaced by an unchecked raw handle. No additional state machine/queue. Existing heap allocation replaces kernel quota pool while retaining allocation/failure behavior.


## 223 getset.c

Original `_SetWindowWord`, `FindPCPD` and the original surviving setter units
remain; no unused code is proposed for deletion. The seven original excluded
conditions remain untouched. After restoration of MapClientToServerPfn, the five remaining unconditional omitted units have distinct
resource contracts: DefSetText desktop allocation of WND text; FCallerOk kernel
THREADINFO/EPROCESS system/logon identity; xxxHandleOwnerSwitch native locked
thread-input/shell ownership; xxxSetWindowData kernel CPD/menu/style/window locks;
GetCPD TYPE_CALLPROC kernel handle allocation. MapClientToServerPfn is now restored; see final binding below. Modern HWNDs are not pointers to those objects.

Actual modern boundary independently checked: control-client/precomp.h maps
FCallerOk to wow_window_client_owns_state. Its implementation in
wow_window_client_state_bindings.c borrows the exact enrolled state/capability,
rejects copied WNDs and does not treat a retired HWND as revived. This is bounded
ownership validation, not a fake kernel privilege check. Restoring the original
privilege routine cannot validate this distinct object domain. Native dialog
result changes in wow_dialog_slots.c call Get/SetWindowLongA/W; retaining only
the XP PDIALOG result scalar cannot publish the result used by native dialogs.

Added layout operations are registered once from the real DLL entry bridge and
consumed by window_words/client/private-access/creation owners. Registration
alone is not necessity evidence: the independent requirement is to manipulate
C-private WND/WW/CLS fields while B owns allocation, borrow lifetimes and native
HWND observations. Capture/restore/state extent, initialize/promote/refresh,
links/name/fnid/destroyed and creation-class decoding each perform that boundary.
Promote preserves already-published links and returns old name for outer release;
refresh does not free it while borrowed. Replacing these with kernel desktop
creation would introduce a second native object owner. No smaller equivalent
whole-unit original provider was identified in the original file.


## Restored getset unit and final binding

Original XP MapClientToServerPfn (XP lines 981–1011) is present as original text. The selector option WOW_ORIGINAL_WINDOW_PROC_MAPPING reuses the existing shared precomp; its final explicit wow_user_gpsi declaration/macro binding resolves the host/guest symbol collision. No extra shim/table initialization or new caller was added. This source recovery reduces 30 difference lines with no point increase. The earlier unshipped candidate included an extra blank line misclassified in this review as a diagnostic point. Root identified and removed it; X08338 was never allocated or delivered.
