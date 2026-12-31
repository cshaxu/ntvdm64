include("${CMAKE_SOURCE_DIR}/tools/build/SourceProjection.cmake")
set(bindings "${CMAKE_SOURCE_DIR}/src/compat/console")
ntvdm_source_projection(video-provider.c "${bindings}/vga.c"
  "static BOOL compat_console_result(DWORD" "compat_console_graphics *compat_console_graphics_context"
  "#include <windows.h>\n#include \"mvdm_softpc_text_video.h\"\nstatic const mvdm_text_video_provider *compat_console_provider;\n" TRUE)
include_directories("${CMAKE_SOURCE_DIR}/src/compat/xp-abi")
# One object per provider and architecture. Consumers select only their inputs.
function(compat_unit_input name source)
  add_library(compat-${name}-input OBJECT "${CMAKE_SOURCE_DIR}/src/compat/${source}.c")
  target_include_directories(compat-${name}-input PUBLIC "${CMAKE_SOURCE_DIR}/src")
  target_compile_options(compat-${name}-input PRIVATE /W4 /WX /Gy)
  target_compile_features(compat-${name}-input PRIVATE c_std_11)
endfunction()
compat_unit_input(host-context worker/host_context)
compat_unit_input(display console/display)
compat_unit_input(text vm/vm_text)
compat_unit_input(wake vm/vm_wake)
compat_unit_input(notify vm/vm_notify)

ntvdm_source_projection(fault-dialog.inc "${bindings}/console_window.c"
  "INT_PTR MvdmDosFaultDialog(" "BOOL WINAPI VDMConsoleOperation(" "" TRUE)
add_executable(compat-console-fault-dialog-test console/fault_dialog_test.c)
target_include_directories(compat-console-fault-dialog-test PRIVATE "${CMAKE_BINARY_DIR}")
add_executable(compat-wow-hard-error-test wow/hard_error_test.c "${CMAKE_SOURCE_DIR}/src/compat/wow/hard_error.c")
add_executable(compat-worker-host-context-test worker/host_context_test.c)
add_executable(compat-guest-fs-directory-test guest-fs/directory_test.c)
add_executable(compat-command-dispatch-test command/dispatch_test.c)
target_link_libraries(compat-worker-host-context-test PRIVATE compat-host-context-input)
add_executable(compat-worker-termination-test worker/termination_test.c)
add_executable(compat-worker-control-wait-test worker/control_wait_test.c)
add_executable(compat-worker-pcm-test worker/pcm_test.c "${CMAKE_SOURCE_DIR}/src/compat/worker/pcm.c")
add_executable(compat-guest-fs-package-load-test guest-fs/package_load_test.c)
add_executable(compat-runtime-rtl-status-test runtime/rtl_status_test.c)
target_link_libraries(compat-guest-fs-package-load-test PRIVATE lib-base)
foreach(profile IN ITEMS console.fault_dialog wow.hard_error worker.host_context guest-fs.directory command.dispatch worker.termination worker.control_wait worker.pcm guest-fs.package_load runtime.rtl_status)
  string(REGEX REPLACE "[._]" "-" stem "${profile}")
  set(target compat-${stem}-test)
  target_include_directories(${target} PRIVATE "${CMAKE_SOURCE_DIR}/src")
  target_compile_features(${target} PRIVATE c_std_11)
  target_compile_options(${target} PRIVATE /W4 /WX)
endforeach()
add_test(NAME compat.console.fault_dialog COMMAND compat-console-fault-dialog-test)
add_test(NAME compat.wow.hard_error COMMAND compat-wow-hard-error-test)
add_test(NAME compat.worker.host_context COMMAND compat-worker-host-context-test)
add_test(NAME compat.guest-fs.directory COMMAND compat-guest-fs-directory-test)
add_test(NAME compat.command.dispatch COMMAND compat-command-dispatch-test)
add_test(NAME compat.worker.termination COMMAND compat-worker-termination-test)
add_test(NAME compat.worker.control_wait COMMAND compat-worker-control-wait-test)
add_test(NAME compat.worker.pcm COMMAND compat-worker-pcm-test)
add_test(NAME compat.guest-fs.package_load COMMAND compat-guest-fs-package-load-test)
add_test(NAME compat.runtime.rtl_status COMMAND compat-runtime-rtl-status-test)
set_tests_properties(compat.worker.termination PROPERTIES TIMEOUT 45)

