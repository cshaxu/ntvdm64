# Explicit admitted composition; no cached graph is read.
include(bindings.cmake)
worker_unit("obj/vcdex/vcdex.obj" "${NTVDM_REPO}/src/mvdm-host/vdd/mscdex/vdd/vcdex.c" "${profile_18} /FIvcdex_abi.h")
worker_resource("obj/vcdex/vcdex.res" "${NTVDM_REPO}/src/mvdm-host/vdd/mscdex/vdd/vcdex.rc" "/nologo")
worker_link("VCDEX.DLL" "/alternatename:_setAX@4=setAX /nologo /dll /machine:x86 /entry:VDDInitialize@12 /base:0x2000000 /map:$out.map /def:${NTVDM_REPO}/src/mvdm-host/vdd/mscdex/vdd/vcdex.def /implib:$out.lib /out:$out" "kernel32.lib user32.lib pathcch.lib"
  INPUTS "obj/vcdex/vcdex.obj" "obj/vcdex/vcdex.res" "ntvdm.lib"
  DEPENDS "${NTVDM_REPO}/src/mvdm-host/vdd/mscdex/vdd/vcdex.def")
worker_unit("obj/cvidc/vglob.obj" "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/cpu/src/evid/vglob.c" "${profile_5}")
worker_unit("obj/ntvdm/session/session.obj" "${NTVDM_REPO}/src/ntvdm-exe/session/session.c" "${profile_19}")
worker_unit("obj/tests/cpu40_descriptor_domain_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/cpu40_descriptor_domain_fixture.c" "${profile_12}")
worker_unit("obj/tests/rtl_x86_fixture.obj" "${NTVDM_REPO}/test/non-mvdm/base/ntos/rtl/rtl_x86_fixture.c" "${profile_1}")
worker_unit("obj/tests/environment_projection_fixture.obj" "${NTVDM_REPO}/test/non-mvdm/base/win32/client/environment_projection_fixture.c" "${profile_1}")
worker_unit("obj/tests/cvidc_vector_binding_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/cvidc_vector_binding_fixture.c" "${profile_7}")
worker_unit("obj/tests/cvidc_sas_fixture.obj" "${NTVDM_REPO}/test/support/cvidc_sas_fixture.c" "${profile_5}")
worker_unit("obj/tests/x87_layout_fixture.obj" "${NTVDM_REPO}/test/mvdm-host/softpc.new/base/ccpu386/x87_layout_fixture.c" "${profile_1} /UNDEBUG")
set(debug_dir "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/debug")
worker_original_sources(debug_common "${debug_dir}/sources.inc")
worker_original_sources(debug_x86 "${debug_dir}/sources.inc" i386_SOURCES)
set(debug_objects)
foreach(name IN LISTS debug_common debug_x86)
  get_filename_component(stem "${name}" NAME_WE)
  set(object "obj/base-debug/${stem}.obj")
  worker_unit("${object}" "${debug_dir}/${name}" "${profile_1}")
  list(APPEND debug_objects "${object}")
endforeach()
worker_unit("obj/host/ntvdm_entry.obj" "${NTVDM_REPO}/src/mvdm-host/softpc.new/obj.vdm/ntvdm.c" "${profile_13}")
worker_resource("obj/host/softpc-resource.res" "${CMAKE_BINARY_DIR}/generated/softpc-embedded-roms.rc" "/nologo /d PROD /I \"${NTVDM_REPO}/src/mvdm-host/softpc.new/host/inc\" /I \"${NTVDM_REPO}/src/mvdm-host/softpc.new/base/inc\" /I \"${sdk_headers}\"")
worker_unit("obj/adapter-win32/console_client.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/console_client.c" "${profile_19}")
worker_unit("obj/adapter-win32/worker_lifecycle.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/worker_lifecycle.c" "${profile_19}")
worker_unit("obj/adapter-win32/command_process_compat.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/command_process_compat.c" "${profile_19}")
worker_unit("obj/adapter-win32/wow_private_unavailable.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/wow_private_unavailable.c" "${profile_19}")
worker_unit("obj/adapter-win32/wow_hard_error_dialog.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/wow_hard_error_dialog.c" "${profile_19}")
worker_unit("obj/adapter-win32/wow_hard_error_decoder.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/wow_hard_error_decoder.c" "${profile_19}")

worker_unit("obj/lib-win32/crt-compat/crt_compat.obj" "${NTVDM_REPO}/src/lib-win32/crt-compat/crt_compat.c" "${profile_23}")
worker_archive("lib-crt-compat.lib"
  "obj/lib-win32/crt-compat/crt_compat.obj")
worker_unit("obj/lib-win32/thread/thread.obj" "${NTVDM_REPO}/src/lib-win32/thread/thread.c" "${profile_23}")
worker_archive("lib-thread.lib"
  "obj/lib-win32/thread/thread.obj")

worker_archive("compat-worker-thread.lib"
  "obj/compat/guest_threads.obj")

worker_unit("obj/adapter-basesrv/mvdm_command_binding.obj" "${NTVDM_REPO}/src/ntvdm-exe/command/source/mvdm_command_binding.c" "${profile_25}")

worker_unit("obj/mvdm-debugger/register_exports.obj" "${NTVDM_REPO}/src/ntvdm-exe/debugger/register_exports.c" "${profile_22}")
worker_original_sources(debugger_sources "${NTVDM_REPO}/src/mvdm-host/dbg/sources.inc")
foreach(name IN LISTS debugger_sources)
  get_filename_component(stem "${name}" NAME_WE)
  set(object "obj/mvdm-debugger/${stem}.obj")
  worker_unit("${object}" "${NTVDM_REPO}/src/mvdm-host/dbg/${name}"
    "${profile_1} /FI\"${NTVDM_REPO}/src/compat/include/mvdm_package_load.h\"")
  list(APPEND debugger_objects "${object}")
endforeach()

worker_unit("obj/adapter-softpc/mvdm_dpmi_binding.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/mvdm_dpmi_binding.c" "${profile_19}")

worker_unit("obj/adapter-softpc/mvdm_softpc_guest_memory.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/mvdm_softpc_guest_memory.c" "${profile_19}")

worker_unit("obj/adapter-softpc/mvdm_vm_execute.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/mvdm_vm_execute.c" "${profile_19}")
worker_unit("obj/adapter-softpc/mvdm_vm_executor.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/mvdm_vm_executor.c" "${profile_19}")

worker_unit("obj/adapter-softpc/mvdm_standalone_worker.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/mvdm_standalone_worker.c" "${profile_19}")
worker_unit("obj/adapter-softpc/ntvdm_dos_observer.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/ntvdm_dos_observer.c" "${profile_19}")

worker_unit("obj/adapter-softpc/v7_pointer_binding.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/v7_pointer_binding.c" "${profile_26}" "generated/v7_selected_plane.h")

worker_unit("obj/adapter-redir/mvdm_redirector_worker_copy.obj" "${NTVDM_REPO}/src/ntvdm-exe/redir/mvdm_redirector_worker_copy.c" "${profile_19}")

worker_archive("opennt-base-client.lib"
  "obj/compat/launcher.obj" "obj/compat/launch_check.obj" "obj/compat/launch_dispatch.obj")

worker_archive("opennt-base-server.lib"
  "obj/compat/server_vdm.obj")
worker_unit("obj/opennt-base-bindings/service.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/base_service.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/service-core.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/service_core.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/worker-registry.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/worker_registry.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/frontend-registry.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/frontend_registry.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/native-commands.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/native_commands.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/service-lifecycle.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/lifecycle.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/service-management.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/management.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/task-observation.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/task_observation.c" "${profile_38}")
worker_unit("obj/opennt-base-bindings/worker-spawn.obj" "${NTVDM_REPO}/src/ntsrv-exe/transport/worker_spawn.c" "${profile_22}")
worker_unit("obj/opennt-base-bindings/command.obj" "${NTVDM_REPO}/src/common/base_srv/base_command.c" "${profile_39}")
worker_unit("obj/opennt-base-bindings/values.obj" "${NTVDM_REPO}/src/common/base_srv/base_values.c" "${profile_39}")
worker_unit("obj/opennt-base-bindings/payload.obj" "${NTVDM_REPO}/src/common/base_srv/base_payload.c" "${profile_39}")
worker_unit("obj/opennt-base-bindings/startup.obj" "${NTVDM_REPO}/src/common/base_srv/base_startup.c" "${profile_39}")
worker_unit("obj/opennt-base-bindings/dispatch.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/base_dispatch.c" "${profile_38}")

worker_unit("obj/opennt-base-bindings/reservation.obj" "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/base_reservation.c" "${profile_40}")

worker_archive("common-base-srv-bindings.lib"
  "obj/opennt-base-bindings/command.obj" "obj/opennt-base-bindings/values.obj" "obj/opennt-base-bindings/payload.obj" "obj/opennt-base-bindings/startup.obj" "obj/common/native_image.obj" "obj/compat/server_config.obj")
worker_archive("opennt-base-bindings.lib"
  "obj/opennt-base-bindings/service.obj" "obj/opennt-base-bindings/service-core.obj" "obj/opennt-base-bindings/worker-registry.obj" "obj/opennt-base-bindings/frontend-registry.obj" "obj/opennt-base-bindings/native-commands.obj" "obj/opennt-base-bindings/service-lifecycle.obj" "obj/opennt-base-bindings/service-management.obj" "obj/opennt-base-bindings/task-observation.obj" "obj/opennt-base-bindings/worker-spawn.obj" "obj/opennt-base-bindings/dispatch.obj" "obj/compat/server_resources.obj" "obj/opennt-base-bindings/reservation.obj" "obj/compat/launch_dispatch.obj")
worker_unit("obj/broker-transport/rpc_security.obj" "${NTVDM_REPO}/src/ntsrv-exe/transport/rpc_security.c" "${profile_41}")
worker_unit("obj/broker-transport/rpc_scope.obj" "${NTVDM_REPO}/src/common/base_srv/scope.c" "${profile_41}")

worker_unit("obj/broker-transport/vdm_payload.obj" "${NTVDM_REPO}/src/common/base_srv/vdm_payload.c" "${profile_41}")
worker_unit("obj/broker-transport/vdm_message.obj" "${NTVDM_REPO}/src/common/base_srv/vdm_message.c" "${profile_41}")
worker_archive("common-base-srv-transport.lib"
  "obj/broker-transport/rpc_scope.obj" "obj/broker-transport/vdm_payload.obj" "obj/broker-transport/vdm_message.obj")
worker_archive("broker-transport.lib"
  "obj/broker-transport/rpc_security.obj" "obj/compat/server_resources.obj")
