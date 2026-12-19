# Exact current-source test projections from the former generator. No copied
# product algorithm is maintained here; source edits trigger reconfiguration.
function(control_slice out source start end reverse_end)
  file(READ "${source}" text)
  string(REPLACE "\r\n" "\n" text "${text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
  string(FIND "${text}" "${start}" begin)
  string(FIND "${text}" "${start}" last REVERSE)
  if(begin LESS 0 OR NOT begin EQUAL last)
    message(FATAL_ERROR "Ambiguous control projection start: ${source}: ${start}")
  endif()
  string(SUBSTRING "${text}" ${begin} -1 tail)
  if("${end}" STREQUAL "")
    string(LENGTH "${tail}" length)
  elseif(reverse_end)
    string(FIND "${tail}" "${end}" length REVERSE)
  else()
    string(FIND "${tail}" "${end}" length)
  endif()
  if(length LESS 1)
    message(FATAL_ERROR "Missing control projection end: ${source}: ${end}")
  endif()
  string(SUBSTRING "${tail}" 0 ${length} body)
  string(SUBSTRING "${text}" 0 ${begin} prefix)
  string(REGEX MATCHALL "\n" newlines "${prefix}")
  list(LENGTH newlines line)
  math(EXPR line "${line}+1")
  set(${out} "${body}" PARENT_SCOPE)
  set(${out}_line ${line} PARENT_SCOPE)
endfunction()
set(message_client "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/clmsg.c")
control_slice(callproc "${message_client}" "ULONG_PTR GetCPD(" "" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/callproc-original.c"
  CONTENT "#include \"${NTVDM_REPO}/test/integration/wow-controls/dialog-getset/precomp.h\"\n#line ${callproc_line} \"${message_client}\"\n${callproc}" @ONLY)
set(editor "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/editec.c")
control_slice(edit_brush "${editor}" "HBRUSH ECGetControlBrush(" "UINT WINAPI QueryFontAssocStatus(void);" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/edit-brush.inc" CONTENT "${edit_brush}" @ONLY)
control_slice(edit_alloc "${editor}" "    if (!*((KPULONG_PTR)(pwnd + 1))) {" "    /*" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/edit-allocate.inc" CONTENT "${edit_alloc}" @ONLY)
set(dialog "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/dlgmgr.c")
set(keyboard "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/dlgmgr2.c")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/keyboard-message-table.c"
  CONTENT "#include \"control-client/default-precomp.h\"\n#define PROTOS_ONLY\n#include \"${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/inc/messages.h\"\n" @ONLY)
control_slice(keyboard_helpers "${keyboard}" "void xxxRemoveDefaultButton(" "FUNCLOG2(LOG_GENERAL, BOOL, DUMMYCALLINGTYPE, IsDialogMessageA" FALSE)
control_slice(keyboard_lookup "${keyboard}" "PWND _FindDlgItem(" "" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dialog-keyboard-helpers.c"
  CONTENT "#include \"control-client/precomp.h\"\n#line ${keyboard_helpers_line} \"${keyboard}\"\n${keyboard_helpers}\n#line ${keyboard_lookup_line} \"${keyboard}\"\n${keyboard_lookup}" @ONLY)
set(layout_marker "/* Original-layout operations; caller retains its task and window borrow. */")
control_slice(layout "${dialog}" "${layout_marker}" "" TRUE)
string(REGEX MATCHALL "BOOL WINAPI wow_original_dialog_" operations "${layout}")
list(LENGTH operations count)
string(STRIP "${layout}" stripped)
if(NOT count EQUAL 2 OR NOT stripped MATCHES "}$")
  message(FATAL_ERROR "Dialog layout projection changed")
endif()
control_slice(memory "${dialog}" "/* XP SP1 client/client.c registered dialog notification; original callback owner. */"
  "/* Copyright (c) 1985-95, Microsoft Corporation." FALSE)
control_slice(pointer "${dialog}" "VOID SetDialogPointer(" "/* Copyright (c) 1985-92" FALSE)
control_slice(lookup "${dialog}" "PWND _GetDlgItem(" "BOOL WINAPI wow_original_dialog_set_pointer(" FALSE)
control_slice(setter "${dialog}" "BOOL WINAPI wow_original_dialog_set_pointer(" "${layout_marker}" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dialog-memory-original.c"
  CONTENT "#include \"wow_edit_memory_bindings.h\"\n${memory}" @ONLY)
set(edit_client "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/editec.c")
control_slice(locks "${edit_client}" "PSTR ECLock(" "UINT GetActualNegA(" FALSE)
control_slice(dbcs "${edit_client}" "LPSTR ECAnsiNext(PED" "WORD DbcsCombine(" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/edit-memory-original.inc"
  CONTENT "#line ${locks_line} \"${edit_client}\"\n${locks}\n#line ${dbcs_line} \"${edit_client}\"\n${dbcs}" @ONLY)
set(single_client "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/editsl.c")
control_slice(caret "${single_client}" "int SLIchToLeftXPos(" "/***************************************************************************\\" FALSE)
control_slice(paste "${single_client}" "ICH PASCAL NEAR SLPasteText(" "/***************************************************************************\\" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/edit-paste.inc" CONTENT "${paste}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/edit-caret.inc" CONTENT "${caret}" @ONLY)
set(ime_client "${NTVDM_REPO}/src/compat/wow_edit_native_bindings.c")
control_slice(ime_sync "${ime_client}" "BOOL WINAPI SyncSoftKbdState(" "" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/edit-ime.inc" CONTENT "${ime_sync}" @ONLY)
control_slice(modal "${dialog}" "INT_PTR DialogBox2(" "void\nRepositionRect(" FALSE)
control_slice(modal_foreground "${dialog}" "#define IsInForegroundQueue(hwnd)" "/***************************************************************************\\" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dialog-modal-original.c"
  CONTENT "#include \"${NTVDM_REPO}/test/integration/wow-controls/dialog-lifetime/precomp.h\"\n#line ${modal_foreground_line} \"${dialog}\"\n${modal_foreground}\n#line ${modal_line} \"${dialog}\"\n${modal}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dialog-pointer-original.c" CONTENT "${pointer}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dialog-lookup-original.c"
  CONTENT "#include \"control-client/precomp.h\"\n${lookup}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dialog-finalization-layout.c"
  CONTENT "#include \"wow_user_client_view_layout.h\"\n${pointer}${setter}${layout}" @ONLY)

set(class_binding "${NTVDM_REPO}/src/compat/wow_standard_class_bindings.c")
control_slice(class_atoms "${class_binding}" "BOOL WINAPI wow_standard_classes_copy_client_atoms(" "static BOOL process_control(" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/class-atoms.c"
  CONTENT "#include <windows.h>\n#include \"wow_standard_class_bindings.h\"\n#line ${class_atoms_line} \"${class_binding}\"\n${class_atoms}" @ONLY)

# S26 restored the full resource owner; this focused fixture uses its exact
# template walker and modal entry, without reintroducing product partitions.
set(template_source "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/clres.c")
control_slice(template_walk "${template_source}" "PBYTE SkipIDorString("
  "FUNCLOG6(LOG_GENERAL, INT_PTR, WINAPI, DialogBoxIndirectParamAorW," FALSE)
control_slice(template_entry "${template_source}" "INT_PTR WINAPI DialogBoxIndirectParamAorW("
  "HBITMAP Convert1BppToMonoBitmap(" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dialog-template-original.c"
  CONTENT "#include \"control-client/precomp.h\"\n#line ${template_walk_line} \"${template_source}\"\n${template_walk}\n#line ${template_entry_line} \"${template_source}\"\n${template_entry}" @ONLY)

# Isolate native layout discovery without duplicating the linked Local defaults.
set(codepage_source "${NTVDM_REPO}/src/compat/ntuser_rtl_compat.c")
control_slice(thread_codepage "${codepage_source}" "USHORT WINAPI OpenNtUserThreadCodePage(VOID)"
  "PVOID WINAPI OpenNtUserRtlAllocMem(" FALSE)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/thread-codepage-original.inc"
  CONTENT "#line ${thread_codepage_line} \"${codepage_source}\"\n${thread_codepage}" @ONLY)
