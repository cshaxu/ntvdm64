include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
set(task_compat "${NTVDM_REPO}/src/compat")
ntvdm_source_projection(wow_runtime_entries.inc "${task_compat}/wow32/handlers.c"
  "#include <windows.h>" "static void WINAPI give(" "" TRUE)
add_executable(lifecycle-host-task EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/integration/wow-class/native_task_runtime.c"
  "${task_compat}/private/host_context.c"
  "${task_compat}/private/user_session.c"
  "${task_compat}/private/wow32/callout.c"
  "${task_compat}/wow_user_failure.c")
target_include_directories(lifecycle-host-task PRIVATE
  "${CMAKE_BINARY_DIR}" "${NTVDM_REPO}/src" "${task_compat}/include"
  "${task_compat}/private" "${task_compat}/private/wow32" "${task_compat}/wow32")
target_compile_options(lifecycle-host-task PRIVATE /std:c11 /Gy /W3 /O2)
target_link_options(lifecycle-host-task PRIVATE /OPT:REF)
target_link_libraries(lifecycle-host-task PRIVATE user32.lib kernel32.lib)
foreach(kind IN ITEMS task init-rollback init-notification start-notification native-send native-reply native-nested native-seen native-identity native-foreign native-indirect task-order)
  add_custom_target(wow-lifecycle-${kind} DEPENDS lifecycle-host-task)
endforeach()

block()
  set(lifecycle_flags "${lifecycle_original_flags}")
  wow_lifecycle_case(original-hook-cleanup wow_original_hook_cleanup_fixture.c)
endblock()
