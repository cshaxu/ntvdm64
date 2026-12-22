# Explicit source and link composition; no reference graph is consumed.
set(native_flags "${family_flags} /I \"${NTVDM_REPO}/src/lib-nxvm\" /I \"${NTVDM_REPO}/src\" /I obj/basesrv")
include(base-srv.cmake)
family_unit("obj/lib-win32/process-image/application.obj" "${NTVDM_REPO}/src/lib-win32/process-image/application.c" "")
family_unit("obj/run16/entry.obj" "${NTVDM_REPO}/src/run16-exe/main.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/lib-win32/process-image/application_search.obj" "${NTVDM_REPO}/src/lib-win32/process-image/application_search.c" "")
family_unit("obj/run16/admission.obj" "${NTVDM_REPO}/src/run16-exe/admission.c" "${native_flags} /we4013 /O2 /Gy" "obj/basesrv/service.h")
family_unit("obj/common/base_launcher.obj" "${NTVDM_REPO}/src/common/base_srv/launcher.c" "${native_flags} /we4013 /O2 /Gy" "obj/basesrv/service.h")
family_unit("obj/common/native_submit.obj" "${NTVDM_REPO}/src/common/base_srv/native_submit.c" "${native_flags} /we4013 /O2 /Gy" "obj/basesrv/service.h")
family_unit("obj/common/vdm_launch.obj" "${NTVDM_REPO}/src/common/base_srv/vdm_launch.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/run16/rpc_client_launch.obj" "${NTVDM_REPO}/src/common/base_srv/base_rpc_client_launch.c" "${native_flags} /we4013 /FI \"${NTVDM_REPO}/src/compat/private/nt.h\" /O2" "obj/basesrv/service.h")
family_unit("obj/compat/base_dispatch.obj" "${NTVDM_REPO}/src/compat/private/launch_dispatch.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_archive("base-rpc-client-launch.lib"
  "obj/run16/rpc_client_launch.obj" "obj/compat/base_dispatch.obj")
family_unit("obj/opennt-base-client/client.obj" "${NTVDM_REPO}/src/compat/private/launcher.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_archive("opennt-base-client.lib"
  "obj/opennt-base-client/client.obj")
family_unit("obj/opennt-base-bindings/capture.obj" "${NTVDM_REPO}/src/compat/private/launch_check.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_archive("common-base-srv-bindings.lib"
  "obj/opennt-base-bindings/command.obj" "obj/opennt-base-bindings/capture.obj" "obj/common/native_image.obj")
family_image("run16.exe" "/nologo /machine:x64 /subsystem:console /entry:wWinMainCRTStartup /opt:ref"
  "obj/run16/entry.obj" "obj/lib-win32/process-image/application.obj" "obj/lib-win32/process-image/application_search.obj" "obj/run16/admission.obj" "obj/common/native_image.obj" "obj/common/base_launcher.obj" "obj/common/native_submit.obj" "obj/common/vdm_launch.obj" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-native-hook-context.lib" "common-root.lib" "pathcch.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/run16_image_classification.obj" "${NTVDM_REPO}/test/integration/native-launcher/run16_image_classification_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("run16-image-classification-test.exe" "/nologo /machine:x64 /subsystem:console /entry:wmainCRTStartup /opt:ref"
  "obj/tests/run16_image_classification.obj" "obj/run16/admission.obj" "obj/common/native_image.obj" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/system_classifier.obj" "${NTVDM_REPO}/test/nthook-dll/system_classifier.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/tests/hook_classification.obj" "${NTVDM_REPO}/src/nthook-dll/hook_classification.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_image("system-classifier-test.exe" "/nologo /machine:x64 /subsystem:console /entry:wmainCRTStartup /opt:ref"
  "obj/tests/system_classifier.obj" "obj/tests/hook_classification.obj" "obj/common/native_image.obj" "ntdll.lib" "kernel32.lib" "user32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/native_capture.obj" "${NTVDM_REPO}/test/compat/native_capture_test.c" "${native_flags} /we4013 /I \"${NTVDM_REPO}/src/ntsrv-exe/opennt/include\" /O2" "obj/basesrv/service.h")
family_image("native-capture-test.exe" "/nologo /machine:x64 /subsystem:console /entry:mainCRTStartup /opt:ref"
  "obj/tests/native_capture.obj" "obj/opennt-base-bindings/capture.obj" "opennt-base-client.lib" "base-rpc-client-launch.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-codec.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/frontend_scope_lifetime.obj" "${NTVDM_REPO}/test/integration/native-console/frontend_scope_lifetime_test.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend/session_service.obj" "${NTVDM_REPO}/src/ntcon-exe/session_service.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend-base/channel.obj" "${NTVDM_REPO}/src/frontend-base/channel.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/frontend-base/service.obj" "${NTVDM_REPO}/src/frontend-base/service.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/compat/console_video_buffer.obj" "${NTVDM_REPO}/src/compat/private/display.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
family_archive("frontend-base.lib"
  "obj/frontend-base/channel.obj" "obj/frontend-base/service.obj" "obj/compat/console_video_buffer.obj")
family_image("frontend-scope-lifetime-test.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/frontend_scope_lifetime.obj" "obj/common/base_launcher.obj" "obj/common/native_submit.obj" "obj/frontend/session_service.obj" "frontend-base.lib" "common-native-hook-context.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
family_unit("obj/tests/rtl_x86_fixture.obj" "${NTVDM_REPO}/test/non-mvdm/base/ntos/rtl/rtl_x86_fixture.c" "${native_flags} /DOPENNT_ENVIRONMENT_ONLY /O2" "obj/basesrv/service.h")
family_image("rtl-x86-fixture.exe" "/nologo /machine:x64 /subsystem:console /opt:ref"
  "obj/tests/rtl_x86_fixture.obj" "rpcrt4.lib" "ntdll.lib" "kernel32.lib" "shell32.lib" "user32.lib" "gdi32.lib" "advapi32.lib" "legacy_stdio_definitions.lib")
add_custom_target(product ALL DEPENDS "${CMAKE_BINARY_DIR}/run16.exe")
