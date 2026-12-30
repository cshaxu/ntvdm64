get_target_property(public_memory_flags original_wcall16 COMPILE_FLAGS)
foreach(flag IN ITEMS /TC /MT /O2 /Gz)
  string(FIND "${public_memory_flags}" "${flag}" found)
  if(found LESS 0)
    message(FATAL_ERROR "Public memory ABI production profile lacks ${flag}")
  endif()
endforeach()
wow_unit(wow_public_memory_abi_fixture "${NTVDM_REPO}/test/mvdm-host/wow32/wow_public_memory_abi_fixture.c" "${public_memory_flags}")
set_property(TARGET wow_public_memory_abi_fixture PROPERTY EXCLUDE_FROM_ALL TRUE)
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/public-memory-abi-object.txt" CONTENT "$<TARGET_OBJECTS:wow_public_memory_abi_fixture>\n")
add_custom_target(wow-public-memory-abi DEPENDS wow_public_memory_abi_fixture)

add_library(wow_registry_shutdown_fixture OBJECT "${NTVDM_REPO}/test/compat/wow/registry_shutdown_fixture.c")
set_property(TARGET wow_registry_shutdown_fixture PROPERTY EXCLUDE_FROM_ALL TRUE)
target_compile_options(wow_registry_shutdown_fixture PRIVATE /nologo /W4)
target_include_directories(wow_registry_shutdown_fixture PRIVATE "${NTVDM_REPO}/src")
set(output "${CMAKE_BINARY_DIR}/registry-shutdown.exe")
add_custom_command(OUTPUT "${output}"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /MT "/Fe${output}"
    $<TARGET_OBJECTS:wow_registry_shutdown_fixture> $<TARGET_OBJECTS:obj_compat_wow_registry_binding_obj>
    /link ${NTVDM_X86_HOST_MANIFEST} kernel32.lib "/MAP:${output}.map"
  DEPENDS wow_registry_shutdown_fixture obj_compat_wow_registry_binding_obj
    $<TARGET_OBJECTS:wow_registry_shutdown_fixture> $<TARGET_OBJECTS:obj_compat_wow_registry_binding_obj>
  COMMAND_EXPAND_LISTS VERBATIM)
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/registry-shutdown-provider.txt" CONTENT "$<TARGET_OBJECTS:obj_compat_wow_registry_binding_obj>\n")
add_custom_target(wow-registry-shutdown DEPENDS "${output}")
unit_module(registry-shutdown void "wow_registry_shutdown_fixture;obj_compat_wow_registry_binding_obj"
  "$<TARGET_OBJECTS:wow_registry_shutdown_fixture>;$<TARGET_OBJECTS:obj_compat_wow_registry_binding_obj>" kernel32.lib)
