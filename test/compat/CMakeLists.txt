add_executable(mvdm-vm-text-test vm_text_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_text.c"
  "${CMAKE_SOURCE_DIR}/src/compat/native_console_text_frame.c"
  "${CMAKE_SOURCE_DIR}/src/compat/console_video_buffer.c")
target_include_directories(mvdm-vm-text-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-text-test PRIVATE /W4 /WX)
target_compile_features(mvdm-vm-text-test PRIVATE c_std_11)
add_test(NAME mvdm-vm-text COMMAND mvdm-vm-text-test)

add_executable(mvdm-vm-ingress-test mvdm_vm_ingress_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_ingress.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_command_entry.c")
target_include_directories(mvdm-vm-ingress-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-ingress-test PRIVATE /W4 /WX)
add_test(NAME mvdm-vm-ingress COMMAND mvdm-vm-ingress-test)

add_executable(compat-debug-registers-test debug_registers_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_keyboard_reset.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_descriptor_fields.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_effective_address.c")
target_include_directories(compat-debug-registers-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-debug-registers-test PRIVATE /W4 /WX)
target_compile_features(compat-debug-registers-test PRIVATE c_std_11)
add_test(NAME compat-debug-registers COMMAND compat-debug-registers-test)
