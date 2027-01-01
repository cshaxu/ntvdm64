# Shared actual worker inputs for combined native WOW lifecycle fixtures.
set(lifecycle_worker_inputs
  obj/worker/stub.obj obj/compat/wow_gdi_alias.obj
  obj/compat/user_session.obj
  obj/compat/lease.obj obj/ntvdm/session/session.obj
  obj/host/softpc-resource.res
  worker-base.lib
  ntvdm-vm-frontend.lib
  frontend-base.lib
  common-base-srv-client-core.lib
  common-base-srv-client-launch.lib
  common-root.lib
  common-rpc.lib
  lib-rpc.lib
  common-native-hook-installer.lib
  common-native-hook-context.lib
  lib-process-launch.lib
  lib-process-hook.lib
  lib-process-image.lib
  lib-handle.lib
  lib-file.lib
  lib-crt-compat.lib
  compat-worker-thread.lib
  lib-thread.lib
  lib-pipe.lib
  lib-process-observation.lib
  common-codec.lib
  common-console.lib
  base-srv-client.lib
  base-srv-bindings.lib
  common-base-srv-bindings.lib
  broker-transport.lib
  common-base-srv-transport.lib
  worker-shell.lib
  worker-command-bindings.lib
  original-softpc-host-fixture-roots.lib
  original-softpc-support.lib
  original-softpc-bios.lib
  original-softpc-keymouse.lib
  original-softpc-system.lib
  original-softpc-disks.lib
  original-softpc-video.lib
  original-softpc-cvidc.lib
  original-softpc-comms.lib
  original-softpc-dos.lib
  original-mvdm-dem.lib
  original-mvdm-command.lib
  original-mvdm-xms.lib
  original-mvdm-dpmi32.lib
  original-mvdm-host-suballoc.lib
  original-mvdm-host-oemuni.lib
  original-softpc-base-trace.lib
  original-base-vdm.lib

  softpc-fixture-bindings.lib
  vdmredir-dll-bindings.lib
  softpc-win32-bindings.lib
  monitor-bindings.lib
  kernel-vdm-printer.lib
  debugger-bindings.lib
  obj/compat/package_load.obj "$<TARGET_FILE:lib-base>" "$<TARGET_FILE:lib-base-core>"
  session.lib
  mvdm-softpc-effective-address.lib
  obj/compat/ccpu_host.obj

  original-ccpu386.lib
)
get_target_property(page_flags unit_obj_compat_wow_page_obj COMPILE_FLAGS)
worker_unit("obj/tests/lifecycle/page-real.obj"
  "${NTVDM_REPO}/test/compat/wow/mvdm_softpc_wow_page_domain_access.c" "${page_flags}")
list(APPEND lifecycle_worker_inputs obj/tests/lifecycle/page-real.obj)
worker_paths(paths ${lifecycle_worker_inputs})
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/lifecycle-real-inputs.txt" CONTENT "$<JOIN:${paths},\n>\n")
worker_group(wow-lifecycle-real-inputs ${lifecycle_worker_inputs})