add_library(wow-registry-lease_objects OBJECT EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/compat/wow/registry_lease_fixture.c")
target_compile_options(wow-registry-lease_objects PRIVATE /W4 /O2)
target_include_directories(wow-registry-lease_objects PRIVATE "${NTVDM_REPO}/src")
unit_program(wow-registry-lease main kernel32.lib)

# Independent ticket completion contract; reuse the actual selected product object.
wow_unit(wow_task_close_wait "${NTVDM_REPO}/test/wow32-dll/task_close_wait.asm" "")
set_property(TARGET wow_task_close_wait PROPERTY EXCLUDE_FROM_ALL TRUE)
add_library(wow_task_close_fixture OBJECT "${NTVDM_REPO}/test/wow32-dll/wow_task_close_result_fixture.c")
set_property(TARGET wow_task_close_fixture PROPERTY EXCLUDE_FROM_ALL TRUE)
target_compile_options(wow_task_close_fixture PRIVATE /nologo /W4)
target_include_directories(wow_task_close_fixture PRIVATE "${NTVDM_REPO}/src")
set(output "${CMAKE_BINARY_DIR}/task-close-result.exe")
add_custom_command(OUTPUT "${output}"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /MT "/Fe${output}"
    $<TARGET_OBJECTS:wow_task_close_wait> $<TARGET_OBJECTS:wow_task_close_fixture> $<TARGET_OBJECTS:obj_wow32-dll_wow_task_termination_obj>
    /link ${NTVDM_X86_HOST_MANIFEST} kernel32.lib "/MAP:${output}.map"
  DEPENDS wow_task_close_wait wow_task_close_fixture obj_wow32-dll_wow_task_termination_obj
    $<TARGET_OBJECTS:wow_task_close_wait> $<TARGET_OBJECTS:wow_task_close_fixture> $<TARGET_OBJECTS:obj_wow32-dll_wow_task_termination_obj>
  COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(wow-task-close-result DEPENDS "${output}")

# Failure controls are applied only to a separate current-source fixture object.
get_target_property(task_close_flags obj_wow32-dll_wow_task_termination_obj COMPILE_FLAGS)
file(READ "${NTVDM_REPO}/src/wow32-dll/wow_task_termination.c" task_close_source)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${NTVDM_REPO}/src/wow32-dll/wow_task_termination.c")
set(task_close_api [=[
PVOID WINAPI wow32_dll_test_task_alloc(HANDLE,DWORD,SIZE_T);
BOOL WINAPI wow32_dll_test_task_free(HANDLE,DWORD,PVOID);
PTP_WAIT WINAPI wow32_dll_test_task_wait(PTP_WAIT_CALLBACK,PVOID,PTP_CALLBACK_ENVIRON);
VOID WINAPI wow32_dll_test_task_close_wait(PTP_WAIT);
HANDLE WINAPI wow32_dll_test_task_thread(LPSECURITY_ATTRIBUTES,SIZE_T,LPTHREAD_START_ROUTINE,PVOID,DWORD,LPDWORD);
BOOL WINAPI wow32_dll_test_task_close_thread(HANDLE);
BOOL WINAPI wow32_dll_test_task_exit(HANDLE,LPDWORD);
VOID WINAPI wow32_dll_test_task_arm(PTP_WAIT,HANDLE,PFILETIME);
#define HeapAlloc wow32_dll_test_task_alloc
#define HeapFree wow32_dll_test_task_free
#define CreateThreadpoolWait wow32_dll_test_task_wait
#define CloseThreadpoolWait wow32_dll_test_task_close_wait
#define CreateThread wow32_dll_test_task_thread
#define CloseHandle wow32_dll_test_task_close_thread
#define GetExitCodeThread wow32_dll_test_task_exit
#define SetThreadpoolWait wow32_dll_test_task_arm
]=])
string(REPLACE "static volatile LONG wow32_dll_wow_task_termination_busy" "${task_close_api}\nstatic volatile LONG wow32_dll_wow_task_termination_busy" task_close_source "${task_close_source}")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/task-close-controlled.c" CONTENT "${task_close_source}" @ONLY)
wow_unit(wow_task_close_controlled "${CMAKE_BINARY_DIR}/task-close-controlled.c" "${task_close_flags}")
set_property(TARGET wow_task_close_controlled PROPERTY EXCLUDE_FROM_ALL TRUE)
set(controlled_output "${CMAKE_BINARY_DIR}/task-close-result-failures.exe")
add_custom_command(OUTPUT "${controlled_output}"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /MT "/Fe${controlled_output}"
    $<TARGET_OBJECTS:wow_task_close_fixture> $<TARGET_OBJECTS:wow_task_close_controlled>
    /link ${NTVDM_X86_HOST_MANIFEST} kernel32.lib
  DEPENDS wow_task_close_fixture wow_task_close_controlled
    $<TARGET_OBJECTS:wow_task_close_fixture> $<TARGET_OBJECTS:wow_task_close_controlled>
  COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(wow-task-close-failures DEPENDS "${controlled_output}")
add_dependencies(wow-task-close-result wow-task-close-failures)
