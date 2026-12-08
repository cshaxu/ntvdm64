add_executable(ntvdm-vm-executor-test
  mvdm_vm_executor_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_binding.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_notification.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_bridge.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_wake.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_continuation.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_guest_io.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_application.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_input_bop.c"
  mvdm_vm_io_test.c
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/mvdm_vm_executor.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_text.c"
  "${CMAKE_SOURCE_DIR}/src/compat/console_video_buffer.c")
target_include_directories(ntvdm-vm-executor-test PRIVATE
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/include")
target_compile_options(ntvdm-vm-executor-test PRIVATE /W4 /WX)
target_compile_features(ntvdm-vm-executor-test PRIVATE c_std_11)
add_test(NAME ntvdm-vm-executor COMMAND ntvdm-vm-executor-test)
set_tests_properties(ntvdm-vm-executor PROPERTIES TIMEOUT 45)

add_executable(mvdm-vm-execute-test mvdm_vm_execute_test.c
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/mvdm_vm_execute.c")
target_include_directories(mvdm-vm-execute-test PRIVATE
  "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/include")
target_compile_options(mvdm-vm-execute-test PRIVATE /W4 /WX)
add_test(NAME mvdm-vm-execute COMMAND mvdm-vm-execute-test)
set_tests_properties(mvdm-vm-execute PROPERTIES TIMEOUT 30)

add_executable(guest-fs-instances-test guest_fs_instances_test.c
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/guest_fs_instances.c")
target_include_directories(guest-fs-instances-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(guest-fs-instances-test PRIVATE /W4 /WX)
add_test(NAME ntvdm-guest-fs-instances COMMAND guest-fs-instances-test)
set_tests_properties(ntvdm-guest-fs-instances PROPERTIES TIMEOUT 15)
