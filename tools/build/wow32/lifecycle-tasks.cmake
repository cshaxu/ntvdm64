include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
set(task_compat "${NTVDM_REPO}/src/compat")
ntvdm_source_projection(wow_runtime_entries.inc "${task_compat}/wow/handlers.c"
  "#include <windows.h>" "static void WINAPI compat_wow_give(" "" TRUE)
add_library(lifecycle-host-task_objects OBJECT EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/integration/wow-class/native_task_runtime.c"
  "${task_compat}/worker/host_context.c"
  "${task_compat}/wow/user_session.c"
  "${task_compat}/wow/callout.c"
  "${task_compat}/wow/wow_user_failure.c")
target_include_directories(lifecycle-host-task_objects PRIVATE
  "${CMAKE_BINARY_DIR}" "${NTVDM_REPO}/src" "${task_compat}/include"
  "${task_compat}/xp-abi" "${task_compat}/wow" "${task_compat}/wow")
target_compile_options(lifecycle-host-task_objects PRIVATE /std:c11 /Gy /W3 /O2)
unit_program(lifecycle-host-task void user32.lib kernel32.lib)
target_link_options(lifecycle-host-task PRIVATE /OPT:REF)
add_custom_target(wow-lifecycle-task-order DEPENDS lifecycle-host-task)
