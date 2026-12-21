# Current console publication and controlled-input contracts.
fixture(console-resize-contract LINK src/compat/private/display.c
  test/integration/native-console/console_resize_contract.c)
set_property(TARGET console-resize-contract_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
fixture(console-snapshot-test LINK test/support/console_snapshot_test.c)
target_compile_options(console-snapshot-test_objects PRIVATE /std:c11)

fixture(console-graphics-publication LINK src/compat/private/publication.c
    src/compat/private/dib.c
  test/compat/console_graphics_publication_test.c)
set_property(TARGET console-graphics-publication_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX /O2)
target_include_directories(console-graphics-publication_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
set_property(TARGET console-graphics-publication_objects PROPERTY FIXTURE_LIBRARIES gdi32.lib)
if(NTVDM_ARCH STREQUAL "x86")
  set_source_files_properties("${NTVDM_REPO}/test/integration/console-input-batch/console_input_batch_test.c" PROPERTIES COMPILE_OPTIONS /std:c11)
  fixture(console-input-batch LINK test/integration/console-input-batch/console_input_batch_test.c
    test/integration/console-input-batch/console_input_batch_stubs.c src/compat/private/keyboard.c
    src/compat/private/mouse_binding.c src/compat/private/mouse.c src/compat/private/transport.c
    src/compat/private/console_file.c src/compat/private/text_io.c
    src/compat/private/console_win32.c src/compat/private/console_window.c src/compat/private/vga.c
    src/lib-win32/pipe/pipe_transfer.c src/lib-win32/handle/duplicate.c
    src/ntvdm-exe/win32/console_client.c src/compat/private/dib.c
    src/compat/private/display.c src/compat/private/publication.c
    src/compat/private/input_transport.c src/worker-base/input_watch.c
    @resource_session @resource_context @resource_lease)
  target_compile_options(console-input-batch_objects PRIVATE /O2 /Gy)
  target_include_directories(console-input-batch_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
  set_property(TARGET console-input-batch_objects PROPERTY FIXTURE_LIBRARIES "user32.lib;gdi32.lib;onecore.lib")
endif()
if(NTVDM_ARCH STREQUAL "x64")
  fixture(ntvwm-modern-edit-mouse CL test/integration/native-console/ntvwm_modern_edit_mouse_test.c
    @window_state)
  set_property(TARGET ntvwm-modern-edit-mouse_objects PROPERTY COMPILE_OPTIONS /nologo /W4)
  set_property(TARGET ntvwm-modern-edit-mouse_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
endif()

fixture(softpc-observer-error CL src/compat/mvdm_softpc_observation.c
  test/compat/softpc_observer_error_test.c)
set_property(TARGET softpc-observer-error_objects PROPERTY COMPILE_OPTIONS
  /nologo /TC /O2 /Gy /W3 /FIwindows.h)
fixture(software-video-publisher LINK test/compat/software_video_publisher_test.c)
set_property(TARGET software-video-publisher_objects PROPERTY COMPILE_OPTIONS
  /nologo /TC /W4 /WX /O2)

ntvdm_function_body(timer_service "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_timer.c" "host_timer_event")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/timer_service_exact.h" CONTENT "${timer_service}\n" @ONLY)
fixture(timer-service-order CL test/mvdm-host/softpc.new/host/src/timer_service_order_test.c)
set_property(TARGET timer-service-order_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX /O2)
target_include_directories(timer-service-order_objects PRIVATE "${CMAKE_BINARY_DIR}")
