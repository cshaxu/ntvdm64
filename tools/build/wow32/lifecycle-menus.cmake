include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
wow_unit(lifecycle_menu_tree "${NTVDM_REPO}/test/integration/wow-class/wow_lifecycle_menu_test.c" "${lifecycle_flags}")
set_property(TARGET lifecycle_menu_tree PROPERTY EXCLUDE_FROM_ALL TRUE)
ntvdm_source_projection("menu-macros.inc" "${NTVDM_REPO}/src/mvdm-host/wow32/wres16.c"
  "#define VALIDPUT" "MODNAME(" "" FALSE)
ntvdm_source_projection("menu-converter.inc" "${NTVDM_REPO}/src/mvdm-host/wow32/wres16.c"
  "DWORD ConvertMenu16(" "DWORD ConvertDialog16(" "" FALSE)
ntvdm_function_body(menu_load "${NTVDM_REPO}/src/mvdm-host/wow32/wumenu.c" WU32LoadMenu)
ntvdm_function_body(menu_indirect "${NTVDM_REPO}/src/mvdm-host/wow32/wumenu.c" WU32LoadMenuIndirect)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/original-menu-thunks.inc"
  CONTENT "${menu_load}\n${menu_indirect}\n" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/original-menu-convert.inc"
  CONTENT "#include \"menu-macros.inc\"\n#include \"menu-converter.inc\"\n" @ONLY)
get_target_property(menu_flags original_wumenu COMPILE_FLAGS)
wow_unit(lifecycle_menu_thunk "${NTVDM_REPO}/test/integration/wow-class/wow_original_menu_thunk_fixture.c"
  "${menu_flags} /DWOW_MENU_THUNK_BOUND_FIXTURE /I \"${CMAKE_BINARY_DIR}\"")
set_property(TARGET lifecycle_menu_thunk PROPERTY EXCLUDE_FROM_ALL TRUE)
wow_lifecycle_case(menu-resource wow_original_menu_resource_fixture.c "$<TARGET_OBJECTS:lifecycle_menu_thunk>")
wow_lifecycle_case(menu-cleanup wow_lifecycle_menu_cleanup.c)
wow_lifecycle_case(process-retirement wow_process_retirement_fixture.c)
ntvdm_source_projection(wow_retirement_state.inc "${task_compat}/wow/handlers.c"
  "struct compat_wow_user_task_lifecycle {" "static __declspec(thread) Task compat_wow_self;" "" TRUE)
ntvdm_source_projection(wow_retirement.inc "${task_compat}/wow/handlers.c"
  "static BOOL WINAPI compat_wow_unlink_task(" "static BOOL WINAPI compat_wow_dispose(" "" TRUE)
add_executable(lifecycle-retirement-lock EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/integration/wow-class/wow_retirement_lock_fixture.c"
  "${task_compat}/worker/host_context.c"
  "${task_compat}/wow/user_session.c"
  "${task_compat}/wow/wow_user_failure.c")
target_include_directories(lifecycle-retirement-lock PRIVATE
  "$<TARGET_PROPERTY:lifecycle-host-task_objects,INCLUDE_DIRECTORIES>")
target_compile_options(lifecycle-retirement-lock PRIVATE /std:c11 /Gy /W3 /O2)
target_link_options(lifecycle-retirement-lock PRIVATE /OPT:REF)
target_link_libraries(lifecycle-retirement-lock PRIVATE user32.lib kernel32.lib)
add_custom_target(wow-lifecycle-retirement-lock DEPENDS lifecycle-retirement-lock)