add_library(compat-vm-fixture STATIC vm/vm_fixture.c
  "${CMAKE_SOURCE_DIR}/src/compat/vm/vm_io.c"
  "${CMAKE_SOURCE_DIR}/src/compat/vm/vm_continuation.c")
target_include_directories(compat-vm-fixture PUBLIC "${CMAKE_SOURCE_DIR}/src"
  PRIVATE "${CMAKE_SOURCE_DIR}/src/compat/include")
target_compile_options(compat-vm-fixture PUBLIC /W4 /WX)
target_compile_features(compat-vm-fixture PUBLIC c_std_11)
target_link_libraries(compat-vm-fixture PRIVATE compat-text-input compat-display-input compat-wake-input compat-notify-input)
add_executable(compat-vm-provider-test vm/vm_provider_test.c vm/mvdm_vm_io_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/vm/vm_bridge.c")
target_include_directories(compat-vm-provider-test PRIVATE "${CMAKE_SOURCE_DIR}/src/compat/include")
target_link_libraries(compat-vm-provider-test PRIVATE compat-vm-fixture)
add_test(NAME compat.vm.provider COMMAND compat-vm-provider-test)
set_tests_properties(compat.vm.provider PROPERTIES TIMEOUT 45)

add_executable(compat-vm-text-test vm/vm_text_test.c)
target_link_libraries(compat-vm-text-test PRIVATE compat-text-input compat-display-input)
target_compile_options(compat-vm-text-test PRIVATE /W4 /WX)
target_compile_features(compat-vm-text-test PRIVATE c_std_11)
add_test(NAME "compat.vm.text" COMMAND compat-vm-text-test)

add_executable(compat-console-video-buffer-test console/video_buffer_test.c)
target_link_libraries(compat-console-video-buffer-test PRIVATE compat-display-input)
target_compile_options(compat-console-video-buffer-test PRIVATE /W4 /WX)
add_test(NAME "compat.console.video_buffer" COMMAND compat-console-video-buffer-test)

add_executable(compat-vm-ingress-test vm/ingress_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/vm/vm_ingress.c")
target_include_directories(compat-vm-ingress-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-vm-ingress-test PRIVATE /W4 /WX)
add_test(NAME "compat.vm.ingress" COMMAND compat-vm-ingress-test)

add_executable(compat-vm-wake-test vm/wake_test.c)
target_link_libraries(compat-vm-wake-test PRIVATE compat-wake-input)
target_compile_options(compat-vm-wake-test PRIVATE /W4 /WX)
add_test(NAME "compat.vm.wake" COMMAND compat-vm-wake-test)

add_executable(compat-vm-notification-test vm/notification_test.c)
target_link_libraries(compat-vm-notification-test PRIVATE compat-notify-input)
target_compile_options(compat-vm-notification-test PRIVATE /W4 /WX)
target_compile_features(compat-vm-notification-test PRIVATE c_std_11)
add_test(NAME "compat.vm.notification" COMMAND compat-vm-notification-test)

add_executable(compat-worker-debug-registers-test worker/debug_registers_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/worker/ccpu_host.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest-memory/address.c")
target_include_directories(compat-worker-debug-registers-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-worker-debug-registers-test PRIVATE /W4 /WX)
target_compile_features(compat-worker-debug-registers-test PRIVATE c_std_11)
add_test(NAME "compat.worker.debug_registers" COMMAND compat-worker-debug-registers-test)

add_executable(compat-console-text-video-binding-test console/softpc_text_video_binding_test.c
  "${CMAKE_BINARY_DIR}/video-provider.c")
target_include_directories(compat-console-text-video-binding-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
foreach(target IN ITEMS compat-console-text-video-binding-test compat-worker-debug-registers-test compat-vm-text-test)
  target_include_directories(${target} PRIVATE "${CMAKE_SOURCE_DIR}/src/compat/include")
  target_compile_options(${target} PRIVATE /Gy)
  target_link_options(${target} PRIVATE /OPT:REF)
endforeach()
target_compile_options(compat-console-text-video-binding-test PRIVATE /W4 /WX)
add_test(NAME "compat.console.text_video_binding" COMMAND compat-console-text-video-binding-test)

add_executable(compat-console-relative-mouse-bridge-test console/softpc_relative_mouse_bridge_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/worker/host_context.c"
  "${CMAKE_SOURCE_DIR}/src/compat/console/mouse_binding.c"
  "${CMAKE_SOURCE_DIR}/src/compat/console/mouse.c")
target_include_directories(compat-console-relative-mouse-bridge-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(compat-console-relative-mouse-bridge-test PRIVATE /W4 /WX /UNDEBUG)
add_test(NAME "compat.console.relative_mouse_bridge" COMMAND compat-console-relative-mouse-bridge-test)

add_library(compat-guest-fs-file-test-inputs STATIC
  "${CMAKE_SOURCE_DIR}/src/compat/guest-fs/guest_fs.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest-fs/guest_oem.c")
target_include_directories(compat-guest-fs-file-test-inputs PUBLIC "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/compat/xp-abi")
target_compile_options(compat-guest-fs-file-test-inputs PRIVATE /W4 /WX)
target_link_libraries(compat-guest-fs-file-test-inputs PUBLIC ntdll pathcch)
# The no-map command tests keep their read-only build fixtures. These
# path units bind a separate copy of guest_fs to a virtual namespace.
add_library(compat-guest-fs-memory STATIC
  "${CMAKE_SOURCE_DIR}/src/compat/guest-fs/guest_fs.c"
  "${CMAKE_SOURCE_DIR}/test/support/unit/mock_fs.c")
target_compile_options(compat-guest-fs-memory PRIVATE /W4 /WX PUBLIC
  "/FI${CMAKE_SOURCE_DIR}/test/support/unit/mock_fs.h")
target_link_libraries(compat-guest-fs-memory PUBLIC compat-guest-fs-file-test-inputs)

add_custom_target(compat-guest-fs-search-tests)
foreach(profile IN ITEMS core binding)
  set(target "compat-guest-fs-search-${profile}")
  add_executable(${target} "guest-fs/guest_search_${profile}_test.c")
  target_compile_options(${target} PRIVATE /W4 /WX)
  target_link_libraries(${target} PRIVATE compat-guest-fs-memory)
  add_dependencies(compat-guest-fs-search-tests ${target})
  add_test(NAME "compat.guest-fs.search_${profile}" COMMAND ${target}
    "<TEST_MOCK_ROOT:search-${profile}>" "<TEST_HOST_FILE>")
  set_tests_properties("compat.guest-fs.search_${profile}" PROPERTIES TIMEOUT 40)
endforeach()

add_executable(compat-guest-fs-path-concurrency guest-fs/guest_path_concurrency_test.c)
target_compile_options(compat-guest-fs-path-concurrency PRIVATE /W4 /WX)
target_link_libraries(compat-guest-fs-path-concurrency PRIVATE compat-guest-fs-memory)
add_test(NAME "compat.guest-fs.path_concurrency" COMMAND compat-guest-fs-path-concurrency
  "<TEST_MOCK_ROOT:concurrency>")
set_tests_properties("compat.guest-fs.path_concurrency" PROPERTIES TIMEOUT 40)

add_executable(compat-guest-fs-path-contracts guest-fs/guest_path_contracts_test.c)
target_compile_options(compat-guest-fs-path-contracts PRIVATE /W4 /WX)
target_link_libraries(compat-guest-fs-path-contracts PRIVATE compat-guest-fs-memory)
foreach(profile IN ITEMS paths temp files provider)
  add_test(NAME "compat.guest-fs.contract_${profile}" COMMAND compat-guest-fs-path-contracts
    "<TEST_MOCK_ROOT:contract-${profile}>" "${profile}")
  set_tests_properties("compat.guest-fs.contract_${profile}" PROPERTIES TIMEOUT 40)
endforeach()

include(command/path_tests.cmake)
add_custom_target(compat-module-tests)
