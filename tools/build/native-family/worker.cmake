# Explicit source and link composition; no reference graph is consumed.
set(native_flags "${family_flags} /I \"${NTVDM_REPO}/src/lib-nxvm\" /I \"${NTVDM_REPO}/src\" /I obj/basesrv")
include(base-srv.cmake)
family_unit("obj/worker-base/connection.obj" "${NTVDM_REPO}/src/worker-base/connection.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/worker-base/publication.obj" "${NTVDM_REPO}/src/compat/private/publication.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_unit("obj/worker-base/input_watch.obj" "${NTVDM_REPO}/src/worker-base/input_watch.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/adapter-softpc/task_observation.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/task_observation.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_archive("worker-base.lib"
  "obj/worker-base/connection.obj" "obj/worker-base/publication.obj" "obj/worker-base/input_watch.obj")
family_unit("obj/tests/worker_task_observation.obj" "${NTVDM_REPO}/test/ntvdm-exe/softpc/worker_task_observation_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("worker-task-observation-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/worker_task_observation.obj" "obj/adapter-softpc/task_observation.obj" "kernel32.lib")
family_unit("obj/ntvwm/next_command.obj" "${NTVDM_REPO}/src/ntvwm-exe/next_command.c" "${native_flags} /we4013 /I frontend-font /O2" "obj/basesrv/service.h")
family_unit("obj/tests/ntvwm_next_command.obj" "${NTVDM_REPO}/test/ntvwm-exe/ntvwm_next_command_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("ntvwm-next-command-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/ntvwm_next_command.obj" "obj/ntvwm/next_command.obj" "common-codec.lib" "kernel32.lib")
family_unit("obj/ntvwm/main.obj" "${NTVDM_REPO}/src/ntvwm-exe/main.c" "${native_flags} /we4013 /I \"${CMAKE_BINARY_DIR}/frontend-font\" /I frontend-font /O2" "obj/basesrv/service.h")
family_unit("obj/ntvwm/presentation.obj" "${NTVDM_REPO}/src/ntvwm-exe/presentation.c" "${native_flags} /we4013 /I frontend-font /O2" "obj/basesrv/service.h")
family_unit("obj/compat/native_console_publication.obj" "${NTVDM_REPO}/src/ntvwm-exe/native_publication.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_unit("obj/compat/native_console_text_frame.obj" "${NTVDM_REPO}/src/ntvwm-exe/native_text.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_unit("obj/ntvwm/console_state.obj" "${NTVDM_REPO}/src/ntvwm-exe/console_state.c" "${native_flags} /we4013 /I \"${CMAKE_BINARY_DIR}/frontend-font\" /I frontend-font /O2" "obj/basesrv/service.h")
family_unit("obj/ntvwm/execution.obj" "${NTVDM_REPO}/src/ntvwm-exe/execution.c" "${native_flags} /we4013 /I \"${CMAKE_BINARY_DIR}/frontend-font\" /I frontend-font /O2" "obj/basesrv/service.h")
family_unit("obj/ntvwm/native_process.obj" "${NTVDM_REPO}/src/ntvwm-exe/native_process.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/common/native-hook/installer.obj" "${NTVDM_REPO}/src/common/native-hook/installer.c" "${native_flags} /std:c11 /O2 /Gy /we4013 /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
family_archive("common-native-hook-installer.lib"
  "obj/common/native-hook/installer.obj" "obj/common/native_image.obj")
family_win32(process-launch)
family_win32(handle)
family_archive("common-base-srv-bindings.lib"
  "obj/opennt-base-bindings/command.obj" "obj/common/native_image.obj")
family_image("ntvwm.exe" "/nologo /machine:x64 /subsystem:console /entry:wmainCRTStartup /opt:ref"
  "worker-base.lib" "obj/ntvwm/next_command.obj" "obj/ntvwm/main.obj" "obj/ntvwm/presentation.obj" "obj/compat/native_console_publication.obj" "obj/compat/native_console_text_frame.obj" "obj/ntvwm/console_state.obj" "obj/ntvwm/execution.obj" "obj/ntvwm/native_process.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "lib-process-launch.lib" "lib-process-image.lib" "lib-process-hook.lib" "lib-handle.lib" "lib-file.lib" "base-rpc-client-core.lib" "obj/run16/stub.obj" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/ntvwm_execution_lifetime.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_execution_lifetime_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("ntvwm-execution-lifetime-test.exe" "/nologo /machine:x64 /subsystem:console /entry:wmainCRTStartup /opt:ref"
  "obj/tests/ntvwm_execution_lifetime.obj" "obj/ntvwm/execution.obj" "common-base-srv-transport.lib" "obj/ntvwm/native_process.obj" "common-codec.lib" "common-native-hook-installer.lib" "common-native-hook-context.lib" "lib-process-launch.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/common_worker_control.obj" "${NTVDM_REPO}/test/common/rpc/worker_control_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("common-worker-control-test.exe" "/nologo /machine:x64 /subsystem:console /entry:mainCRTStartup /opt:ref"
  "obj/tests/common_worker_control.obj" "obj/common/worker_control.obj" "common-rpc.lib" "lib-rpc.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/ntvwm_presentation.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_presentation_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/tests/ntvwm_presentation_provider.obj" "${NTVDM_REPO}/src/ntvwm-exe/presentation.c" "${native_flags} /we4013 /Dntvwm_capture_begin=fixture_capture_begin /Dntvwm_text_frame_pack=fixture_pack /O2" "obj/basesrv/service.h")
family_unit("obj/frontend-base/channel.obj" "${NTVDM_REPO}/src/frontend-base/channel.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend-base/service.obj" "${NTVDM_REPO}/src/frontend-base/service.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/compat/console_video_buffer.obj" "${NTVDM_REPO}/src/compat/private/display.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_archive("frontend-base.lib"
  "obj/frontend-base/channel.obj" "obj/frontend-base/service.obj" "obj/compat/console_video_buffer.obj")
family_image("ntvwm-presentation-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/ntvwm_presentation.obj" "obj/tests/ntvwm_presentation_provider.obj" "obj/compat/native_console_publication.obj" "obj/ntvwm/console_state.obj" "obj/compat/native_console_text_frame.obj" "frontend-base.lib" "worker-base.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
add_custom_target(product ALL DEPENDS "${CMAKE_BINARY_DIR}/ntvwm.exe")
