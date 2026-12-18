add_executable(mvdm-vm-text-test vm_text_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_text.c"
  "${CMAKE_SOURCE_DIR}/src/compat/native_console_text_frame.c"
  "${CMAKE_SOURCE_DIR}/src/compat/console_video_buffer.c")
target_include_directories(mvdm-vm-text-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-text-test PRIVATE /W4 /WX)
target_compile_features(mvdm-vm-text-test PRIVATE c_std_11)
add_test(NAME mvdm-vm-text COMMAND mvdm-vm-text-test)

add_executable(compat-native-console-text-frame-test native_console_text_frame_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/native_console_text_frame.c")
target_include_directories(compat-native-console-text-frame-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-native-console-text-frame-test PRIVATE /W4 /WX)
target_compile_features(compat-native-console-text-frame-test PRIVATE c_std_11)
add_test(NAME compat-native-console-text-frame COMMAND compat-native-console-text-frame-test)

add_executable(compat-console-video-buffer-test console_video_buffer_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/console_video_buffer.c")
target_include_directories(compat-console-video-buffer-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-console-video-buffer-test PRIVATE /W4 /WX)
add_test(NAME compat-console-video-buffer COMMAND compat-console-video-buffer-test)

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

add_executable(mvdm-vm-notification-test mvdm_vm_notification_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_vm_notification.c")
target_include_directories(mvdm-vm-notification-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-notification-test PRIVATE /W4 /WX)
target_compile_features(mvdm-vm-notification-test PRIVATE c_std_11)
add_test(NAME mvdm-vm-notification COMMAND mvdm-vm-notification-test)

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

add_library(compat-guest-file-test-inputs STATIC
  "${CMAKE_SOURCE_DIR}/src/compat/guest_drives.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_files.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_fs.c")
target_include_directories(compat-guest-file-test-inputs PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-guest-file-test-inputs PRIVATE /W4 /WX)
target_link_libraries(compat-guest-file-test-inputs PUBLIC ntdll)
add_custom_target(compat-guest-search-tests)
foreach(profile IN ITEMS core binding)
  set(target "compat-guest-search-${profile}")
  add_executable(${target} "guest_search_${profile}_test.c")
  target_compile_options(${target} PRIVATE /W4 /WX)
  target_link_libraries(${target} PRIVATE compat-guest-file-test-inputs)
  add_dependencies(compat-guest-search-tests ${target})
  add_test(NAME ${target} COMMAND "${CMAKE_COMMAND}" "-DTEST_IMAGE=$<TARGET_FILE:${target}>"
    "-DTEST_HOST_WITNESS=ON" -P "${CMAKE_CURRENT_SOURCE_DIR}/run-owned-file-test.cmake")
  set_tests_properties(${target} PROPERTIES TIMEOUT 45)
endforeach()

add_executable(compat-guest-path-concurrency guest_path_concurrency_test.c)
target_compile_options(compat-guest-path-concurrency PRIVATE /W4 /WX)
target_link_libraries(compat-guest-path-concurrency PRIVATE compat-guest-file-test-inputs)
add_test(NAME compat-guest-path-concurrency COMMAND "${CMAKE_COMMAND}"
  "-DTEST_IMAGE=$<TARGET_FILE:compat-guest-path-concurrency>"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/run-owned-file-test.cmake")
set_tests_properties(compat-guest-path-concurrency PROPERTIES TIMEOUT 45)

add_executable(compat-guest-path-contracts guest_path_contracts_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/guest_oem.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_nt_path.c"
  "${CMAKE_SOURCE_DIR}/src/compat/base_classifier_path.c")
target_compile_options(compat-guest-path-contracts PRIVATE /W4 /WX)
target_link_libraries(compat-guest-path-contracts PRIVATE compat-guest-file-test-inputs)
foreach(profile IN ITEMS paths temp files provider)
  add_test(NAME "compat-guest-contract-${profile}" COMMAND "${CMAKE_COMMAND}"
    "-DTEST_IMAGE=$<TARGET_FILE:compat-guest-path-contracts>" "-DTEST_PROFILE=${profile}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/run-owned-file-test.cmake")
  set_tests_properties("compat-guest-contract-${profile}" PROPERTIES TIMEOUT 45)
endforeach()

include(command-path-tests.cmake)
