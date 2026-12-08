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

add_executable(mvdm-vm-wake-test mvdm_vm_wake_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_wake.c")
target_include_directories(mvdm-vm-wake-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-wake-test PRIVATE /W4 /WX)
add_test(NAME mvdm-vm-wake COMMAND mvdm-vm-wake-test)

add_executable(compat-debug-registers-test debug_registers_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_keyboard_reset.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_descriptor_fields.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_effective_address.c")
target_include_directories(compat-debug-registers-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-debug-registers-test PRIVATE /W4 /WX)
target_compile_features(compat-debug-registers-test PRIVATE c_std_11)
add_test(NAME compat-debug-registers COMMAND compat-debug-registers-test)

add_executable(softpc-text-video-binding-test softpc_text_video_binding_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_text_video.c")
target_include_directories(softpc-text-video-binding-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(softpc-text-video-binding-test PRIVATE /W4 /WX)
add_test(NAME softpc-text-video-binding COMMAND softpc-text-video-binding-test)

add_executable(relative-mouse-bridge-test softpc_relative_mouse_bridge_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/host_context.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_mouse_context.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_mouse_bridge.c"
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_softpc_mouse_input.c")
target_include_directories(relative-mouse-bridge-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(relative-mouse-bridge-test PRIVATE /W4 /WX /UNDEBUG)
add_test(NAME compat-relative-mouse-bridge COMMAND relative-mouse-bridge-test)
