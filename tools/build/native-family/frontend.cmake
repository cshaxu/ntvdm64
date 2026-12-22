# Explicit source and link composition; no reference graph is consumed.
set(native_flags "${family_flags} /I \"${NTVDM_REPO}/src/lib-nxvm\" /I \"${NTVDM_REPO}/src\" /I obj/basesrv")
include(base-srv.cmake)
family_unit("obj/frontend/main.obj" "${NTVDM_REPO}/src/ntcon-exe/main.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/session_arguments.obj" "${NTVDM_REPO}/src/ntcon-exe/session_arguments.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/session_service.obj" "${NTVDM_REPO}/src/ntcon-exe/session_service.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/frontend_session.obj" "${NTVDM_REPO}/src/ntcon-exe/frontend_session.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/window/window_frame.obj" "${NTVDM_REPO}/src/ntcon-exe/window_frame.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/window/window_controller.obj" "${NTVDM_REPO}/src/ntcon-exe/window_controller.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/window/window_input_queue.obj" "${NTVDM_REPO}/src/ntcon-exe/window_input_queue.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/window/window_keyboard.obj" "${NTVDM_REPO}/src/ntcon-exe/window_keyboard.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/window/window_mouse.obj" "${NTVDM_REPO}/src/ntcon-exe/window_mouse.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
include(nxvm.cmake)
family_archive("frontend-window.lib"
  ${nxvm_objects} "obj/frontend/window/window_frame.obj" "obj/frontend/window/window_controller.obj" "obj/frontend/window/window_input_queue.obj" "obj/frontend/window/window_keyboard.obj" "obj/frontend/window/window_mouse.obj")
family_unit("obj/frontend/console_frontend.obj" "${NTVDM_REPO}/src/ntcon-exe/console_frontend.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend-base/channel.obj" "${NTVDM_REPO}/src/frontend-base/channel.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend-base/service.obj" "${NTVDM_REPO}/src/frontend-base/service.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_archive("frontend-base.lib"
  "obj/frontend-base/channel.obj" "obj/frontend-base/service.obj")
family_unit("obj/frontend/console_channel.obj" "${NTVDM_REPO}/src/ntcon-exe/console_channel.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/opennt-abi-host-compat/console_grid.obj" "${NTVDM_REPO}/src/compat/private/display.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_archive("common-base-srv-bindings.lib"
  "obj/opennt-base-bindings/command.obj" "obj/common/native_image.obj")
family_image("ntcon.exe" "/nologo /machine:x64 /subsystem:console /entry:wmainCRTStartup /opt:ref"
  "obj/frontend/main.obj" "obj/frontend/session_arguments.obj" "obj/frontend/session_service.obj" "obj/frontend/frontend_session.obj" "frontend-window.lib" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/frontend/console_channel.obj" "base-rpc-client-core.lib" "obj/run16/stub.obj" "obj/opennt-abi-host-compat/console_grid.obj" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_base_channel.obj" "${NTVDM_REPO}/test/frontend-base/channel_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("frontend-base-channel-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_base_channel.obj" "frontend-base.lib" "lib-pipe.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_base_service.obj" "${NTVDM_REPO}/test/frontend-base/service_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("frontend-base-service-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_base_service.obj" "frontend-base.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
add_custom_target(frontend-base-unit-fixtures DEPENDS frontend-base-channel-test.exe
  frontend-base-service-test.exe)
add_custom_target(ntcon-local-input-unit-fixtures DEPENDS frontend-session-arguments-test.exe
  frontend-window-mouse-test.exe)
family_unit("obj/tests/frontend_session_arguments.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_session_arguments_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("frontend-session-arguments-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_session_arguments.obj" "obj/frontend/session_arguments.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_window_library.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_window_library_test.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /O2" "obj/basesrv/service.h")
family_unit("obj/compat/native_console_text_frame.obj" "${NTVDM_REPO}/src/ntvwm-exe/native_text.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_image("frontend-window-library-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_window_library.obj" "frontend-window.lib" "frontend-base.lib" "obj/opennt-abi-host-compat/console_grid.obj" "obj/compat/native_console_text_frame.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_window_controller.obj" "${NTVDM_REPO}/test/integration/ntcon/frontend_window_controller_test.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /O2" "obj/basesrv/service.h")
family_image("frontend-window-controller-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_window_controller.obj" "frontend-window.lib" "frontend-base.lib" "obj/compat/native_console_text_frame.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_window_keyboard.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_window_keyboard_test.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /O2 /UNDEBUG" "obj/basesrv/service.h")
family_image("frontend-window-keyboard-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_window_keyboard.obj" "frontend-window.lib" "frontend-base.lib" "obj/compat/native_console_text_frame.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_window_mouse.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_window_mouse_test.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /I \"${CMAKE_BINARY_DIR}/frontend-font\" /O2" "obj/basesrv/service.h")
family_image("frontend-window-mouse-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_window_mouse.obj" "frontend-window.lib" "frontend-base.lib" "obj/compat/native_console_text_frame.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
add_custom_target(ntcon-window-unit-fixtures DEPENDS frontend-window-library-test.exe
  frontend-window-keyboard-test.exe)
family_unit("obj/tests/console_frontend_test.obj" "${NTVDM_REPO}/test/integration/ntcon/console_frontend_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("console-frontend-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/console_frontend_test.obj" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/opennt-abi-host-compat/console_grid.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/console_video.obj" "${NTVDM_REPO}/test/ntcon-exe/console_video_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("console-video-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/console_video.obj" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/opennt-abi-host-compat/console_grid.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_text_handoff.obj" "${NTVDM_REPO}/test/integration/ntcon/frontend_text_handoff_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("frontend-text-handoff-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_text_handoff.obj" "obj/frontend/frontend_session.obj" "frontend-window.lib" "frontend-base.lib" "obj/opennt-abi-host-compat/console_grid.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/console_channel_lifetime.obj" "${NTVDM_REPO}/test/integration/ntcon/console_channel_lifetime_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("console-channel-lifetime-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/console_channel_lifetime.obj" "frontend-base.lib" "obj/frontend/frontend_session.obj" "frontend-window.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "obj/opennt-abi-host-compat/console_grid.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/console_frame_failure.obj" "${NTVDM_REPO}/test/integration/ntcon/console_frame_failure_test.c" "${native_flags} /std:c11 /we4013 /I \"${NTVDM_REPO}/src/ntcon-exe\" /O2" "obj/basesrv/service.h")
family_image("console-frame-failure-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/console_frame_failure.obj" "frontend-base.lib" "frontend-window.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "obj/opennt-abi-host-compat/console_grid.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/console_pointer_dispatch_test.obj" "${NTVDM_REPO}/test/ntcon-exe/console_pointer_dispatch_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("console-pointer-contract-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/console_pointer_dispatch_test.obj" "frontend-base.lib" "obj/opennt-abi-host-compat/console_grid.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
add_custom_target(ntcon-dispatch-unit-fixtures DEPENDS console-video-test.exe
  console-pointer-contract-test.exe)
add_custom_target(product ALL DEPENDS "${CMAKE_BINARY_DIR}/ntcon.exe")

# VT fidelity uses the same current frontend objects as the product.
set(vt_objects)
foreach(source IN ITEMS test/integration/native-console/native_vt_fidelity_test.c
    src/ntvwm-exe/console_state.c src/ntvwm-exe/native_publication.c
    src/ntvwm-exe/native_process.c src/lib-win32/process-launch/attributes.c)
  get_filename_component(stem "${source}" NAME_WE)
  set(object "obj/tests/vt-${stem}.obj")
  family_unit("${object}" "${NTVDM_REPO}/${source}"
    "${native_flags} /std:c11 /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
  list(APPEND vt_objects "${object}")
endforeach()
family_image("native-vt-fidelity.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  ${vt_objects} "obj/compat/native_console_text_frame.obj" "common-console.lib" "lib-pipe.lib"
  "obj/frontend/frontend_session.obj"
  "frontend-base.lib" "obj/opennt-abi-host-compat/console_grid.obj" "frontend-window.lib"
  "lib-process-observation.lib" "common-codec.lib"
  "kernel32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "shell32.lib" "legacy_stdio_definitions.lib")
