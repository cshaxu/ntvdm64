# Product-owned registration; imported source and fixtures remain byte-exact.
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(LIB "${ROOT}/src/lib-nxvm/lib")
add_library(nxvm-test-providers STATIC
  "${ROOT}/src/lib-nxvm/lib/base/input.c"
  "${ROOT}/src/lib-nxvm/lib/base/sync.c"
  "${ROOT}/src/lib-nxvm/lib/base/text.c"
  "${ROOT}/src/lib-nxvm/lib/base/win32/input.c"
  "${ROOT}/src/lib-nxvm/lib/base/win32/sync.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-base/component.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-base/frame_exchange.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-base/hotkey.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-base/input.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-base/mailbox.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/geometry.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/motion.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/render.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/win32/component.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/win32/geometry.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/win32/input.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/win32/mouse.c"
  "${ROOT}/src/lib-nxvm/lib/kvm-window/window.c"
  "${LIB}/base/clock.c"
  "${LIB}/base/win32/clock.c"
  "${LIB}/base/process.c"
  "${LIB}/base/win32/process.c"
)
target_include_directories(nxvm-test-providers PUBLIC "${ROOT}/src/lib-nxvm")
target_compile_features(nxvm-test-providers PUBLIC c_std_11)
target_link_libraries(nxvm-test-providers PUBLIC user32 gdi32)
set(nxvm_tests)
foreach(fixture IN ITEMS
    base/base_text
    base/clock
    base/process_directory
    base/win32/clock_failure
    base/win32/keyboard_decode
    base/win32/keyboard_layout
    base/win32/keyboard_right_control
    base/win32/sync
    kvm-base/frame_exchange
    kvm-base/hotkey_policy
    kvm-base/input_delivery
    kvm-base/kvm_component_contract
    kvm-base/kvm_frame_lock
    kvm-base/kvm_keyboard_lifetime
    kvm-base/kvm_mailbox_selection
    kvm-base/text_cursor
    kvm-window/geometry
    kvm-window/kvm_frame_copy
    kvm-window/kvm_frame_damage_mouse
    kvm-window/kvm_leaf_control_capacity
    kvm-window/win32/kvm_input_admission
    kvm-window/win32/kvm_window_capture_contract
    kvm-window/win32/modifier_state
    kvm-window/win32/window_keyboard_lifetime
    kvm-window/window_failure_output
    types/types_contract)
  string(REPLACE "/" "-" name "nxvm-${fixture}")
  add_executable(${name} "lib/${fixture}_smoke.c")
  target_link_libraries(${name} PRIVATE nxvm-test-providers)
  target_compile_options(${name} PRIVATE /UNDEBUG)
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES TIMEOUT 30)
  if(fixture STREQUAL "kvm-window/win32/kvm_window_capture_contract")
    set(fault 1)
    foreach(boundary IN ITEMS startup-stop startup-join shutdown-stop shutdown-join)
      add_test(NAME "${name}-${boundary}" COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:${name}>" "-DFAULT=${fault}"
        -P "${CMAKE_CURRENT_LIST_DIR}/lib/fixtures/lifetime.cmake")
      set_tests_properties("${name}-${boundary}" PROPERTIES TIMEOUT 30)
      math(EXPR fault "${fault} + 1")
    endforeach()
  endif()
  list(APPEND nxvm_tests ${name})
endforeach()
add_custom_target(shared-nxvm-tests DEPENDS ${nxvm_tests})

# Actual native window tests: isolated, serialized, and separately labelled.
foreach(case kvm_window_modal kvm_window_retirement)
  set(name "nxvm-integration-${case}")
  add_executable(${name} "${ROOT}/test/integration/lib-nxvm/integration/${case}_smoke.c")
  target_link_libraries(${name} PRIVATE nxvm-test-providers)
  target_compile_options(${name} PRIVATE /UNDEBUG)
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE LABELS "integration;desktop")
  list(APPEND nxvm_integration_tests ${name})
endforeach()
add_custom_target(shared-nxvm-integration DEPENDS ${nxvm_integration_tests})
