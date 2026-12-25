# Shared declarations only. Each image retains its own compile flags and link inputs.
family_unit("obj/broker-transport/rpc_scope.obj" "${NTVDM_REPO}/src/common/base-srv/scope.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_archive("common-base-srv-transport.lib"
  "obj/broker-transport/rpc_scope.obj")
family_unit("obj/common/rpc_memory_crt.obj" "${NTVDM_REPO}/src/common/rpc/memory_crt.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/common/management.obj" "${NTVDM_REPO}/src/common/rpc/management.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
family_unit("obj/common/interface_query.obj" "${NTVDM_REPO}/src/common/rpc/interface_query.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h" "obj/basesrv/rpc_management.h")
family_unit("obj/common/rpc_management_stub.obj" "obj/basesrv/rpc_management_c.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h" "obj/basesrv/rpc_management.h")
family_archive("common-rpc.lib"
  "obj/common/rpc_memory_crt.obj" "obj/common/management.obj" "obj/common/interface_query.obj" "obj/common/rpc_management_stub.obj")
family_win32(rpc)
if(NOT NTVDM_COMPONENT STREQUAL "monitor")
  family_unit("obj/common/native_image.obj" "${NTVDM_REPO}/src/lib-win32/process-image/native_image.c" "")
  family_unit("obj/opennt-base-bindings/command.obj" "${NTVDM_REPO}/src/common/base-srv/base_command.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
  family_win32(pipe)
  family_win32(process-observation)
  family_win32(file)
  family_unit("obj/common/native_launch.obj" "${NTVDM_REPO}/src/common/codec/native_launch.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
  family_archive("common-codec.lib"
    "obj/common/native_launch.obj")
  family_unit("obj/common/console_client.obj" "${NTVDM_REPO}/src/compat/console/transport.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
  family_archive("common-console.lib"
    "obj/common/console_client.obj")
endif()
if(NTVDM_COMPONENT MATCHES "^(frontend|launcher|worker)$")
  family_unit("obj/run16/rpc_client_core.obj" "${NTVDM_REPO}/src/common/base-srv/base_rpc_client_core.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
  family_unit("obj/common/native_command.obj" "${NTVDM_REPO}/src/common/base-srv/native_command.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
  family_unit("obj/common/worker_control.obj" "${NTVDM_REPO}/src/common/base-srv/worker_control.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
  family_unit("obj/common/frontend_rpc_client.obj" "${NTVDM_REPO}/src/common/base-srv/frontend_client.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
  family_archive("common-base-srv-client-core.lib"
    "obj/run16/rpc_client_core.obj" "obj/common/frontend_rpc_client.obj"
    "obj/common/native_command.obj" "obj/common/worker_control.obj")
  family_unit("obj/run16/stub.obj" "obj/basesrv/service_c.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
endif()
if(NTVDM_COMPONENT MATCHES "^(launcher|worker|service)$")
  family_unit("obj/common/system_root.obj" "${NTVDM_REPO}/src/compat/guest-fs/roots.c" "${family_flags} /std:c11 /I \"${NTVDM_REPO}/src\" /O2")
  family_archive("common-root.lib"
    "obj/common/system_root.obj")
endif()
if(NTVDM_COMPONENT MATCHES "^(launcher|worker)$")
  family_unit("obj/common/native-hook/context.obj" "${NTVDM_REPO}/src/common/native-hook/context.c" "${native_flags} /std:c11 /O2 /Gy /we4013 /DWIN32_LEAN_AND_MEAN /O2" "obj/basesrv/service.h")
  family_unit("obj/common/native-hook/packet.obj" "${NTVDM_REPO}/src/common/native-hook/packet.c" "${native_flags} /we4013 /O2" "obj/basesrv/service.h")
  family_archive("common-native-hook-context.lib"
    "obj/common/native-hook/context.obj" "obj/common/native-hook/packet.obj")
  family_win32(process-hook)
  family_win32(process-image)
endif()