worker_unit("obj/tests/vdm_protocol_test.obj" "${NTVDM_REPO}/test/common/base_srv/vdm_payload_test.c" "${profile_42}")
worker_link("vdm-protocol-test.exe" "/nologo /out:$out /map:vdm-protocol-test.exe.map" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/vdm_protocol_test.obj" "common-base-srv-transport.lib")
worker_unit("obj/tests/package_identity.obj" "${NTVDM_REPO}/test/integration/broker/package_identity_test.c" "${profile_42}")
worker_link("package-identity-test.exe" "/nologo /out:$out"
  "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib advapi32.lib"
  INPUTS "obj/tests/package_identity.obj" "common-base-srv-transport.lib")
worker_unit("obj/tests/package_identity_dll.obj" "${NTVDM_REPO}/test/integration/broker/package_identity_dll_test.c" "${profile_42}")
worker_link("package-identity-test.dll" "/nologo /dll /out:$out"
  "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib advapi32.lib"
  INPUTS "obj/tests/package_identity_dll.obj" "common-base-srv-transport.lib")
worker_group("package-identity" "package-identity-test.exe" "package-identity-test.dll")
worker_group("broker-protocol-fixtures" "vdm-protocol-test.exe")
worker_group("opennt-broker-owners" "opennt-base-client.lib" "opennt-base-server.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib")
worker_unit("obj/tests/base_reservation_test.obj" "${NTVDM_REPO}/test/ntsrv-exe/opennt/source/base_reservation_test.c" "${profile_43}")
worker_link("basesrv-reservation-test.exe" "/nologo /out:$out" "advapi32.lib libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/base_reservation_test.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_unit("obj/tests/base_service_reservation_test.obj" "${NTVDM_REPO}/test/integration/ntsrv/base_service_reservation_test.c" "${profile_44}")
worker_unit("obj/tests/system_classifier.obj" "${NTVDM_REPO}/test/nthook-dll/system_classifier.c" "${profile_61}")
worker_link("system-classifier-test.exe" "/nologo /out:$out" "ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/system_classifier.obj" "obj/nthook32/classification.obj" "obj/common/native_image.obj")
function(worker_base_contract name source binding)
  worker_unit("obj/tests/${source}.obj" "${NTVDM_REPO}/test/compat/${source}.c" "${binding_flags} /WX")
  worker_link("${name}.exe" "/nologo /out:$out" "advapi32.lib kernel32.lib ntdll.lib legacy_stdio_definitions.lib"
    INPUTS "obj/tests/${source}.obj" "obj/compat/${binding}.obj")
endfunction()
worker_base_contract(base-resource base_resource server_resources)
worker_base_contract(base-classifier-path base_classifier_path launch_check)
worker_base_contract(base-vdm-config base_vdm_config server_config)

worker_unit("obj/tests/original_server_lifecycle.obj" "${NTVDM_REPO}/test/integration/broker/original_server_lifecycle.c" "${binding_flags} /I\"${NTVDM_REPO}/src/ntsrv-exe/opennt/include\"")
worker_link("original-server-lifecycle-test.exe" "/nologo /out:$out" "onecore.lib ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/original_server_lifecycle.obj" "opennt-base-server.lib" "opennt-base-client.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-observation.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_group("broker-original-fixtures" "system-classifier-test.exe" "original-server-lifecycle-test.exe")
worker_unit("obj/tests/base_service_fixture.obj" "${NTVDM_REPO}/test/integration/ntsrv/base_service_fixture.c" "${profile_44}")
worker_link("basesrv-service-reservation-test.exe" "/nologo /out:$out" "ntdll.lib kernel32.lib pathcch.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/base_service_reservation_test.obj" "obj/tests/base_service_fixture.obj" "opennt-base-server.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-observation.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_unit("obj/tests/native_observation_fixture.obj" "${NTVDM_REPO}/test/integration/ntsrv/native_observation_fixture.c" "${profile_44}")
worker_link("native-observation-fixture.exe" "/nologo /out:$out" "ntdll.lib kernel32.lib pathcch.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/native_observation_fixture.obj" "obj/tests/base_service_fixture.obj" "opennt-base-server.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-observation.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_unit("obj/tests/dos_observation_fixture.obj" "${NTVDM_REPO}/test/ntsrv-exe/opennt/source/dos_observation_fixture.c" "${profile_44}")
worker_link("dos-observation-fixture.exe" "/nologo /out:$out" "ntdll.lib kernel32.lib pathcch.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/dos_observation_fixture.obj" "obj/tests/base_service_fixture.obj" "opennt-base-server.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-observation.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_unit("obj/tests/basesrv_idle_policy.obj" "${NTVDM_REPO}/test/ntsrv-exe/idle_policy_test.c" "${profile_45}")
worker_link("basesrv-idle-policy-test.exe" "/nologo /out:$out" "ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/basesrv_idle_policy.obj")
worker_unit("obj/tests/native_service_layout.obj" "${NTVDM_REPO}/test/ntsrv-exe/opennt/source/native_service_layout_test.c" "${profile_44}")
worker_link("native-service-layout-test.exe" "/nologo /out:$out" "ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/native_service_layout.obj")
worker_group(ntsrv-state-units "basesrv-idle-policy-test.exe" "basesrv-reservation-test.exe"
  "native-service-layout-test.exe" "dos-observation-fixture.exe")
worker_unit("obj/tests/base_client_rpc_first.obj" "${NTVDM_REPO}/test/integration/base_client_rpc_first_test.c" "${binding_flags} /I obj/basesrv")
worker_link("base-client-rpc-first-test.exe" "/nologo /subsystem:console /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib pathcch.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/base_client_rpc_first.obj" "obj/ntvwm/next_command.obj" "worker-base.lib" "frontend-client.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-handle.lib"
  DEPENDS "ntsrv.exe" "ntvwm.exe")
worker_unit("obj/frontend/window/window_frame.obj" "${NTVDM_REPO}/src/ntcon-exe/window_frame.c" "${profile_48}")
worker_unit("obj/frontend/window/window_controller.obj" "${NTVDM_REPO}/src/ntcon-exe/window_controller.c" "${profile_48}")
worker_unit("obj/frontend/window/window_input_queue.obj" "${NTVDM_REPO}/src/ntcon-exe/window_input_queue.c" "${profile_48}")
worker_unit("obj/frontend/window/window_keyboard.obj" "${NTVDM_REPO}/src/ntcon-exe/window_keyboard.c" "${profile_48}")
worker_unit("obj/frontend/window/window_mouse.obj" "${NTVDM_REPO}/src/ntcon-exe/window_mouse.c" "${profile_48}")
worker_archive("frontend-window.lib"
  "${nxvm_objects}" "obj/frontend/window/window_frame.obj" "obj/frontend/window/window_controller.obj" "obj/frontend/window/window_input_queue.obj" "obj/frontend/window/window_keyboard.obj" "obj/frontend/window/window_mouse.obj")
worker_unit("obj/tests/console_bitmap.obj" "${NTVDM_REPO}/test/compat/console_bitmap_test.c" "${profile_49}")
worker_link("console-bitmap-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib gdi32.lib"
  INPUTS "obj/tests/console_bitmap.obj" "obj/tests/console_graphics_provider.obj")
worker_unit("obj/tests/console_graphics_provider.obj" "${NTVDM_REPO}/src/compat/private/dib.c" "${binding_flags}")
worker_unit("obj/tests/v7_pointer_test.obj" "${NTVDM_REPO}/test/compat/v7_pointer_test.c" "${profile_49}")
worker_link("v7-pointer-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib gdi32.lib"
  INPUTS "obj/tests/v7_pointer_test.obj" "obj/tests/console_graphics_provider.obj")
worker_unit("obj/tests/v7_pointer_binding_test.obj" "${NTVDM_REPO}/test/ntvdm-exe/softpc/v7_pointer_binding_test.c" "${profile_49}")
worker_link("v7-pointer-binding-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib gdi32.lib"
  INPUTS "obj/tests/v7_pointer_binding_test.obj" "obj/adapter-softpc/v7_pointer_binding.obj")
worker_unit("obj/tests/v7_graphics_test.obj" "${NTVDM_REPO}/test/compat/v7_graphics_test.c" "${profile_50}")
worker_unit("obj/tests/frontend_scope_lifetime.obj" "${NTVDM_REPO}/test/integration/native-console/frontend_scope_lifetime_test.c" "${profile_49}")
worker_link("frontend-scope-lifetime-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib"
  INPUTS "obj/tests/frontend_scope_lifetime.obj" "obj/run16/frontend_scope.obj" "obj/frontend/session_service.obj" "frontend-base.lib" "common-native-hook-context.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib")
worker_unit("obj/tests/native_lifetime_pair.obj" "${NTVDM_REPO}/test/integration/native-console/native_lifetime_pair_test.c" "${profile_49}")
worker_link("native-lifetime-pair-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/native_lifetime_pair.obj")
worker_link("native-lifetime-pair-target.exe" "/nologo /subsystem:windows /entry:mainCRTStartup /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/native_lifetime_pair.obj")
worker_unit("obj/run16/entry.obj" "${NTVDM_REPO}/src/run16-exe/main.c" "${profile_39}")
worker_unit("obj/lib-win32/process-image/application.obj" "${NTVDM_REPO}/src/lib-win32/process-image/application.c" "/nologo /TC /c /MT /W4 /showIncludes /I \"${NTVDM_REPO}/src\" /O2")
worker_unit("obj/lib-win32/process-image/application_search.obj" "${NTVDM_REPO}/src/lib-win32/process-image/application_search.c" "/nologo /TC /c /MT /W4 /showIncludes /I \"${NTVDM_REPO}/src\" /O2")

worker_unit("obj/tests/guest_environment.obj" "${NTVDM_REPO}/test/compat/guest_environment_test.c" "${profile_49}")
worker_link("guest-environment-test.exe" "/nologo /out:$out" "pathcch.lib libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/guest_environment.obj" "obj/compat/roots.obj")
worker_unit("obj/worker-base/connection.obj" "${NTVDM_REPO}/src/worker-base/connection.c" "${profile_49}")
worker_unit("obj/worker-base/shutdown_close.obj" "${NTVDM_REPO}/src/worker-base/shutdown_close.c" "${profile_49}")
worker_unit("obj/ntvwm/next_command.obj" "${NTVDM_REPO}/src/ntvwm-exe/next_command.c" "${profile_49}")

worker_unit("obj/worker-base/input_watch.obj" "${NTVDM_REPO}/src/worker-base/input_watch.c" "${profile_49}")

worker_unit("obj/adapter-softpc/task_observation.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/task_observation.c" "${profile_49}")
worker_archive("worker-base.lib"
  "obj/worker-base/connection.obj" "obj/worker-base/shutdown_close.obj" "obj/compat/publication.obj" "obj/worker-base/input_watch.obj" "obj/compat/input_transport.obj")
worker_unit("obj/tests/worker_task_observation.obj" "${NTVDM_REPO}/test/ntvdm-exe/softpc/worker_task_observation_test.c" "${profile_49}")
worker_link("worker-task-observation-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/worker_task_observation.obj" "obj/adapter-softpc/task_observation.obj")
worker_unit("obj/tests/worker_input_watch.obj" "${NTVDM_REPO}/test/worker-base/worker_input_watch_test.c" "${profile_49}")
worker_link("worker-input-watch-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/worker_input_watch.obj" "worker-base.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/tests/worker_shutdown.obj" "${NTVDM_REPO}/test/worker-base/worker_shutdown_test.c" "${profile_49}")
worker_link("worker-shutdown-test.exe" "/nologo /subsystem:console /out:$out" "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/worker_shutdown.obj" "obj/worker-base/shutdown_close.obj")
worker_unit("obj/lib-win32/pipe/pipe_transfer.obj" "${NTVDM_REPO}/src/lib-win32/pipe/pipe_transfer.c" "${profile_22}")
worker_unit("obj/lib-win32/pipe/pipe_pair.obj" "${NTVDM_REPO}/src/lib-win32/pipe/pipe_pair.c" "${profile_22}")
worker_archive("lib-pipe.lib"
  "obj/lib-win32/pipe/pipe_transfer.obj" "obj/lib-win32/pipe/pipe_pair.obj")

worker_archive("common-root.lib"
  "obj/compat/roots.obj")
worker_unit("obj/tests/common_system_root.obj" "${NTVDM_REPO}/test/compat/system_root_test.c" "${profile_49}")
worker_link("common-system-root-test.exe" "/nologo /out:$out" "pathcch.lib libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/common_system_root.obj" "common-root.lib")
worker_unit("obj/lib-win32/process-observation/console_members.obj" "${NTVDM_REPO}/src/lib-win32/process-observation/console_members.c" "${profile_22}")
worker_archive("common-console.lib"
  "obj/compat/transport.obj")
worker_unit("obj/lib-win32/rpc/local_binding.obj" "${NTVDM_REPO}/src/lib-win32/rpc/local_binding.c" "${profile_22}")
worker_unit("obj/lib-win32/rpc/peer.obj" "${NTVDM_REPO}/src/lib-win32/rpc/peer.c" "${profile_22}")
worker_archive("lib-rpc.lib"
  "obj/lib-win32/rpc/local_binding.obj" "obj/lib-win32/rpc/peer.obj")
worker_unit("obj/lib-win32/process-launch/attributes.obj" "${NTVDM_REPO}/src/lib-win32/process-launch/attributes.c" "${profile_22}")
worker_unit("obj/lib-win32/process-launch/process.obj" "${NTVDM_REPO}/src/lib-win32/process-launch/process.c" "${profile_22}")
worker_archive("lib-process-launch.lib"
  "obj/lib-win32/process-launch/attributes.obj" "obj/lib-win32/process-launch/process.obj")
worker_unit("obj/tests/ntvdm_command_launch.obj" "${NTVDM_REPO}/test/integration/ntvdm/command_launch.c" "${profile_49}" "${CMAKE_BINARY_DIR}/obj/basesrv/command-child-abort.inc")
worker_link("ntvdm-command-launch-test.exe" "/nologo /out:$out" "pathcch.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/ntvdm_command_launch.obj" "obj/adapter-win32/command_process_compat.obj" "obj/compat/command.obj" "obj/compat/command_request.obj" "lib-process-launch.lib"
    "obj/compat/host_context.obj")
worker_unit("obj/lib-win32/process-image/image.obj" "${NTVDM_REPO}/src/lib-win32/process-image/image.c" "${profile_22}")
worker_archive("lib-process-image.lib"
  "obj/lib-win32/process-image/image.obj")
worker_unit("obj/tests/process_image_machine.obj" "${NTVDM_REPO}/test/lib-win32/process-image/image_machine_test.c" "${profile_49}")
worker_link("process-image-machine-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/process_image_machine.obj" "lib-process-image.lib")
worker_unit("obj/lib-win32/process-observation/observation.obj" "${NTVDM_REPO}/src/lib-win32/process-observation/observation.c" "${profile_22}")
worker_archive("lib-process-observation.lib"
  "obj/lib-win32/process-observation/observation.obj" "obj/lib-win32/process-observation/console_members.obj")
worker_unit("obj/lib-win32/handle/duplicate.obj" "${NTVDM_REPO}/src/lib-win32/handle/duplicate.c" "${profile_22}")
worker_archive("lib-handle.lib"
  "obj/lib-win32/handle/duplicate.obj")
worker_unit("obj/lib-win32/file/identity.obj" "${NTVDM_REPO}/src/lib-win32/file/identity.c" "${profile_22}")
worker_archive("lib-file.lib"
  "obj/lib-win32/file/identity.obj" "obj/lib-win32/file/native_path.obj")
worker_unit("obj/common/native_command.obj" "${NTVDM_REPO}/src/common/rpc/native_command.c" "${profile_49}" "obj/basesrv/service.h")
worker_unit("obj/common/frontend_control.obj" "${NTVDM_REPO}/src/common/rpc/frontend_control.c" "${profile_49}" "obj/basesrv/service.h")
worker_unit("obj/common/worker_control.obj" "${NTVDM_REPO}/src/common/rpc/worker_control.c" "${profile_49}" "obj/basesrv/service.h")
worker_unit("obj/common/management.obj" "${NTVDM_REPO}/src/common/rpc/management.c" "${profile_49}" "obj/basesrv/service.h")
worker_unit("obj/common/dos_observation.obj" "${NTVDM_REPO}/src/common/rpc/dos_observation.c" "${profile_49}" "obj/basesrv/service.h")
worker_unit("obj/common/interface_query.obj" "${NTVDM_REPO}/src/common/rpc/interface_query.c" "${profile_49}" "obj/basesrv/rpc_management.h")
worker_unit("obj/common/rpc_management_stub.obj" "obj/basesrv/rpc_management_c.c" "${profile_49}" "obj/basesrv/rpc_management.h")
worker_unit("obj/common/rpc_memory_crt.obj" "${NTVDM_REPO}/src/common/rpc/memory_crt.c" "${profile_49}")
worker_unit("obj/common/rpc_memory_heap.obj" "${NTVDM_REPO}/src/common/rpc/memory_heap.c" "${profile_49}")
worker_archive("common-rpc.lib"
  "obj/common/rpc_memory_crt.obj" "obj/common/native_command.obj" "obj/common/frontend_control.obj" "obj/common/worker_control.obj" "obj/common/management.obj" "obj/common/dos_observation.obj" "obj/common/interface_query.obj" "obj/common/rpc_management_stub.obj")
worker_unit("obj/tests/common_management.obj" "${NTVDM_REPO}/test/common/rpc/management_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("common-management-test.exe" "/nologo /subsystem:console /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/common_management.obj" "common-rpc.lib" "lib-rpc.lib")
worker_unit("obj/tests/rpc_interface_query.obj" "${NTVDM_REPO}/test/integration/broker/interface_query_test.c" "${profile_49}")
worker_link("rpc-interface-query-test.exe" "/nologo /subsystem:console /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/rpc_interface_query.obj" "common-rpc.lib" "lib-rpc.lib")
worker_unit("obj/tests/common_worker_control.obj" "${NTVDM_REPO}/test/common/rpc/worker_control_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("common-worker-control-test.exe" "/nologo /subsystem:console /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/common_worker_control.obj" "common-rpc.lib" "lib-rpc.lib")
worker_unit("obj/tests/common_frontend_control.obj" "${NTVDM_REPO}/test/common/rpc/frontend_control_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("common-frontend-control-test.exe" "/nologo /subsystem:console /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/common_frontend_control.obj" "obj/common/frontend_rpc_client.obj" "common-rpc.lib" "lib-rpc.lib")
worker_unit("obj/tests/common_native_command.obj" "${NTVDM_REPO}/test/common/rpc/native_command_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("common-native-command-test.exe" "/nologo /subsystem:console /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/common_native_command.obj" "common-rpc.lib" "lib-rpc.lib")
worker_group("common-rpc-unit-fixtures" "common-frontend-control-test.exe" "common-management-test.exe"
  "common-native-command-test.exe" "common-worker-control-test.exe")
worker_unit("obj/run16/launch_options.obj" "${NTVDM_REPO}/src/run16-exe/launch_options.c" "${profile_49}")
worker_unit("obj/tests/run16_launch_options.obj" "${NTVDM_REPO}/test/run16-exe/run16_launch_options_test.c" "${profile_49}")
worker_link("run16-launch-options-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/run16_launch_options.obj" "obj/run16/launch_options.obj")
worker_unit("obj/tests/run16_gui_wait.obj" "${NTVDM_REPO}/test/integration/native-console/run16_gui_wait_test.c" "${profile_49}")
worker_link("run16-gui-wait-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/run16_gui_wait.obj")
worker_link("run16-gui-wait-target.exe" "/nologo /subsystem:windows /entry:wmainCRTStartup /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/run16_gui_wait.obj")

worker_unit("obj/run16/rpc_client_core.obj" "${NTVDM_REPO}/src/common/base_srv/base_rpc_client_core.c" "${profile_53}" "obj/basesrv/service.h")
worker_unit("obj/run16/rpc_client_launch.obj" "${NTVDM_REPO}/src/common/base_srv/base_rpc_client_launch.c" "${profile_53}" "obj/basesrv/service.h")
worker_unit("obj/common/frontend_rpc_client.obj" "${NTVDM_REPO}/src/common/base_srv/frontend_client.c" "${profile_53}" "obj/basesrv/service.h")
worker_archive("base-rpc-client-core.lib"
  "obj/run16/rpc_client_core.obj" "obj/common/frontend_rpc_client.obj")

worker_unit("obj/tests/base_dispatch.obj" "${NTVDM_REPO}/test/compat/base_dispatch_test.c" "${profile_55}")
worker_link("base-dispatch-test.exe" "/nologo /subsystem:console /manifest:embed /out:$out" "kernel32.lib ntdll.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/base_dispatch.obj" "obj/compat/launch_dispatch.obj")
worker_archive("base-rpc-client-launch.lib"
  "obj/run16/rpc_client_launch.obj" "obj/compat/launch_dispatch.obj")
worker_unit("obj/run16/stub.obj" "obj/basesrv/service_c.c" "${profile_49}" "obj/basesrv/service.h")
worker_unit("obj/frontend/console_frontend.obj" "${NTVDM_REPO}/src/ntcon-exe/console_frontend.c" "${profile_49}")

worker_unit("obj/frontend-base/channel.obj" "${NTVDM_REPO}/src/frontend-base/channel.c" "${profile_49}")
worker_unit("obj/frontend-base/service.obj" "${NTVDM_REPO}/src/frontend-base/service.c" "${profile_49}")
worker_archive("frontend-base.lib"
  "obj/frontend-base/channel.obj" "obj/frontend-base/service.obj" "obj/compat/display.obj")
worker_unit("obj/worker/vm_frontend.obj" "${NTVDM_REPO}/src/ntvdm-exe/frontend/vm_frontend.c" "${profile_49}")

worker_archive("ntvdm-vm-frontend.lib"
  "obj/worker/vm_frontend.obj" "obj/compat/vm_text.obj")
worker_unit("obj/tests/vm_frontend.obj" "${NTVDM_REPO}/test/ntvdm-exe/frontend/vm_frontend_test.c" "${profile_49}")
worker_unit("obj/tests/frontend_base_channel.obj" "${NTVDM_REPO}/test/frontend-base/channel_test.c" "${profile_49}")
worker_unit("obj/frontend/console_channel.obj" "${NTVDM_REPO}/src/ntcon-exe/console_channel.c" "${profile_49}")
worker_unit("obj/run16/frontend_scope.obj" "${NTVDM_REPO}/src/run16-exe/frontend_scope.c" "${profile_49}")
worker_unit("obj/frontend/session_service.obj" "${NTVDM_REPO}/src/ntcon-exe/session_service.c" "${profile_49}")
worker_unit("obj/tests/console_frontend_test.obj" "${NTVDM_REPO}/test/integration/ntcon/console_frontend_test.c" "${profile_49}")
worker_link("v7-graphics-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/v7_graphics_test.obj" "obj/compat/dib.obj")
worker_unit("obj/tests/ntvwm_next_command.obj" "${NTVDM_REPO}/test/ntvwm-exe/ntvwm_next_command_test.c" "${profile_49}")
worker_link("ntvwm-next-command-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/ntvwm_next_command.obj" "obj/ntvwm/next_command.obj")
worker_unit("obj/tests/frontend_window_library.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_window_library_test.c" "${profile_56}")
worker_link("frontend-window-library-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_window_library.obj" "frontend-window.lib" "frontend-base.lib" "obj/ntvwm/native_text.obj")
worker_unit("obj/tests/frontend_window_controller.obj" "${NTVDM_REPO}/test/integration/ntcon/frontend_window_controller_test.c" "${profile_56}")
worker_link("frontend-window-controller-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_window_controller.obj" "frontend-window.lib" "frontend-base.lib" "obj/ntvwm/native_text.obj")
worker_unit("obj/tests/frontend_window_keyboard.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_window_keyboard_test.c" "${profile_56} /UNDEBUG")
worker_link("frontend-window-keyboard-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_window_keyboard.obj" "frontend-window.lib" "frontend-base.lib" "obj/ntvwm/native_text.obj")
worker_unit("obj/tests/frontend_window_mouse.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_window_mouse_test.c" "${profile_56}")
worker_link("frontend-window-mouse-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_window_mouse.obj" "frontend-window.lib" "frontend-base.lib" "obj/ntvwm/native_text.obj")
worker_link("console-frontend-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/console_frontend_test.obj" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/compat/display.obj")
worker_unit("obj/tests/console_video.obj" "${NTVDM_REPO}/test/ntcon-exe/console_video_test.c" "${profile_49}")
worker_link("frontend-base-channel-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_base_channel.obj" "frontend-base.lib" "lib-pipe.lib")
worker_link("ntvdm-vm-frontend-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/vm_frontend.obj" "ntvdm-vm-frontend.lib" "frontend-base.lib" "lib-pipe.lib")
worker_unit("obj/tests/frontend_base_service.obj" "${NTVDM_REPO}/test/frontend-base/service_test.c" "${profile_49}")
worker_link("frontend-base-service-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_base_service.obj" "frontend-base.lib")
worker_group("frontend-base-unit-fixtures" "frontend-base-channel-test.exe" "frontend-base-service-test.exe")
worker_link("console-video-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/console_video.obj" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/compat/display.obj")
worker_object_alias("obj/tests/keyboard_history_carrier.obj" "obj/compat/keyboard.obj")
worker_unit("obj/tests/keyboard_origin.obj" "${NTVDM_REPO}/test/compat/keyboard_origin_test.c" "${profile_49}")
worker_link("keyboard-origin-test.exe" "/nologo /out:$out" "kernel32.lib user32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/keyboard_origin.obj" "obj/tests/keyboard_history_carrier.obj")
worker_unit("obj/common/native_launch.obj" "${NTVDM_REPO}/src/common/codec/native_launch.c" "${profile_49}")
worker_archive("common-codec.lib"
  "obj/common/native_launch.obj")
worker_unit("obj/ntvwm/native_process.obj" "${NTVDM_REPO}/src/ntvwm-exe/native_process.c" "${profile_49}")
worker_unit("obj/frontend/frontend_session.obj" "${NTVDM_REPO}/src/ntcon-exe/frontend_session.c" "${profile_57}")
worker_unit("obj/frontend/native_request_client.obj" "${NTVDM_REPO}/src/run16-exe/native_request_client.c" "${profile_49}")
worker_unit("obj/frontend/bootstrap_client.obj" "${NTVDM_REPO}/src/run16-exe/bootstrap_client.c" "${profile_49}")
worker_unit("obj/frontend/main.obj" "${NTVDM_REPO}/src/ntcon-exe/main.c" "${profile_49}")

worker_unit("obj/lib-win32/file/native_path.obj" "${NTVDM_REPO}/src/lib-win32/file/native_path.c" "${profile_22}")
worker_archive("frontend-client.lib"
  "obj/frontend/native_request_client.obj" "obj/frontend/bootstrap_client.obj")
worker_unit("obj/frontend/session_arguments.obj" "${NTVDM_REPO}/src/ntcon-exe/session_arguments.c" "${profile_49}")
worker_unit("obj/tests/frontend_session_arguments.obj" "${NTVDM_REPO}/test/ntcon-exe/frontend_session_arguments_test.c" "${profile_49}")
worker_link("frontend-session-arguments-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_session_arguments.obj" "obj/frontend/session_arguments.obj")
worker_group("ntcon-local-input-unit-fixtures" "frontend-session-arguments-test.exe" "frontend-window-mouse-test.exe")
worker_group("ntcon-window-unit-fixtures" "frontend-window-library-test.exe" "frontend-window-keyboard-test.exe")
worker_unit("obj/ntvwm/main.obj" "${NTVDM_REPO}/src/ntvwm-exe/main.c" "${profile_58}")
worker_unit("obj/ntvwm/native_publication.obj" "${NTVDM_REPO}/src/ntvwm-exe/native_publication.c" "${binding_flags}")
worker_unit("obj/ntvwm/native_text.obj" "${NTVDM_REPO}/src/ntvwm-exe/native_text.c" "${binding_flags}")
worker_unit("obj/ntvwm/console_state.obj" "${NTVDM_REPO}/src/ntvwm-exe/console_state.c" "${profile_58}")
worker_unit("obj/ntvwm/execution.obj" "${NTVDM_REPO}/src/ntvwm-exe/execution.c" "${profile_58}")
worker_group("ntvwm-source-closure" "worker-base.lib" "obj/ntvwm/next_command.obj" "obj/ntvwm/main.obj" "obj/ntvwm/presentation.obj" "obj/ntvwm/native_publication.obj" "obj/ntvwm/native_text.obj" "obj/ntvwm/console_state.obj" "obj/ntvwm/execution.obj" "obj/ntvwm/native_process.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "lib-process-launch.lib" "lib-process-image.lib" "lib-process-hook.lib" "lib-handle.lib" "lib-file.lib" "obj/compat/guest_threads.obj" "base-rpc-client-core.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/run16/image_classification.obj" "${NTVDM_REPO}/src/run16-exe/image_classification.c" "${profile_39}")
worker_unit("obj/common/native_image.obj" "${NTVDM_REPO}/src/lib-win32/process-image/native_image.c" "/nologo /TC /c /MT /W4 /showIncludes /D_NO_CRT_STDIO_INLINE /DWINNT /I \"${NTVDM_REPO}/src\" /we4013 /O2")
worker_unit("obj/lib-win32/process-hook/staging.obj" "${NTVDM_REPO}/src/lib-win32/process-hook/staging.c" "${profile_59}")
worker_unit("obj/lib-win32/process-hook/helper.obj" "${NTVDM_REPO}/src/lib-win32/process-hook/helper.c" "${profile_59}")
worker_unit("obj/lib-win32/process-hook/payload.obj" "${NTVDM_REPO}/src/lib-win32/process-hook/payload.c" "${profile_59}")
worker_unit("obj/lib-win32/process-hook/startup_hooks.obj" "${NTVDM_REPO}/src/lib-win32/process-hook/startup_hooks.c" "${profile_59}")
worker_unit("obj/lib-win32/process-hook/minhook/src/buffer.obj" "${NTVDM_REPO}/src/lib-win32/process-hook/minhook/src/buffer.c" "${profile_59}")
worker_unit("obj/lib-win32/process-hook/minhook/src/trampoline.obj" "${NTVDM_REPO}/src/lib-win32/process-hook/minhook/src/trampoline.c" "${profile_59}")
worker_unit("obj/lib-win32/process-hook/minhook/src/hde/hde32.obj" "${NTVDM_REPO}/src/lib-win32/process-hook/minhook/src/hde/hde32.c" "${profile_59}")
worker_unit("obj/common/native-hook/packet.obj" "${NTVDM_REPO}/src/common/native-hook/packet.c" "${profile_49}")
worker_unit("obj/common/native-hook/context.obj" "${NTVDM_REPO}/src/common/native-hook/context.c" "${profile_60}" "obj/basesrv/service.h")
worker_unit("obj/common/native-hook/installer.obj" "${NTVDM_REPO}/src/common/native-hook/installer.c" "${profile_60}" "obj/basesrv/service.h")
worker_unit("obj/nthook32/entry.obj" "${NTVDM_REPO}/src/nthook-dll/entry.c" "${profile_60}" "obj/basesrv/service.h")
worker_unit("obj/nthook32/create_process.obj" "${NTVDM_REPO}/src/nthook-dll/create_process.c" "${profile_60}" "obj/basesrv/service.h")
worker_unit("obj/nthook32/classification.obj" "${NTVDM_REPO}/src/nthook-dll/hook_classification.c" "${profile_61}")
worker_unit("obj/tests/nthook_classification.obj" "${NTVDM_REPO}/test/nthook-dll/hook_classification_test.c" "${profile_61}")
worker_link("nthook-classification-test.exe" "/nologo /out:$out"
  "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/nthook_classification.obj" "obj/nthook32/classification.obj")
worker_unit("obj/tests/nthook_entry_test.obj" "${NTVDM_REPO}/test/nthook-dll/entry-test.c"
  "/nologo /TC /c /MT /W4 /WX /showIncludes /I \"${NTVDM_REPO}/src\"")
worker_link("nthook-entry-test.exe" "/nologo /out:$out"
  "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/nthook_entry_test.obj")
worker_archive("lib-process-hook.lib"
  "obj/lib-win32/process-hook/staging.obj" "obj/lib-win32/process-hook/helper.obj" "obj/lib-win32/process-hook/payload.obj" "obj/lib-win32/process-hook/startup_hooks.obj" "obj/lib-win32/process-hook/minhook/src/buffer.obj" "obj/lib-win32/process-hook/minhook/src/trampoline.obj" "obj/lib-win32/process-hook/minhook/src/hde/hde32.obj")
worker_unit("obj/tests/win32_process_hook.obj" "${NTVDM_REPO}/test/lib-win32/process-hook/payload_test.c" "${profile_60}")
worker_link("win32-process-hook-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/win32_process_hook.obj" "lib-process-hook.lib")
worker_archive("common-native-hook-context.lib"
  "obj/common/native-hook/context.obj" "obj/common/native-hook/packet.obj")
worker_archive("common-native-hook-installer.lib"
  "obj/common/native-hook/installer.obj" "obj/common/native_image.obj")
worker_link("nthook32.dll" "/nologo /dll /opt:ref /out:$out /map:$out.map /implib:nthook32-import.lib /def:\"${NTVDM_REPO}/src/nthook-dll/nthook32.def\"" "kernel32.lib user32.lib pathcch.lib uxtheme.lib ntdll.lib advapi32.lib rpcrt4.lib legacy_stdio_definitions.lib"
  INPUTS "obj/nthook32/entry.obj" "obj/common/rpc_memory_heap.obj" "obj/nthook32/create_process.obj" "obj/nthook32/classification.obj" "obj/common/native_image.obj" "obj/run16/stub.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib"
  DEPENDS "${NTVDM_REPO}/src/nthook-dll/nthook32.def")
worker_unit("obj/tests/nthook_install.obj" "${NTVDM_REPO}/test/integration/nthook_install_test.c" "${profile_60}")
worker_link("nthook-install-test.exe" "/nologo /manifest:embed /manifestuac:\"level='asInvoker' uiAccess='false'\" /subsystem:console /entry:wmainCRTStartup /out:$out" "kernel32.lib ntdll.lib"
  INPUTS "obj/tests/nthook_install.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib"
  DEPENDS "nthook32.dll" "nthook-gui-test.exe" "run16.exe")
worker_link("nthook-gui-test.exe" "/nologo /manifest:embed /manifestuac:\"level='asInvoker' uiAccess='false'\" /subsystem:windows /entry:wmainCRTStartup /out:$out" "kernel32.lib ntdll.lib"
  INPUTS "obj/tests/nthook_install.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_unit("obj/tests/run16_image_classification.obj" "${NTVDM_REPO}/test/integration/native-launcher/run16_image_classification_test.c" "${profile_49}")
worker_link("run16-image-classification-test.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/run16_image_classification.obj" "obj/run16/image_classification.obj" "obj/common/native_image.obj" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib")
worker_unit("obj/tests/native_gui_startup_probe.obj" "${NTVDM_REPO}/test/integration/observation/native_gui_startup_probe.c" "${profile_49}")
worker_link("native-gui-startup-probe.exe" "/nologo /subsystem:windows /entry:wWinMainCRTStartup /opt:ref /out:$out" "kernel32.lib user32.lib"
  INPUTS "obj/tests/native_gui_startup_probe.obj")

worker_unit("obj/tests/ntvwm_native_colour_probe.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_native_colour_probe.c" "${profile_1}")
worker_link("ntvwm-native-colour-probe.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib legacy_stdio_definitions.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/ntvwm_native_colour_probe.obj" "obj/ntvwm/native_text.obj")
worker_unit("obj/ntvwm/presentation.obj" "${NTVDM_REPO}/src/ntvwm-exe/presentation.c" "${profile_49}")
worker_unit("obj/tests/ntvwm_presentation.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_presentation_test.c" "${profile_49}")
worker_unit("obj/tests/ntvwm_presentation_provider.obj" "${NTVDM_REPO}/src/ntvwm-exe/presentation.c" "${profile_63}")
worker_link("ntvwm-presentation-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/ntvwm_presentation.obj" "obj/tests/ntvwm_presentation_provider.obj" "obj/ntvwm/native_publication.obj" "obj/ntvwm/console_state.obj" "obj/ntvwm/native_text.obj" "frontend-base.lib" "worker-base.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/tests/frontend_text_handoff.obj" "${NTVDM_REPO}/test/integration/ntcon/frontend_text_handoff_test.c" "${profile_49}")
worker_link("frontend-text-handoff-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_text_handoff.obj" "obj/frontend/frontend_session.obj" "frontend-window.lib" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/compat/display.obj")
worker_unit("obj/tests/ntvwm_execution_lifetime.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_execution_lifetime_test.c" "${profile_49}")
worker_link("ntvwm-execution-lifetime-test.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/ntvwm_execution_lifetime.obj" "obj/ntvwm/execution.obj" "obj/ntvwm/native_process.obj" "common-codec.lib" "common-native-hook-installer.lib" "common-native-hook-context.lib" "lib-process-launch.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib"
  DEPENDS "nthook32.dll" "run16.exe")
worker_unit("obj/tests/ntsrv_native_job_tracker.obj" "${NTVDM_REPO}/test/ntsrv-exe/native_job_tracker_test.c" "${profile_49}")
worker_unit("obj/tests/native_job_tracker_research.obj" "${NTVDM_REPO}/test/ntsrv-exe/native_job_tracker_research.c" "${profile_49}")
worker_link("ntsrv-native-job-tracker-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/ntsrv_native_job_tracker.obj" "obj/tests/native_job_tracker_research.obj")
worker_unit("obj/tests/ntvwm_surviving_client.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_surviving_client_test.c" "${profile_49}")
worker_link("ntvwm-surviving-client-test.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/ntvwm_surviving_client.obj")
worker_unit("obj/tests/ntvwm_close.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_close_test.c" "${profile_49}")
worker_link("ntvwm-close-test.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/ntvwm_close.obj" "obj/ntvwm/console_state.obj" "obj/ntvwm/native_publication.obj" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/tests/ntvwm_close_events.obj" "${NTVDM_REPO}/test/ntvwm-exe/ntvwm_close_events_test.c" "${profile_64}")
worker_link("ntvwm-close-events-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/ntvwm_close_events.obj" "obj/ntvwm/native_publication.obj" "common-console.lib" "lib-pipe.lib" "lib-process-observation.lib")
worker_unit("obj/tests/frontend_request_client.obj" "${NTVDM_REPO}/test/run16-exe/frontend_request_client_test.c" "${profile_49}")
worker_link("frontend-request-client-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/frontend_request_client.obj" "frontend-client.lib" "obj/ntvwm/native_process.obj" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib")
worker_unit("obj/tests/frontend_gui_boundary.obj" "${NTVDM_REPO}/test/integration/native-console/frontend_gui_boundary_test.c" "${profile_49}")
worker_link("frontend-gui-boundary-test.exe" "/nologo /subsystem:windows /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib"
  INPUTS "obj/tests/frontend_gui_boundary.obj")
worker_unit("obj/tests/frontend_chain_target.obj" "${NTVDM_REPO}/test/integration/native-console/frontend_chain_target.c" "${profile_49}")
worker_link("frontend-chain-cui.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/frontend_chain_target.obj" "base-rpc-client-core.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/tests/frontend_chain_input.obj" "${NTVDM_REPO}/test/integration/native-console/frontend_chain_input.c" "${profile_49}")
worker_link("frontend-chain-input.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/frontend_chain_input.obj")
worker_link("frontend-chain-gui.exe" "/nologo /subsystem:windows /entry:wmainCRTStartup /opt:ref /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/frontend_chain_target.obj" "base-rpc-client-core.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/tests/broker_frontend_bootstrap.obj" "${NTVDM_REPO}/test/integration/broker_frontend_bootstrap_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("broker-frontend-bootstrap-test.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/broker_frontend_bootstrap.obj" "ntvdm-vm-frontend.lib" "frontend-base.lib" "lib-pipe.lib" "frontend-client.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-handle.lib"
  DEPENDS "ntcon.exe" "ntsrv.exe")
worker_unit("obj/tests/native_console_capture.obj" "${NTVDM_REPO}/test/integration/native-console/native_console_capture_test.c" "${profile_49}")
worker_link("native-console-capture-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/native_console_capture.obj" "obj/ntvwm/console_state.obj" "obj/ntvwm/native_publication.obj" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/tests/ntvwm_capture_race.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_capture_race_test.c" "${profile_49}")
worker_link("ntvwm-capture-race-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/ntvwm_capture_race.obj" "obj/ntvwm/native_publication.obj" "lib-process-observation.lib")
worker_unit("obj/tests/ntvwm_geometry_handoff.obj" "${NTVDM_REPO}/test/integration/native-console/ntvwm_geometry_handoff_probe.c" "${profile_49}")
worker_link("ntvwm-geometry-handoff-probe.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/ntvwm_geometry_handoff.obj")
worker_unit("obj/tests/console_channel_lifetime.obj" "${NTVDM_REPO}/test/integration/ntcon/console_channel_lifetime_test.c" "${profile_49}")
worker_link("console-channel-lifetime-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/console_channel_lifetime.obj" "frontend-base.lib" "obj/frontend/frontend_session.obj" "frontend-window.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "obj/compat/display.obj")
worker_unit("obj/tests/console_frame_failure.obj" "${NTVDM_REPO}/test/integration/ntcon/console_frame_failure_test.c" "${profile_57}")
worker_link("console-frame-failure-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/console_frame_failure.obj" "frontend-base.lib" "frontend-window.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "obj/compat/display.obj")
worker_unit("obj/tests/console_pointer_dispatch_test.obj" "${NTVDM_REPO}/test/ntcon-exe/console_pointer_dispatch_test.c" "${profile_49}")
worker_link("console-pointer-contract-test.exe" "/nologo /manifest:embed /manifestuac:\"level='asInvoker' uiAccess='false'\" /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib"
  INPUTS "obj/tests/console_pointer_dispatch_test.obj" "frontend-base.lib" "obj/compat/display.obj")
worker_group("ntcon-dispatch-unit-fixtures" "console-video-test.exe" "console-pointer-contract-test.exe")
worker_unit("obj/tests/console_client_test.obj" "${NTVDM_REPO}/test/integration/native-console/console_client_test.c" "${profile_49}")
worker_unit("obj/tests/console_client.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/console_client.c" "${profile_49}")
worker_unit("obj/tests/worker_lifecycle.obj" "${NTVDM_REPO}/src/ntvdm-exe/win32/worker_lifecycle.c" "${profile_49}")
worker_unit("obj/tests/worker_lifecycle_test.obj" "${NTVDM_REPO}/test/ntvdm-exe/win32/worker_lifecycle_test.c" "${profile_49}" "${CMAKE_BINARY_DIR}/obj/basesrv/console-group-exit.inc"
  "${CMAKE_BINARY_DIR}/obj/basesrv/console-push-control.inc")
worker_link("worker-lifecycle-test.exe" "/nologo /opt:ref /out:$out" "onecore.lib pathcch.lib libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib ntdll.lib"
  INPUTS "obj/tests/worker_lifecycle_test.obj" "obj/tests/worker_lifecycle.obj" "obj/compat/command.obj"
    "obj/compat/event_thread.obj" "obj/compat/worker_control.obj" "worker-base.lib"
    "worker-command-bindings.lib" "softpc-win32-bindings.lib" "softpc-fixture-bindings.lib"
    "ntvdm-vm-frontend.lib" "common-console.lib" "lib-pipe.lib" "lib-handle.lib" "common-root.lib")
worker_link("console-client-test.exe" "/nologo /opt:ref /out:$out" "onecore.lib pathcch.lib libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib ntdll.lib"
  INPUTS "obj/tests/console_client_test.obj" "obj/compat/vm_text.obj" "obj/compat/mouse.obj" "obj/compat/command.obj" "worker-command-bindings.lib" "softpc-win32-bindings.lib" "softpc-fixture-bindings.lib" "obj/compat/text_io.obj" "obj/compat/console_window.obj" "obj/compat/host_context.obj" "obj/compat/mouse_binding.obj" "obj/tests/console_client.obj" "obj/compat/console_win32.obj" "obj/compat/vga.obj" "obj/tests/worker_lifecycle.obj" "obj/compat/event_thread.obj" "obj/compat/worker_control.obj" "obj/compat/dib.obj" "obj/frontend/console_frontend.obj" "frontend-base.lib" "worker-base.lib" "lib-handle.lib" "obj/compat/display.obj" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/tests/softpc_text_video.obj" "${NTVDM_REPO}/test/mvdm-host/softpc.new/host/src/softpc_text_video_test.c" "${profile_65}" "${CMAKE_BINARY_DIR}/text-video-owner.inc")
worker_link("softpc-text-video-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/softpc_text_video.obj")
worker_unit("obj/tests/console_text_producer.obj" "${NTVDM_REPO}/test/compat/console_text_producer_test.c" "${profile_49}")
worker_link("console-text-producer-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/console_text_producer.obj" "obj/compat/vga_text.obj")
worker_unit("obj/tests/run16_broker_bootstrap.obj" "${NTVDM_REPO}/test/run16-exe/broker_bootstrap_test.c" "${profile_66}" "obj/basesrv/service.h")
worker_link("run16-broker-bootstrap-test.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/run16_broker_bootstrap.obj" "obj/lib-win32/process-image/application.obj" "obj/lib-win32/process-image/application_search.obj" "obj/run16/image_classification.obj" "obj/common/native_image.obj" "obj/run16/launch_options.obj" "obj/run16/frontend_scope.obj" "frontend-client.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-native-hook-context.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib")
worker_unit("obj/basesrv/entry.obj" "${NTVDM_REPO}/src/ntsrv-exe/main.c" "${profile_49}" "obj/basesrv/service.h")
worker_unit("obj/basesrv/stub.obj" "obj/basesrv/service_s.c" "${profile_49}" "obj/basesrv/service.h")
worker_object_alias("obj/worker/stub.obj" "obj/run16/stub.obj")
worker_unit("obj/monitor/main.obj" "${NTVDM_REPO}/src/ntmon-exe/main.c" "${profile_49}" "obj/basesrv/service.h")
worker_object_alias("obj/monitor/stub.obj" "obj/run16/stub.obj")
worker_unit("obj/monitor/trace_view.obj" "${NTVDM_REPO}/src/ntmon-exe/trace_view.c" "${profile_49}")
worker_unit("obj/tests/native_capture.obj" "${NTVDM_REPO}/test/compat/native_capture_test.c" "${profile_69}")
worker_unit("obj/tests/capture_launcher.obj" "${NTVDM_REPO}/src/compat/private/launcher.c" "${binding_flags}")
worker_unit("obj/tests/capture_check.obj" "${NTVDM_REPO}/src/compat/private/launch_check.c" "${binding_flags}")
worker_link("native-capture-test.exe" "/nologo /subsystem:console /out:$out" "rpcrt4.lib ntdll.lib kernel32.lib user32.lib advapi32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/native_capture.obj" "obj/tests/capture_launcher.obj" "obj/tests/capture_check.obj"
    "obj/compat/launch_dispatch.obj" "common-base-srv-bindings.lib"
    "common-base-srv-transport.lib" "common-codec.lib")
worker_unit("obj/tests/monitor_session.obj" "${NTVDM_REPO}/test/integration/ntmon/monitor_session_test.c" "${profile_49}")
worker_link("monitor-session-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/monitor_session.obj")
worker_unit("obj/tests/session_lifecycle.obj" "${NTVDM_REPO}/test/ntvdm-exe/session/session_lifecycle_test.c" "${profile_49}")
worker_link("session-lifecycle-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/session_lifecycle.obj" "session.lib")
worker_unit("obj/tests/wow_shared_clock.obj" "${NTVDM_REPO}/test/compat/wow_shared_clock_test.c" "${profile_24}")
worker_link("wow-shared-clock-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/wow_shared_clock.obj")
worker_group("wow-compat-worker-contracts" "wow-shared-clock-test.exe" "base-dispatch-test.exe")
worker_unit("obj/tests/monitor_rpc_test.obj" "${NTVDM_REPO}/test/integration/monitor_rpc_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("monitor-rpc-test.exe" "/nologo /subsystem:console /opt:ref /out:$out /map:$out.map" "rpcrt4.lib kernel32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/monitor_rpc_test.obj" "obj/monitor/stub.obj" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_unit("obj/tests/worker_identity_version.obj" "${NTVDM_REPO}/test/integration/worker_identity_version_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("worker-identity-version-test.exe" "/nologo /subsystem:console /opt:ref /out:$out /map:$out.map" "rpcrt4.lib kernel32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/worker_identity_version.obj" "obj/monitor/stub.obj" "broker-transport.lib" "common-base-srv-transport.lib" "lib-process-launch.lib" "lib-handle.lib"
  DEPENDS "ntsrv.exe")
worker_unit("obj/tests/monitor_layout.obj" "${NTVDM_REPO}/test/ntmon-exe/monitor_layout_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("monitor-layout-test.exe" "/nologo /subsystem:console /opt:ref /out:$out /map:$out.map" "rpcrt4.lib kernel32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/monitor_layout.obj" "obj/monitor/trace_view.obj" "obj/monitor/stub.obj"
    "obj/common/rpc_memory_crt.obj" "obj/lib-win32/rpc/local_binding.obj")
worker_unit("obj/tests/monitor_live_view.obj" "${NTVDM_REPO}/test/integration/ntmon/monitor_live_view_test.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("monitor-live-view-test.exe" "/nologo /subsystem:console /opt:ref /out:$out /map:$out.map" "rpcrt4.lib kernel32.lib advapi32.lib legacy_stdio_definitions.lib gdi32.lib"
  INPUTS "obj/tests/monitor_live_view.obj" "obj/monitor/trace_view.obj" "obj/monitor/stub.obj" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_link("ntvdm.exe" "/nologo /LTCG /subsystem:console /opt:ref /out:$out /map:$out.map /def:generated/ntvdm-wow32-provider.def" "onecore.lib pathcch.lib winmm.lib shell32.lib comdlg32.lib ws2_32.lib version.lib comctl32.lib ole32.lib rpcrt4.lib kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/compat/rtl_status.obj" "worker-base.lib" "ntvdm-vm-frontend.lib" "frontend-base.lib" "lib-pipe.lib" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "obj/adapter-redir/mvdm_redirector_worker_copy.obj" "obj/compat/redirector_async.obj" "obj/compat/wow_gdi_alias.obj" "obj/compat/user_session.obj" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "obj/compat/launcher.obj" "common-base-srv-bindings.lib" "softpc-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "common-base-srv-transport.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "original-softpc-host-roots.lib" "obj/host/softpc-resource.res" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib"
  DEPENDS "generated/ntvdm-wow32-provider.def"
  TIB_CHECK)
worker_unit("obj/tests/keyba_observed.obj" "${NTVDM_REPO}/test/integration/observation/keyba_observed.c" "${profile_1}")
worker_unit("obj/tests/nt_event_observed.obj" "${NTVDM_REPO}/test/integration/observation/nt_event_observed.c" "${profile_14}")
worker_link("ntvdm-keyboard-observer.exe" "/nologo /subsystem:console /opt:ref /out:$out /map:$out.map /def:generated/ntvdm-wow32-provider.def" "rpcrt4.lib kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/keyba_observed.obj" "obj/tests/nt_event_observed.obj" "worker-base.lib" "ntvdm-vm-frontend.lib" "frontend-base.lib" "lib-pipe.lib" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "obj/adapter-redir/mvdm_redirector_worker_copy.obj" "obj/compat/redirector_async.obj" "obj/compat/wow_gdi_alias.obj" "obj/compat/user_session.obj" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "opennt-base-client.lib" "common-base-srv-bindings.lib" "softpc-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "common-base-srv-transport.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "original-softpc-host-roots.lib" "obj/host/softpc-resource.res" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib"
  DEPENDS "generated/ntvdm-wow32-provider.def"
  TIB_CHECK)
worker_unit("obj/tests/console_client_observed.obj" "${NTVDM_REPO}/test/integration/native-console/console_client_observed.c" "${profile_24}")
worker_unit("obj/tests/console_channel_observed.obj" "${NTVDM_REPO}/test/integration/native-console/console_channel_observed.c" "${profile_49}")
worker_link("ntvdm-console-wire-observer.exe" "/nologo /subsystem:console /opt:ref /out:$out /map:$out.map /def:generated/ntvdm-wow32-provider.def" "rpcrt4.lib kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/console_client_observed.obj" "worker-base.lib" "ntvdm-vm-frontend.lib" "frontend-base.lib" "lib-pipe.lib" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "obj/adapter-redir/mvdm_redirector_worker_copy.obj" "obj/compat/redirector_async.obj" "obj/compat/wow_gdi_alias.obj" "obj/compat/user_session.obj" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "opennt-base-client.lib" "common-base-srv-bindings.lib" "softpc-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "common-base-srv-transport.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "original-softpc-host-roots.lib" "obj/host/softpc-resource.res" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib"
  DEPENDS "generated/ntvdm-wow32-provider.def"
  TIB_CHECK)
worker_link("frontend-console-wire-observer.exe" "/nologo /subsystem:console /entry:wmainCRTStartup /opt:ref /out:$out /map:$out.map" "rpcrt4.lib ntdll.lib kernel32.lib shell32.lib user32.lib gdi32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/frontend/main.obj" "obj/frontend/session_arguments.obj" "obj/frontend/session_service.obj" "obj/frontend/frontend_session.obj" "frontend-window.lib" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/tests/console_channel_observed.obj" "base-rpc-client-core.lib" "obj/run16/stub.obj" "obj/compat/display.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib")
worker_unit("obj/worker/package_layout.obj" "${NTVDM_REPO}/src/ntvdm-exe/package_layout.c" "${profile_19}")

worker_unit("obj/adapter-softpc/guest_fs_instances.obj" "${NTVDM_REPO}/src/ntvdm-exe/softpc/guest_fs_instances.c" "/nologo /TC /c /MT /W4 /showIncludes /I \"${NTVDM_REPO}/src\" /O2")

worker_resource("obj/redir/vdmredir.res" "${NTVDM_REPO}/src/mvdm-host/vdmredir/vdmredir.rc" "/nologo /d PROD")
worker_archive("original-ccpu386.lib"
  "${ccpu_objects}")
worker_archive("original-softpc-bios.lib"
  "${bios_objects}")
worker_archive("original-softpc-keymouse.lib"
  "${keymouse_objects}")
worker_archive("original-softpc-system.lib"
  "${system_objects}")
worker_archive("original-softpc-disks.lib"
  "${disks_objects}")
worker_archive("original-softpc-support.lib"
  "${support_objects}")
worker_archive("original-softpc-video.lib"
  "${video_objects}")
worker_archive("original-softpc-cvidc.lib"
  "${cvidc_objects}" "obj/cvidc/vglob.obj")
worker_archive("original-softpc-comms.lib"
  "${comms_objects}")
worker_archive("original-softpc-dos.lib"
  "${dos_objects}")
worker_archive("original-mvdm-dem.lib"
  "${dem_objects}")
worker_archive("original-mvdm-command.lib"
  "${command_objects}")
worker_archive("original-mvdm-redir.lib"
  "${redir_objects}")
worker_archive("original-mvdm-xms.lib"
  "${xms_objects}")
worker_archive("original-mvdm-dpmi32.lib"
  "${dpmi_objects}")
worker_archive("original-mvdm-host-suballoc.lib"
  "${suballoc_objects}")
worker_archive("original-mvdm-host-oemuni.lib"
  "${oemuni_objects}")
worker_archive("original-softpc-base-trace.lib"
  "${debug_objects}")
worker_archive("original-softpc-host-roots.lib"
  "${host_objects}" "obj/host/ntvdm_entry.obj")
worker_archive("original-softpc-host-fixture-roots.lib"
  "${host_objects}")

worker_archive("softpc-bindings.lib"
  "obj/compat/guest_fs.obj" "obj/compat/pcm.obj"
  "obj/adapter-softpc/guest_fs_instances.obj"

  "obj/compat/guest_oem.obj" "obj/compat/guest_drive.obj" "obj/compat/guest_environment.obj" "obj/compat/console_file.obj" "obj/compat/pc_input.obj" "obj/compat/vga_text.obj"
  "obj/compat/guest_file_nt.obj"
  "obj/compat/vm_io.obj" "obj/adapter-softpc/mvdm_dpmi_binding.obj" "obj/compat/firmware.obj" "obj/adapter-softpc/mvdm_softpc_guest_memory.obj" "obj/compat/vm_notify.obj" "obj/compat/vm_bridge.obj" "obj/compat/vm_wake.obj" "obj/compat/vm_continuation.obj" "obj/compat/vm_input.obj" "obj/adapter-softpc/mvdm_vm_execute.obj" "obj/adapter-softpc/mvdm_vm_executor.obj" "obj/compat/vm_ingress.obj" "obj/adapter-softpc/mvdm_standalone_worker.obj" "obj/adapter-softpc/ntvdm_dos_observer.obj" "obj/adapter-softpc/task_observation.obj" "obj/compat/vga.obj" "obj/compat/ccpu_host.obj" "obj/compat/mouse.obj" "obj/adapter-softpc/v7_pointer_binding.obj" "obj/compat/mouse_binding.obj" "obj/compat/wow_page.obj" "obj/compat/wow_registry.obj" "obj/compat/lease.obj" "obj/compat/address.obj" "obj/compat/command_capture.obj" "obj/compat/termination.obj" "obj/compat/hard_error.obj" "obj/compat/arena.obj" "obj/compat/media.obj" "obj/compat/wow_start_glass.obj" "obj/compat/wait.obj" "obj/compat/keyboard.obj" "obj/compat/event_thread.obj" "obj/compat/worker_control.obj")
worker_archive("softpc-fixture-bindings.lib"
  "obj/compat/guest_fs.obj" "obj/compat/pcm.obj"

  "obj/compat/guest_file_nt.obj"
  "obj/compat/guest_oem.obj" "obj/compat/guest_drive.obj" "obj/compat/guest_environment.obj" "obj/compat/console_file.obj" "obj/compat/pc_input.obj" "obj/compat/vga_text.obj"
  "obj/compat/vm_io.obj" "obj/adapter-softpc/mvdm_dpmi_binding.obj" "obj/compat/firmware.obj" "obj/adapter-softpc/mvdm_softpc_guest_memory.obj" "obj/compat/vm_notify.obj" "obj/compat/vm_bridge.obj" "obj/compat/vm_wake.obj" "obj/compat/vm_continuation.obj" "obj/compat/vm_input.obj" "obj/adapter-softpc/mvdm_vm_execute.obj" "obj/adapter-softpc/mvdm_vm_executor.obj" "obj/compat/vm_ingress.obj" "obj/adapter-softpc/ntvdm_dos_observer.obj" "obj/adapter-softpc/task_observation.obj" "obj/compat/vga.obj" "obj/compat/ccpu_host.obj" "obj/compat/mouse.obj" "obj/adapter-softpc/v7_pointer_binding.obj" "obj/compat/mouse_binding.obj" "obj/compat/wow_page.obj" "obj/compat/wow_registry.obj" "obj/compat/lease.obj" "obj/compat/address.obj" "obj/compat/command_capture.obj" "obj/compat/termination.obj" "obj/compat/hard_error.obj" "obj/compat/arena.obj" "obj/compat/media.obj" "obj/compat/wow_start_glass.obj" "obj/compat/wait.obj" "obj/compat/keyboard.obj" "obj/compat/event_thread.obj" "obj/compat/worker_control.obj")
worker_archive("vdmredir-dll-bindings.lib"
  "${vdmredir_dll_objects}" "obj/compat/redirector_copy.obj" "obj/compat/redirector_remote.obj" "obj/compat/redirector_local.obj")

worker_archive("original-opennt-base-vdm.lib"
  "obj/compat/launch_worker.obj")

worker_archive("worker-shell.lib"
  "obj/worker/package_layout.obj" "obj/compat/launcher.obj")
worker_archive("session.lib"
  "obj/ntvdm/session/session.obj" "obj/compat/host_context.obj" "obj/compat/wow_worker_state.obj" "obj/compat/lease.obj" "obj/compat/user_session.obj" "obj/compat/mvdm_softpc_observation.obj")
worker_archive("wow-worker-bindings.lib"
  "obj/compat/wow_gdi_alias.obj" "obj/compat/user_session.obj")
worker_link("rtl-x86-fixture.exe" "/nologo /out:$out /map:$out.map" "kernel32.lib user32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/rtl_x86_fixture.obj" "obj/compat/rtl_status.obj"
    "obj/compat/guest_threads.obj" "obj/compat/host_context.obj" "lib-thread.lib")
worker_link("environment-projection-fixture.exe" "/nologo /out:$out" "kernel32.lib user32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/environment_projection_fixture.obj" "obj/compat/launcher.obj")
worker_archive("mvdm-softpc-effective-address.lib"
  "obj/compat/address.obj")

worker_archive("softpc-win32-bindings.lib"
  "obj/adapter-win32/console_client.obj" "obj/adapter-win32/worker_lifecycle.obj" "obj/adapter-win32/command_process_compat.obj" "obj/adapter-win32/wow_private_unavailable.obj" "obj/adapter-win32/wow_hard_error_dialog.obj" "obj/adapter-win32/wow_hard_error_decoder.obj" "obj/compat/guest_threads.obj" "obj/compat/display.obj" "obj/compat/console_win32.obj" "obj/compat/guest_file_nt.obj" "obj/compat/dib.obj" "obj/compat/text_io.obj" "obj/compat/console_window.obj" "obj/compat/vga.obj")

worker_archive("worker-command-bindings.lib"
  "obj/compat/command_vm_capture.obj" "obj/compat/guest_environment.obj" "obj/lib-win32/process-image/application_search.obj" "obj/compat/command_request.obj" "obj/compat/command_capture.obj" "obj/lib-win32/process-image/application.obj" "obj/adapter-basesrv/mvdm_command_binding.obj" "obj/compat/command.obj")
worker_archive("monitor-bindings.lib"
  "obj/compat/monitor.obj")
worker_archive("kernel-vdm-printer.lib"
  "obj/compat/monitor.obj")
worker_archive("debugger-bindings.lib"
  "obj/compat/dbg_registers.obj" ${debugger_objects} "obj/mvdm-debugger/register_exports.obj")

worker_group("original-softpc-candidate" "original-ccpu386.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-support.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-redir.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-softpc-host-roots.lib" "softpc-bindings.lib" "vdmredir-dll-bindings.lib" "worker-shell.lib" "worker-command-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj")
worker_group("product-programs" "run16.exe" "ntsrv.exe" "ntvdm.exe" "ntvwm.exe" "ntcon.exe" "ntmon.exe" "VDMREDIR.dll" "NTVDMD.DLL" "VJOY.DLL")
worker_unit("obj/tests/ccpu_halt_reset_test.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_halt_reset_test.c" "${profile_1} /std:c11")
worker_unit("obj/tests/ccpu_host_fixture_seams.obj" "${NTVDM_REPO}/test/support/ccpu_host_fixture_seams.c" "${profile_1}")
worker_unit("obj/tests/ccpu_bounded_execution_fixture_seams.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_bounded_execution_fixture_seams.c" "${profile_1}")
worker_unit("obj/tests/ccpu_monitor_boundary_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_monitor_boundary_fixture.c" "${profile_1}")
worker_link("ccpu-monitor-boundary-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_monitor_boundary_fixture.obj" "obj/host/nt_inthk.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_link("ccpu-halt-reset-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_halt_reset_test.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_unit("obj/tests/ccpu_throughput_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_throughput_fixture.c" "${profile_1}")
worker_link("ccpu-throughput-fixture.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_throughput_fixture.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_unit("obj/tests/ccpu_debug_match_test.obj" "${NTVDM_REPO}/test/mvdm-host/softpc.new/base/ccpu386/ccpu_debug_match_test.c" "${profile_1}")
worker_link("ccpu-debug-match-test.exe" "/nologo /machine:x86 /opt:ref /out:$out" "legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_debug_match_test.obj" "obj/ccpu/c_debug.obj")
worker_unit("obj/tests/dpmi_binding_test.obj" "${NTVDM_REPO}/test/ntvdm-exe/softpc/dpmi_binding_test.c"
  "/nologo /TC /c /MT /W4 /WX /showIncludes /I \"${NTVDM_REPO}/src\"")
worker_link("debug-register-binding-test.exe" "/nologo /machine:x86 /opt:ref /out:$out" "legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/dpmi_binding_test.obj" "obj/compat/dbg_registers.obj" "obj/adapter-softpc/mvdm_dpmi_binding.obj" "obj/compat/address.obj")
worker_unit("obj/tests/debugger_segment_notice_test.obj" "${NTVDM_REPO}/test/mvdm-host/dbgdll/segment-notice-test.c"
  "/I \"${NTVDM_REPO}/src/mvdm-host/dbgdll\" ${profile_1} /Di386 /DWIN_32 /DDEBUG")
worker_link("debugger-segment-notice-test.exe" "/nologo /machine:x86 /opt:ref /out:$out" "legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/debugger_segment_notice_test.obj" "obj/ntvdmd/segment.obj")
worker_unit("obj/tests/debugger_event_transport_test.obj" "${NTVDM_REPO}/test/integration/debugger/debugger_event_transport_test.c" "${profile_1}")
worker_link("debugger-event-transport-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/debugger_event_transport_test.obj")
worker_unit("obj/tests/debugger_module_event_test.obj" "${NTVDM_REPO}/test/integration/debugger/debugger_module_event_test.c" "${profile_1}")
worker_link("debugger-module-event-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/debugger_module_event_test.obj")
worker_unit("obj/tests/oem_command_uppercase_test.obj" "${NTVDM_REPO}/test/mvdm-host/dos/command/oem_command_uppercase_test.c" "${profile_1}")
worker_link("oem-command-uppercase-test.exe" "/nologo /machine:x86 /opt:ref /out:$out" "legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/oem_command_uppercase_test.obj")
worker_unit("obj/tests/debugger_worker_module_observer.obj" "${NTVDM_REPO}/test/integration/observation/debugger_worker_module_observer.c" "${profile_1}")
worker_link("debugger-worker-module-observer.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/debugger_worker_module_observer.obj")
worker_unit("obj/tests/s44_bop_vdd.obj" "${NTVDM_REPO}/test/integration/vdd/s44_test_vdd.c" "${profile_70}")
worker_unit("obj/tests/s44_entry_hook_vdd.obj" "${NTVDM_REPO}/test/integration/vdd/s44_test_vdd.c" "${profile_71}")
worker_unit("obj/tests/s44_memory_vdd.obj" "${NTVDM_REPO}/test/integration/vdd/s44_test_vdd.c" "${profile_72}")
worker_unit("obj/tests/s44_terminate_vdd.obj" "${NTVDM_REPO}/test/integration/vdd/s44_test_vdd.c" "${profile_73}")
worker_link("s44-bop-vdd.dll" "/nologo /dll /machine:x86 /entry:VDDInitialize@12 /export:VDDInitialize=_VDDInitialize@12 /export:S44BOPInit=_S44BOPInit@0 /export:S44BOPDispatch=_S44BOPDispatch@0 /out:$out" "kernel32.lib user32.lib"
  INPUTS "obj/tests/s44_bop_vdd.obj" "ntvdm.lib" "common-root.lib")
worker_link("s44-entry-hook-vdd.dll" "/nologo /dll /machine:x86 /entry:VDDInitialize@12 /export:VDDInitialize=_VDDInitialize@12 /export:S44BOPInit=_S44BOPInit@0 /export:S44BOPDispatch=_S44BOPDispatch@0 /out:$out" "kernel32.lib user32.lib"
  INPUTS "obj/tests/s44_entry_hook_vdd.obj" "ntvdm.lib" "common-root.lib")
worker_link("s44-memory-vdd.dll" "/nologo /dll /machine:x86 /entry:VDDInitialize@12 /export:VDDInitialize=_VDDInitialize@12 /export:S44BOPInit=_S44BOPInit@0 /export:S44BOPDispatch=_S44BOPDispatch@0 /out:$out" "kernel32.lib user32.lib"
  INPUTS "obj/tests/s44_memory_vdd.obj" "ntvdm.lib" "common-root.lib")
worker_link("s44-terminate-vdd.dll" "/nologo /dll /machine:x86 /entry:VDDInitialize@12 /export:VDDInitialize=_VDDInitialize@12 /export:S44BOPInit=_S44BOPInit@0 /export:S44BOPDispatch=_S44BOPDispatch@0 /out:$out" "kernel32.lib user32.lib"
  INPUTS "obj/tests/s44_terminate_vdd.obj" "ntvdm.lib" "common-root.lib")
worker_unit("obj/tests/ntvdm_export_live_vdd.obj" "${NTVDM_REPO}/test/integration/vdd/ntvdm_export_live_vdd.c" "${profile_1}")
worker_link("ntvdm-export-live-vdd.dll" "/nologo /dll /machine:x86 /entry:VDDInitialize@12 /export:VDDInitialize=_VDDInitialize@12 /out:$out" "kernel32.lib"
  INPUTS "obj/tests/ntvdm_export_live_vdd.obj" "ntvdm.lib" "common-root.lib")
worker_group("debugger-event-tests" "debugger-event-transport-test.exe" "debugger-module-event-test.exe" "debugger-worker-module-observer.exe")
worker_group("dpmi-debug-tests" "ccpu-debug-match-test.exe" "debug-register-binding-test.exe" "debugger-event-transport-test.exe" "debugger-module-event-test.exe" "ccpu-halt-reset-test.exe")
worker_unit("obj/tests/ccpu_thread_lifecycle_test.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_thread_lifecycle_test.c" "${profile_1}")
worker_link("ccpu-thread-lifecycle-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_thread_lifecycle_test.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "obj/compat/user_session.obj" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_unit("obj/tests/original_external_memory_test.obj" "${NTVDM_REPO}/test/integration/ccpu/original_external_memory_test.c" "${profile_1}")
worker_link("original-external-memory-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/original_external_memory_test.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
set(ccpu_memory_inputs "obj/tests/ccpu_bounded_execution_fixture_seams.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_unit("obj/tests/ccpu_bounded_execution_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_bounded_execution_fixture.c" "${profile_1} /std:c11 /Dmain=ccpu_high_linear_page")
worker_unit("obj/tests/ccpu_bios_access_test.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_bios_access_test.c" "${profile_1} /Dmain=ccpu_bios_access")
worker_unit("obj/tests/ccpu_memory_suite.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_memory_suite.c" "${profile_1}")
worker_link("ccpu-memory-suite.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_memory_suite.obj" "obj/tests/ccpu_bounded_execution_fixture.obj"
    "obj/tests/ccpu_bios_access_test.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/ccpu_bit_matrix_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_bounded_execution_fixture.c" "${profile_74}")
worker_link("ccpu-bit-matrix-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_bit_matrix_fixture.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/ccpu_bit_fault_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_bit_fault_fixture.c" "${profile_1}")
worker_link("ccpu-bit-fault-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_bit_fault_fixture.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/ccpu_x87_span_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_x87_span_fixture.c" "${profile_1}")
worker_link("ccpu-x87-span-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_x87_span_fixture.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/ccpu_x87_page_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_x87_page_fixture.c" "${profile_1}")
worker_link("ccpu-x87-page-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_x87_page_fixture.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/ccpu_bit_memory_oracle.obj" "${NTVDM_REPO}/test/integration/observation/ccpu_bit_memory_oracle.c" "${profile_1}")
worker_link("ccpu-bit-native-oracle.exe" "/nologo /out:$out" "kernel32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_bit_memory_oracle.obj")
worker_unit("obj/tests/ccpu_far_exception_fixture.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_far_exception_fixture.c" "${profile_1}")
worker_link("ccpu-far-exception-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_far_exception_fixture.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/ccpu_stack_transition_test.obj" "${NTVDM_REPO}/test/mvdm-host/softpc.new/base/ccpu386/ccpu_stack_transition_test.c" "${profile_1}")
worker_link("ccpu-stack-transition-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_stack_transition_test.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/ccpu_fist64_test.obj" "${NTVDM_REPO}/test/integration/ccpu/ccpu_fist64_test.c" "${profile_1}")
worker_link("ccpu-fist64-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu_fist64_test.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/keyboard_controller_pic_test.obj" "${NTVDM_REPO}/test/integration/ccpu/keyboard_controller_pic_test.c" "${profile_1}")
worker_link("keyboard-controller-pic-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/keyboard_controller_pic_test.obj" ${ccpu_memory_inputs})
worker_unit("obj/tests/pic_reset_eoi_test.obj" "${NTVDM_REPO}/test/integration/ccpu/pic_reset_eoi_test.c" "${profile_1}")
worker_link("pic-reset-eoi-test.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/pic_reset_eoi_test.obj" ${ccpu_memory_inputs})
worker_link("cpu40-descriptor-domain-fixture.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/cpu40_descriptor_domain_fixture.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_link("cvidc-vector-binding-fixture.exe" "/nologo /force:multiple /map:$out.map /out:$out" "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/cvidc_vector_binding_fixture.obj" "obj/tests/cvidc_sas_fixture.obj" "obj/tests/ccpu_host_fixture_seams.obj" "worker-base.lib" "worker-shell.lib" "worker-command-bindings.lib" "original-softpc-host-fixture-roots.lib" "original-softpc-support.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-opennt-base-vdm.lib" "softpc-fixture-bindings.lib" "vdmredir-dll-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj" "original-ccpu386.lib" "obj/host/softpc-resource.res" "obj/compat/vm_text.obj" "obj/compat/display.obj" "common-native-hook-installer.lib" "common-native-hook-context.lib" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/worker/stub.obj" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "common-console.lib" "lib-process-launch.lib" "lib-crt-compat.lib" "compat-worker-thread.lib" "lib-thread.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "lib-handle.lib")
worker_link("x87-layout-fixture.exe" "/nologo /out:$out" "kernel32.lib user32.lib ntdll.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/x87_layout_fixture.obj")
worker_link("VDMREDIR.dll" "/alternatename:_setAX@4=setAX /alternatename:_setES@4=setES /nologo /dll /entry:mvdm_vdmredir_dll_entry@12 /alternatename:_call_ica_hw_interrupt@12=call_ica_hw_interrupt /def:${NTVDM_REPO}/src/mvdm-host/vdmredir/daytona/vdmredir.def /implib:$out.lib /out:$out /map:$out.map" "kernel32.lib advapi32.lib netapi32.lib rpcrt4.lib ntdll.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS ${redir_objects} "obj/redir/vdmredir.res" "ntvdm.lib" "vdmredir-dll-bindings.lib")
worker_link("original-softpc-forced-closure.dll" "/nologo /dll /noentry /force:unresolved /force:multiple /out:$out /implib:$out.lib /wholearchive:original-ccpu386.lib /wholearchive:original-softpc-bios.lib /wholearchive:original-softpc-keymouse.lib /wholearchive:original-softpc-system.lib /wholearchive:original-softpc-disks.lib /wholearchive:original-softpc-support.lib /wholearchive:original-softpc-video.lib /wholearchive:original-softpc-cvidc.lib /wholearchive:original-softpc-comms.lib /wholearchive:original-softpc-dos.lib /wholearchive:original-mvdm-dem.lib /wholearchive:original-mvdm-command.lib /wholearchive:original-mvdm-xms.lib /wholearchive:original-mvdm-dpmi32.lib /wholearchive:original-mvdm-host-suballoc.lib /wholearchive:original-mvdm-host-oemuni.lib /wholearchive:original-softpc-base-trace.lib /wholearchive:original-softpc-host-roots.lib /wholearchive:softpc-bindings.lib /wholearchive:softpc-win32-bindings.lib worker-base.lib /wholearchive:monitor-bindings.lib /wholearchive:debugger-bindings.lib /wholearchive:session.lib /wholearchive:mvdm-softpc-effective-address.lib obj/compat/ccpu_host.obj kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib" ""
  INPUTS "original-ccpu386.lib" "original-softpc-bios.lib" "original-softpc-keymouse.lib" "original-softpc-system.lib" "original-softpc-disks.lib" "original-softpc-support.lib" "original-softpc-video.lib" "original-softpc-cvidc.lib" "original-softpc-comms.lib" "original-softpc-dos.lib" "original-mvdm-dem.lib" "original-mvdm-command.lib" "original-mvdm-xms.lib" "original-mvdm-dpmi32.lib" "original-mvdm-host-suballoc.lib" "original-mvdm-host-oemuni.lib" "original-softpc-base-trace.lib" "original-softpc-host-roots.lib" "softpc-bindings.lib" "worker-shell.lib" "worker-command-bindings.lib" "softpc-win32-bindings.lib" "monitor-bindings.lib" "kernel-vdm-printer.lib" "debugger-bindings.lib" "session.lib" "mvdm-softpc-effective-address.lib" "obj/compat/ccpu_host.obj"
  NO_LINK_INPUTS)
worker_group("ntcon-source-closure" "obj/frontend/main.obj" "obj/frontend/session_arguments.obj" "obj/frontend/session_service.obj" "obj/frontend/frontend_session.obj" "frontend-window.lib" "obj/frontend/console_frontend.obj" "frontend-base.lib" "obj/frontend/console_channel.obj" "obj/compat/guest_threads.obj" "base-rpc-client-core.lib" "obj/run16/stub.obj" "obj/compat/display.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib")
worker_group("ntmon-source-closure" "obj/monitor/main.obj" "obj/monitor/trace_view.obj" "obj/monitor/stub.obj" "common-base-srv-transport.lib" "common-rpc.lib" "lib-rpc.lib")
worker_group("run16-source-closure" "obj/run16/entry.obj" "obj/lib-win32/process-image/application.obj" "obj/lib-win32/process-image/application_search.obj" "obj/run16/image_classification.obj" "obj/common/native_image.obj" "obj/run16/launch_options.obj" "obj/run16/frontend_scope.obj" "frontend-client.lib" "obj/compat/guest_threads.obj" "base-rpc-client-core.lib" "base-rpc-client-launch.lib" "obj/run16/stub.obj" "opennt-base-client.lib" "common-base-srv-bindings.lib" "common-base-srv-transport.lib" "common-native-hook-context.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "lib-process-hook.lib" "lib-file.lib" "lib-process-image.lib" "ntcon.exe")
worker_group("ntsrv-source-closure" "obj/basesrv/entry.obj" "obj/basesrv/stub.obj" "obj/compat/guest_threads.obj" "opennt-base-server.lib" "opennt-base-bindings.lib" "common-base-srv-bindings.lib" "broker-transport.lib" "common-base-srv-transport.lib" "common-root.lib" "common-rpc.lib" "lib-rpc.lib" "lib-pipe.lib" "lib-process-observation.lib" "lib-file.lib" "common-codec.lib" "lib-process-observation.lib" "lib-process-launch.lib" "lib-handle.lib")

worker_unit("obj/tests/package_rpc_client.obj" "${NTVDM_REPO}/test/integration/broker/ntsrv_idle_client.c" "${profile_49}" "obj/basesrv/service.h")
worker_link("package-rpc-client.exe" "/nologo /subsystem:console /opt:ref /out:$out /map:$out.map" "rpcrt4.lib kernel32.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/package_rpc_client.obj" "obj/monitor/stub.obj" "broker-transport.lib" "common-base-srv-transport.lib" "lib-rpc.lib" "lib-process-launch.lib" "lib-handle.lib")
worker_group("package-rpc-client" "package-rpc-client.exe")

worker_unit("obj/tests/shadow_registry_overlay.obj" "${NTVDM_REPO}/test/integration/t461_registry_overlay_fixture.c" "${profile_49}")
worker_link("shadow-registry-overlay-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib advapi32.lib ntdll.lib user32.lib"
  INPUTS "obj/tests/shadow_registry_overlay.obj")
worker_unit("obj/tests/ntioapi_completion.obj" "${NTVDM_REPO}/test/compat/ntioapi_completion_test.c" "${profile_49}")
worker_link("ntioapi-completion-test.exe" "/nologo /out:$out" "libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib ntdll.lib"
  INPUTS "obj/tests/ntioapi_completion.obj")
worker_group("compat-worker-units" "console-bitmap-test.exe" "guest-environment-test.exe"
  "keyboard-origin-test.exe" "ntioapi-completion-test.exe" "common-system-root-test.exe" "v7-pointer-test.exe")
