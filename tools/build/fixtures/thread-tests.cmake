ntvdm_source_projection(standalone-cleanup.inc
  "${NTVDM_REPO}/src/ntvdm-exe/softpc/mvdm_standalone_worker.c"
  "static int ntvdm_exe_mvdm_standalone_worker_cleanup(" "static DWORD ntvdm_exe_mvdm_standalone_worker_begin(" "" TRUE)
fixture(standalone-cleanup LINK ${resource_session}
  test/ntvdm-exe/softpc/standalone_cleanup_test.c)
target_include_directories(standalone-cleanup_objects PRIVATE "${CMAKE_BINARY_DIR}")

ntvdm_source_projection(softpc_thread_exit.inc
  "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_thred.c"
  "VOID\nWINAPI\nhost_ExitThread(" "" "" FALSE)
fixture(nt-thread-alert-fixture LINK test/integration/observation/nt_thread_alert_compat_fixture.c)
target_include_directories(nt-thread-alert-fixture_objects PRIVATE
  "${NTVDM_REPO}/src/compat/include" "${NTVDM_REPO}/src/compat/xp-abi")
set_property(TARGET nt-thread-alert-fixture_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib)
fixture(softpc-event-thread-shutdown-fixture LINK src/compat/worker/event_thread.c
  test/compat/worker/softpc_event_thread_shutdown_fixture.c)
set_property(TARGET softpc-event-thread-shutdown-fixture_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib)
fixture(thread-start-arguments CL src/compat/runtime/guest_threads.c @memory_context
  src/lib-win32/thread/thread.c test/compat/runtime/thread_start_test.c)
set_property(TARGET thread-start-arguments_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib)
set(thread-start-session-fixture_link_byproducts
  "${CMAKE_BINARY_DIR}/thread-start-session-fixture.lib"
  "${CMAKE_BINARY_DIR}/thread-start-session-fixture.exp")
fixture(thread-start-session-fixture LINK ${resource_session}
  src/compat/runtime/guest_threads.c src/lib-win32/thread/thread.c
  test/integration/thread_start_session_fixture.c)
target_compile_options(thread-start-session-fixture_objects PRIVATE /O2)
target_include_directories(thread-start-session-fixture_objects PRIVATE
  "${CMAKE_BINARY_DIR}" "${NTVDM_REPO}/src/compat/include")
set_property(TARGET thread-start-session-fixture_objects PROPERTY FIXTURE_LIBRARIES
  "ntdll.lib;/export:session_thread_current;/export:compat_runtime_create_thread_named;/implib:thread-start-session-fixture.lib")
fixture(vdmredir-dll-entry CL src/vdmredir-dll/mvdm_redirector_dll_entry.c
  test/vdmredir-dll/dll_entry_test.c)
add_library(thread_module_objects OBJECT
  "${NTVDM_REPO}/src/vdmredir-dll/mvdm_redirector_dll_entry.c"
  "${NTVDM_REPO}/test/integration/thread_start_module_fixture.c")
set_target_properties(thread_module_objects PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_include_directories(thread_module_objects PRIVATE "${NTVDM_REPO}/src")
target_compile_options(thread_module_objects PRIVATE /nologo /TC /O2 /W4)
if(NTVDM_ARCH STREQUAL "x86")
  set(thread_entry mvdm_vdmredir_dll_entry@12)
else()
  set(thread_entry mvdm_vdmredir_dll_entry)
endif()
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/thread-module.dll"
  COMMAND "${CMAKE_LINKER}" /nologo /dll "/entry:${thread_entry}"
    /export:thread_module_run /out:thread-module.dll
    $<TARGET_OBJECTS:thread_module_objects> thread-start-session-fixture.lib
    kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib
  DEPENDS thread_module_objects $<TARGET_OBJECTS:thread_module_objects>
    "${CMAKE_BINARY_DIR}/thread-start-session-fixture.exe"
  BYPRODUCTS "${CMAKE_BINARY_DIR}/thread-module.lib" "${CMAKE_BINARY_DIR}/thread-module.exp"
  COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(thread-lifecycle DEPENDS nt-thread-alert-fixture
  softpc-event-thread-shutdown-fixture thread-start-session-fixture thread-start-arguments
  "${CMAKE_BINARY_DIR}/thread-module.dll")

fixture(physical-mapping-lifetime CL src/compat/worker/host_context.c
  src/compat/guest-memory/arena.c test/compat/guest-memory/physical_mapping_lifetime_test.c)
target_compile_definitions(physical-mapping-lifetime_objects PRIVATE
  calloc=compat_guest_memory_test_mapping_test_calloc free=compat_guest_memory_test_mapping_test_free)

fixture(physical-mapping-contract CL @memory_context
  src/compat/guest-memory/arena.c test/compat/guest-memory/physical_mapping_test.c)
add_custom_target(physical-mapping-units DEPENDS physical-mapping-contract physical-mapping-lifetime)
