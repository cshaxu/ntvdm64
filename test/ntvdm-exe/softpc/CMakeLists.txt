include_directories("${CMAKE_SOURCE_DIR}/src/compat/xp-abi" "${CMAKE_SOURCE_DIR}/src/compat/include")
add_executable(ntvdm-vm-executor-test mvdm_vm_executor_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/vm/vm_input.c"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/mvdm_vm_executor.c")
target_include_directories(ntvdm-vm-executor-test PRIVATE "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc")
target_link_libraries(ntvdm-vm-executor-test PRIVATE compat-vm-fixture compat-host-context-input)
add_test(NAME ntvdm-exe.softpc.vm_executor COMMAND ntvdm-vm-executor-test)
set_tests_properties(ntvdm-exe.softpc.vm_executor PROPERTIES TIMEOUT 45)

add_executable(mvdm-vm-execute-test mvdm_vm_execute_test.c
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/mvdm_vm_execute.c")
target_include_directories(mvdm-vm-execute-test PRIVATE
  "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc")
target_compile_options(mvdm-vm-execute-test PRIVATE /W4 /WX)
add_test(NAME ntvdm-exe.softpc.vm_execute COMMAND mvdm-vm-execute-test)
set_tests_properties(ntvdm-exe.softpc.vm_execute PROPERTIES TIMEOUT 30)

add_executable(guest-fs-instances-test guest_fs_instances_test.c
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/guest_fs_instances.c")
target_include_directories(guest-fs-instances-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(guest-fs-instances-test PRIVATE /W4 /WX)
add_test(NAME ntvdm-exe.softpc.guest_fs_instances COMMAND guest-fs-instances-test)
set_tests_properties(ntvdm-exe.softpc.guest_fs_instances PROPERTIES TIMEOUT 15)
