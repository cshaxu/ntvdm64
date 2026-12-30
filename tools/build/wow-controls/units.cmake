include("../SourceProjection.cmake")
set(control_flags "/nologo /TC /MT /O2 /W4 /Gz /DSTD_CALL /DUNICODE /D_UNICODE /I \"${CMAKE_BINARY_DIR}\"")
set(handlers "${NTVDM_REPO}/src/compat/wow/handlers.c")
set(entries "${NTVDM_REPO}/src/compat/wow/wow_window.c")
ntvdm_source_projection(storage.inc "${handlers}" "#include <commctrl.h>" "static char *compat_wow_native_bytes" "" TRUE)
ntvdm_source_projection(edit.inc "${handlers}" "#include <commctrl.h>" "static HWND WINAPI compat_wow_create(" "" TRUE)
ntvdm_source_projection(native.inc "${handlers}" "static void WINAPI compat_wow_drop(" "static HWND compat_wow_publish(" "" TRUE)
ntvdm_source_projection(dialog.inc "${entries}" "WORD WINAPI W32GlobalAlloc16" "" "" TRUE)
set(observation "${NTVDM_REPO}/test/integration/observation")
set(controls "${NTVDM_REPO}/test/integration/wow-controls")
control_unit(storage "${NTVDM_REPO}/test/compat/wow/edit_storage_fixture.c" "")
control_unit(reconcile "${NTVDM_REPO}/test/compat/wow/edit_reconcile_fixture.c" "")
control_link(wow_edit_storage_fixture.exe "comctl32.lib ntdll.lib" storage reconcile)
control_unit(edit "${controls}/wow_edit_call_fixture.c" "")
control_link(wow_edit_call_fixture.exe "comctl32.lib ntdll.lib" edit)
control_unit(button "${observation}/wow_button_focus_service_probe.c" "")
control_link(wow_button_focus_service_probe.exe "" button)
control_unit(style_notification_probe "${NTVDM_REPO}/test/integration/observation/wow_style_notification_probe.c" "")
control_unit(cpd_class_probe "${NTVDM_REPO}/test/integration/observation/wow_cpd_class_normalization_probe.c" "")
control_unit(class_address_probe "${NTVDM_REPO}/test/integration/observation/wow_class_address_owner_probe.c" "")
control_link(wow_style_notification_probe.exe "" style_notification_probe)
add_custom_target(style-notification-research DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_style_notification_probe.exe")
control_link(wow_cpd_class_normalization_probe.exe "" cpd_class_probe)
add_custom_target(cpd-normalization-research DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_cpd_class_normalization_probe.exe")
control_link(wow_class_address_owner_probe.exe "" class_address_probe)
add_custom_target(class-address-research DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_class_address_owner_probe.exe")
control_unit(dde "${NTVDM_REPO}/test/non-mvdm/windows/core/ntuser/client/wow_original_dde_free_fixture.c" "")
control_link(wow_original_dde_free_fixture.exe "" dde)
control_unit(dispatch "${controls}/wow_native_boundary_fixture.c" "/DCASE=wow_dialog_dispatch_fixture /DMOCK_DIALOG")
control_link(wow_dialog_dispatch_fixture.exe "comctl32.lib" dispatch)
control_unit(paint "${controls}/wow_native_boundary_fixture.c" "/DCASE=wow_paint_fixture /DMOCK_DIALOG")
control_link(wow_paint_fixture.exe "comctl32.lib" paint)
set(native_cases
    wow_default_messages_fixture
    wow_user_capture_fixture
    wow_dialog_getset_fixture
    wow_dialog_creation_entry_fixture
    wow_dialog_keyboard_entry_fixture
    wow_native_controls_fixture
    wow_control_string_fixture
    wow_text_measure_failure_fixture
    wow_mnemonic_drawing_fixture
    wow_control_draw_state_fixture
    wow_def_window_bits_fixture
    wow_dialog_native_owner_probe
    wow_control_fnid_fixture
    wow_native_resolution_fixture)
foreach(case IN LISTS native_cases)
  control_unit(${case} "${controls}/wow_native_boundary_fixture.c" "/DCASE=${case}")
  control_link(${case}.exe "comctl32.lib" ${case})
endforeach()
add_custom_target(original-control-bodies DEPENDS native-control-boundary)
add_custom_target(original-default-messages-unit DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_default_messages_fixture.exe")
add_custom_target(original-user-capture-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_user_capture_fixture.exe")
add_custom_target(original-getset-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_dialog_getset_fixture.exe")
add_custom_target(edit-storage-unit DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_edit_storage_fixture.exe")
add_custom_target(dialog-creation-entry-unit DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_dialog_creation_entry_fixture.exe")
add_custom_target(dialog-keyboard-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_dialog_keyboard_entry_fixture.exe")
add_custom_target(native-control-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_native_controls_fixture.exe")
add_custom_target(native-resolution-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_native_resolution_fixture.exe")
add_custom_target(original-string-boundaries DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_control_string_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_text_measure_failure_fixture.exe")
add_custom_target(original-mnemonic-drawing-boundaries DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_mnemonic_drawing_fixture.exe")
add_custom_target(original-state-drawing-boundaries DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_control_draw_state_fixture.exe")
add_custom_target(button-focus-research DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_button_focus_service_probe.exe")
add_custom_target(call-boundaries DEPENDS edit-storage-unit "${CMAKE_BINARY_DIR}/bin/wow_default_messages_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_edit_call_fixture.exe")
add_custom_target(wow-def-window-bits-unit DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_def_window_bits_fixture.exe")
add_custom_target(original-default-bits-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_def_window_bits_fixture.exe")
add_custom_target(original-dde-data-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_original_dde_free_fixture.exe")
add_custom_target(dialog-native-owner-research DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_dialog_native_owner_probe.exe")
add_custom_target(control-fnid-boundary DEPENDS "${CMAKE_BINARY_DIR}/bin/wow_control_fnid_fixture.exe")
add_custom_target(wow-controls DEPENDS edit-storage-unit "${CMAKE_BINARY_DIR}/bin/wow_default_messages_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_user_capture_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_dialog_getset_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_edit_call_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_dialog_creation_entry_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_dialog_keyboard_entry_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_native_controls_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_control_string_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_text_measure_failure_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_mnemonic_drawing_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_control_draw_state_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_button_focus_service_probe.exe" "${CMAKE_BINARY_DIR}/bin/wow_def_window_bits_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_original_dde_free_fixture.exe" "${CMAKE_BINARY_DIR}/bin/wow_dialog_native_owner_probe.exe" "${CMAKE_BINARY_DIR}/bin/wow_control_fnid_fixture.exe")
