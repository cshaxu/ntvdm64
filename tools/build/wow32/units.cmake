# Only the XP manifest and these providers constitute the production DLL.
wow_unit(obj_callpr32_obj "${original}/i386/callpr32.asm" "/DDBG=0")
target_include_directories(obj_callpr32_obj PRIVATE "${wow_sdk_um}")
set_property(SOURCE "${original}/i386/callpr32.asm" APPEND PROPERTY OBJECT_DEPENDS "${wow_callconv}")
wow_unit(obj_wow32-dll_wow_task_termination_obj "${NTVDM_REPO}/src/wow32-dll/source/wow_task_termination.c"
  "${wow_cflags} /D_USER32_ /FI \"${compat}/include/wow_gdi_lifetime.h\"")
list(PREPEND objects "$<TARGET_OBJECTS:obj_callpr32_obj>" "$<TARGET_OBJECTS:obj_wow32-dll_wow_task_termination_obj>")

foreach(alias IN ITEMS parent system)
  set(name "wow32-${alias}-import-abi-aliases")
  wow_unit(obj_${name}_obj "${CMAKE_BINARY_DIR}/${name}.c" "${adapter_cflags}")
  list(APPEND objects "$<TARGET_OBJECTS:obj_${name}_obj>")
endforeach()
foreach(source IN ITEMS wow_registry_binding wow_user_thunk_scope
    private/wow32/callback private/wow32/callout private/wow32/commdlg private/wow32/dispatch
    private/wow32/entries private/wow32/wow_window wow_clipboard_epoch wow_ole_descriptor
    wow_shell_callback private/wow_clipboard_window private/wow_start_glass
    wow32/bridge wow32/handlers wow_user_failure)
  get_filename_component(stem "${source}" NAME)
  set(flags "${wow_base} /I \"${private}\" /I \"${NTVDM_REPO}/src\" /I \"${compat}/include\" /I \"${wow_private}\"")
  wow_unit(obj_compat_${stem}_obj "${compat}/${source}.c" "${flags}")
  list(APPEND objects "$<TARGET_OBJECTS:obj_compat_${stem}_obj>")
endforeach()
wow_unit(obj_wow32_res "${original}/wow32.rc" "/DPROD")
list(APPEND objects "$<TARGET_OBJECTS:obj_wow32_res>")

set(wow_thunk_macro_boundary "${NTVDM_REPO}/test/mvdm-host/wow32/wow_thunk_macro_boundary.c")
wow_unit(obj_tests_wow-boundary-adapter_obj "${wow_thunk_macro_boundary}" "${adapter_cflags}")
get_target_property(owner_flags original_wuwind COMPILE_FLAGS)
wow_unit(obj_tests_wow-boundary-thunk_obj "${wow_thunk_macro_boundary}" "${owner_flags}")
