include("${CMAKE_SOURCE_DIR}/tools/build/SourceProjection.cmake")
set(bindings "${CMAKE_SOURCE_DIR}/src/compat/private")
ntvdm_source_projection(video-provider.c "${bindings}/vga.c"
  "static BOOL result(DWORD" "ntvdm_console_graphics *ntvdm_console_graphics_context"
  "#include <windows.h>\n#include \"mvdm_softpc_text_video.h\"\nstatic const mvdm_text_video_provider *provider;\n" TRUE)
ntvdm_source_projection(vm-text-pack.c "${bindings}/vm_continuation.c"
  "DWORD ntvdm_vm_text_pack(" "DWORD mvdm_vm_continuation_post_io("
  "#include \"compat/include/mvdm_vm_text.h\"\n" TRUE)
include_directories("${CMAKE_SOURCE_DIR}/src/compat/private")
add_library(compat-text-frame-input OBJECT "${CMAKE_SOURCE_DIR}/src/compat/private/native_text.c")
target_include_directories(compat-text-frame-input PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-text-frame-input PUBLIC /W4 /WX)
target_compile_features(compat-text-frame-input PUBLIC c_std_11)

add_executable(mvdm-vm-text-test vm_text_test.c
  "${CMAKE_BINARY_DIR}/vm-text-pack.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/vm_text.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/display.c")
target_link_libraries(mvdm-vm-text-test PRIVATE compat-text-frame-input)
add_test(NAME mvdm-vm-text COMMAND mvdm-vm-text-test)

add_executable(compat-native-console-text-frame-test native_console_text_frame_test.c)
target_link_libraries(compat-native-console-text-frame-test PRIVATE compat-text-frame-input)
add_test(NAME compat-native-console-text-frame COMMAND compat-native-console-text-frame-test)

add_executable(compat-console-video-buffer-test console_video_buffer_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/private/display.c")
target_include_directories(compat-console-video-buffer-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-console-video-buffer-test PRIVATE /W4 /WX)
add_test(NAME compat-console-video-buffer COMMAND compat-console-video-buffer-test)

add_executable(mvdm-vm-ingress-test mvdm_vm_ingress_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/private/vm_ingress.c")
target_include_directories(mvdm-vm-ingress-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-ingress-test PRIVATE /W4 /WX)
add_test(NAME mvdm-vm-ingress COMMAND mvdm-vm-ingress-test)

add_executable(mvdm-vm-wake-test mvdm_vm_wake_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/private/vm_wake.c")
target_include_directories(mvdm-vm-wake-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-wake-test PRIVATE /W4 /WX)
add_test(NAME mvdm-vm-wake COMMAND mvdm-vm-wake-test)

add_executable(mvdm-vm-notification-test mvdm_vm_notification_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/private/vm_notify.c")
target_include_directories(mvdm-vm-notification-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(mvdm-vm-notification-test PRIVATE /W4 /WX)
target_compile_features(mvdm-vm-notification-test PRIVATE c_std_11)
add_test(NAME mvdm-vm-notification COMMAND mvdm-vm-notification-test)

add_executable(compat-debug-registers-test debug_registers_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/private/ccpu_host.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/address.c")
target_include_directories(compat-debug-registers-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-debug-registers-test PRIVATE /W4 /WX)
target_compile_features(compat-debug-registers-test PRIVATE c_std_11)
add_test(NAME compat-debug-registers COMMAND compat-debug-registers-test)

add_executable(softpc-text-video-binding-test softpc_text_video_binding_test.c
  "${CMAKE_BINARY_DIR}/video-provider.c")
target_include_directories(softpc-text-video-binding-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
foreach(target IN ITEMS softpc-text-video-binding-test compat-debug-registers-test mvdm-vm-text-test)
  target_include_directories(${target} PRIVATE "${CMAKE_SOURCE_DIR}/src/compat/include")
  target_compile_options(${target} PRIVATE /Gy)
  target_link_options(${target} PRIVATE /OPT:REF)
endforeach()
target_compile_options(softpc-text-video-binding-test PRIVATE /W4 /WX)
add_test(NAME softpc-text-video-binding COMMAND softpc-text-video-binding-test)

add_executable(relative-mouse-bridge-test softpc_relative_mouse_bridge_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/private/host_context.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/mouse_binding.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/mouse.c")
target_include_directories(relative-mouse-bridge-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(relative-mouse-bridge-test PRIVATE /W4 /WX /UNDEBUG)
add_test(NAME compat-relative-mouse-bridge COMMAND relative-mouse-bridge-test)

add_library(compat-guest-file-test-inputs STATIC
  "${CMAKE_SOURCE_DIR}/src/compat/private/guest_fs.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/guest_oem.c")
target_include_directories(compat-guest-file-test-inputs PUBLIC "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/compat/private")
target_compile_options(compat-guest-file-test-inputs PRIVATE /W4 /WX)
target_link_libraries(compat-guest-file-test-inputs PUBLIC ntdll pathcch)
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

add_executable(compat-guest-path-contracts guest_path_contracts_test.c)
target_compile_options(compat-guest-path-contracts PRIVATE /W4 /WX)
target_link_libraries(compat-guest-path-contracts PRIVATE compat-guest-file-test-inputs)
foreach(profile IN ITEMS paths temp files provider)
  add_test(NAME "compat-guest-contract-${profile}" COMMAND "${CMAKE_COMMAND}"
    "-DTEST_IMAGE=$<TARGET_FILE:compat-guest-path-contracts>" "-DTEST_PROFILE=${profile}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/run-owned-file-test.cmake")
  set_tests_properties("compat-guest-contract-${profile}" PROPERTIES TIMEOUT 45)
endforeach()

include(command-path-tests.cmake)
