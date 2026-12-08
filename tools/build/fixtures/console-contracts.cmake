# Current console publication and controlled-input contracts.
fixture(console-resize-contract LINK src/compat/console_grid.c
  test/integration/native-console/console_resize_contract.c)
set_property(TARGET console-resize-contract_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
fixture(console-snapshot-test LINK test/support/console_snapshot_test.c)
target_compile_options(console-snapshot-test_objects PRIVATE /std:c11)

fixture(console-graphics-publication LINK src/compat/publication.c
  src/compat/console_bitmap.c src/compat/v7_pointer.c src/compat/console_graphics.c
  test/compat/console_graphics_publication_test.c)
set_property(TARGET console-graphics-publication_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX /O2)
target_include_directories(console-graphics-publication_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
set_property(TARGET console-graphics-publication_objects PROPERTY FIXTURE_LIBRARIES gdi32.lib)
if(NTVDM_ARCH STREQUAL "x86")
  set_source_files_properties("${NTVDM_REPO}/test/integration/console-input-batch/console_input_batch_test.c" PROPERTIES COMPILE_OPTIONS /std:c11)
  fixture(console-input-batch LINK test/integration/console-input-batch/console_input_batch_test.c
    test/integration/console-input-batch/console_input_batch_stubs.c src/compat/mvdm_keyboard_history.c
    src/compat/mvdm_softpc_mouse_context.c src/compat/console_transport.c
    src/compat/console_services.c src/compat/console_activation.c
    src/lib-win32/pipe/pipe_transfer.c src/lib-win32/handle/duplicate.c
    src/ntvdm-exe/win32/console_client.c src/compat/console_graphics.c
    src/compat/console_bitmap.c src/compat/v7_pointer.c src/compat/console_grid.c
    src/ntvdm-exe/session/session.c src/compat/host_context.c src/compat/guest_memory_lease.c)
  target_include_directories(console-input-batch_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
  set(worker_base "${NTVDM_REPO}/build/.ninja/msvc-x86-release/worker/worker-base.lib")
  set_property(TARGET console-input-batch_objects PROPERTY FIXTURE_LIBRARIES "${worker_base};user32.lib;gdi32.lib")
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/console-input-batch.exe" APPEND DEPENDS "${worker_base}")
endif()
if(NTVDM_ARCH STREQUAL "x64")
  fixture(ntvwm-modern-edit-mouse CL test/integration/native-console/ntvwm_modern_edit_mouse_test.c
    src/ntvwm-exe/console_state.c src/compat/native_console_diagnostics.c
    src/lib-win32/process-observation/console_members.c)
  set_property(TARGET ntvwm-modern-edit-mouse_objects PROPERTY COMPILE_OPTIONS /nologo /W4)
  set_property(TARGET ntvwm-modern-edit-mouse_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
endif()

fixture(softpc-observer-error CL src/compat/mvdm_softpc_observation.c
  test/compat/softpc_observer_error_test.c)
set_property(TARGET softpc-observer-error_objects PROPERTY COMPILE_OPTIONS
  /nologo /TC /O2 /Gy /W3 /FIwindows.h)
fixture(software-video-publisher LINK src/compat/publication.c
  test/compat/software_video_publisher_test.c)
set_property(TARGET software-video-publisher_objects PROPERTY COMPILE_OPTIONS
  /nologo /TC /W4 /WX /O2)

# Exact publisher with a counted native signal boundary and controlled drain.
fixture(publication-dirty-epoch CL test/observation/publication_dirty_epoch_fixture.c)
set_property(TARGET publication-dirty-epoch_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W3 /O2)

ntvdm_function_body(timer_service "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_timer.c" "host_timer_event")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/timer_service_exact.h" CONTENT "${timer_service}\n" @ONLY)
fixture(timer-service-order CL test/observation/timer_service_order_fixture.c)
set_property(TARGET timer-service-order_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX /O2)
target_include_directories(timer-service-order_objects PRIVATE "${CMAKE_BINARY_DIR}")
