# Exercise the same x86 Base archive used by the console fixtures.
add_executable(softpc-sync-test EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/support/shared-kvm/sync-test.c")
set_target_properties(softpc-sync-test PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreaded)
target_compile_options(softpc-sync-test PRIVATE /W4 /WX /std:c11 /UNDEBUG)
target_link_libraries(softpc-sync-test PRIVATE lib-base)
set_property(GLOBAL APPEND PROPERTY worker_cpu_images "softpc-sync-test.exe=0")
