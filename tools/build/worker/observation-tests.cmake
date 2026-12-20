# Reuse the configured CCPU fixture providers; tests select no historical graph.
worker_unit("obj/tests/dem_declarations.obj"
  "${NTVDM_REPO}/test/mvdm-host/dos/dem/dem_declarations_test.c"
  "${profile_8} /std:c11")
add_custom_target(dem-declarations DEPENDS "${CMAKE_BINARY_DIR}/obj/tests/dem_declarations.obj")
worker_unit("obj/tests/command_redirection_fixture.obj"
  "${NTVDM_REPO}/test/integration/t290_s3_cmdredir_fixture.c"
  "${profile_1} /I\"${NTVDM_REPO}/src/mvdm-host/dos/command\"")
worker_link("command-redirection-fixture.exe" "/nologo /out:$out /map:$out.map"
  "kernel32.lib" INPUTS "obj/tests/command_redirection_fixture.obj"
  "obj/command/cmdredir.obj" "obj/compat/guest_memory_lease.obj"
  "obj/ntvdm/session/session.obj" "obj/compat/host_context.obj")
add_custom_target(command-redirection DEPENDS "${CMAKE_BINARY_DIR}/command-redirection-fixture.exe")
worker_unit("obj/tests/command_initialization_fixture.obj"
  "${NTVDM_REPO}/test/mvdm-host/dos/command/command_initialization_fixture.c"
  "${profile_1} /I\"${NTVDM_REPO}/src/mvdm-host/dos/command\"")
worker_link("command-initialization-fixture.exe" "/nologo /out:$out /map:$out.map"
  "kernel32.lib" INPUTS "obj/tests/command_initialization_fixture.obj"
  "obj/command/cmd.obj" "obj/command/cmddata.obj")
add_custom_target(command-initialization DEPENDS "${CMAKE_BINARY_DIR}/command-initialization-fixture.exe")
ntvdm_source_projection(ems.inc "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_emm.c"
  "int host_initialise_EM(short size)" "long host_allocate_storage(int no_bytes)" "" TRUE)
worker_unit("obj/tests/ems-rollback.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc.new/host/src/ems_rollback_test.c"
  "/nologo /W4 /MT /TC /I\"${CMAKE_BINARY_DIR}\"" "ems.inc")
worker_link("ems-rollback.exe" "/nologo /out:$out" "kernel32.lib" INPUTS "obj/tests/ems-rollback.obj")
worker_group(ems-rollback "ems-rollback.exe")

worker_unit("obj/tests/sound_dma_physical_fixture.obj"
  "${NTVDM_REPO}/test/integration/audio/sound_dma_physical_fixture.c" "${profile_1} /I\"${NTVDM_REPO}/src/lib-nxvm\" /I\"${NTVDM_REPO}/src\" /std:c11")
worker_unit("obj/tests/sound_dma_production.obj"
  "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_sbdsp.c" "${profile_1} /FI\"${NTVDM_REPO}/test/integration/audio/sound_dma_boundary.h\"")
worker_link("sound-dma-physical.exe" "/nologo /OPT:REF /force:multiple /out:$out /map:$out.map"
  "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib shell32.lib ole32.lib"
  INPUTS "obj/tests/sound_dma_physical_fixture.obj" "obj/tests/sound_dma_production.obj" "obj/compat/sb_pcm.obj"
    "obj/host/stubs.obj" ${ccpu_memory_inputs})
add_custom_target(sound-dma-physical DEPENDS "${CMAKE_BINARY_DIR}/sound-dma-physical.exe")
worker_unit("obj/tests/sound_midi_fixture.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc.new/host/src/sound_midi_fixture.c" "${profile_1} /Gy /I\"${NTVDM_REPO}/src\"")
worker_link("sound-midi.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
  "kernel32.lib user32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/sound_midi_fixture.obj")
worker_unit("obj/tests/pit2-gate.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc.new/base/system/pit2_gate_fixture.c" "/nologo /MT /W4")
worker_link("pit2-gate.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
  "kernel32.lib user32.lib" INPUTS "obj/tests/pit2-gate.obj" "obj/system/timer.obj" "obj/keymouse/ppi.obj")
worker_group(pit2-gate "pit2-gate.exe")
add_custom_target(sound-midi DEPENDS "${CMAKE_BINARY_DIR}/sound-midi.exe")
worker_unit("obj/tests/fm-service.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc.new/host/src/nt_sbfm_test.c"
  "/nologo /MT /W4 /I\"${NTVDM_REPO}/src/mvdm-host/softpc.new/host/inc\" /I\"${NTVDM_REPO}/src/mvdm-host/softpc.new/base/inc\"")
worker_link("fm_service_fixture.exe" "/nologo /out:$out" "kernel32.lib"
  INPUTS "obj/tests/fm-service.obj" "obj/host/nt_sbfm.obj" "obj/compat/vdm_control.obj")
worker_group(fm_service_fixture "fm_service_fixture.exe")
worker_unit("obj/tests/dem_directory_reset_test.obj"
  "${NTVDM_REPO}/test/integration/dem_directory_reset_test.c" "${profile_8} /Gy")
worker_link("dem-directory-reset-test.exe"
  "/nologo /OPT:REF /force:multiple /alternatename:_call_ica_hw_interrupt@12=_mvdm_public_ica_interrupt@12 /out:$out /map:$out.map"
  "kernel32.lib ntdll.lib user32.lib gdi32.lib advapi32.lib rpcrt4.lib shell32.lib ole32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/dem_directory_reset_test.obj" ${ccpu_memory_inputs})

set(redirector_profile "/nologo /TC /c /MT /W4 /DNTVDM /DCPU_40_STYLE /DCCPU /DWIN_32 /DVDMREDIR_DLL /I\"${NTVDM_REPO}/src\" /I\"${NTVDM_REPO}/src/compat/include\" /I\"${NTVDM_REPO}/src/ntvdm-exe/softpc/include\" /FI\"${NTVDM_REPO}/test/compat/redirector_oem_fixture_binding.h\"")
set(redirector_fixture)
foreach(source IN ITEMS
    src/ntvdm-exe/softpc/mvdm_softpc_guest_memory.c
    src/compat/mvdm_redirector_guest_copy.c src/compat/guest_location.c
    src/ntvdm-exe/session/session.c src/compat/host_context.c
    src/compat/guest_memory_lease.c)
  get_filename_component(stem "${source}" NAME_WE)
  set(object "obj/tests/redirector/${stem}.obj")
  worker_unit("${object}" "${NTVDM_REPO}/${source}" "${redirector_profile}")
  list(APPEND redirector_fixture "${object}")
endforeach()
worker_unit("obj/tests/redirector/coordination.obj"
  "${CMAKE_BINARY_DIR}/guest-memory-coordination-core.c" "${redirector_profile}")
list(APPEND redirector_fixture "obj/tests/redirector/coordination.obj")
set(redirector_system "kernel32.lib ntdll.lib netapi32.lib user32.lib gdi32.lib advapi32.lib rpcrt4.lib shell32.lib legacy_stdio_definitions.lib")
worker_unit("obj/tests/redirector/providers.obj"
  "${NTVDM_REPO}/test/integration/redirector/redirector_netapi_provider_test.c" "${redirector_profile}")
worker_unit("obj/tests/redirector/async.obj"
  "${NTVDM_REPO}/src/compat/mvdm_redirector_async.c" "${redirector_profile}")
worker_unit("obj/tests/redirector/vrnetapi.obj"
  "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrnetapi.c"
  "${profile_10} /Gy /FI\"${NTVDM_REPO}/test/integration/redirector/redirector_netapi_fixture_binding.h\"")
worker_unit("obj/tests/redirector/vrnmpipe.obj"
  "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrnmpipe.c"
  "${profile_10} /Gy /DMVDM_REDIRECTOR_WORKER_EXPORTS")
worker_link("redirector-netapi-provider-test.exe"
  "/nologo /OPT:REF /force:multiple /alternatename:_call_ica_hw_interrupt@12=_mvdm_public_ica_interrupt@12 /alternatename:_setAX@4=_ntvdm_debug_setAX@4 /alternatename:_setES@4=_ntvdm_debug_setES@4 /out:$out /map:$out.map"
  "${redirector_system} ole32.lib" INPUTS ${redirector_fixture}
  "obj/tests/redirector/providers.obj" "obj/tests/redirector/async.obj"
  "obj/mvdm-debugger/register_exports.obj"
  "obj/tests/redirector/vrnetapi.obj" "obj/tests/redirector/vrnmpipe.obj"
  "original-mvdm-redir.lib" ${ccpu_memory_inputs} "obj/compat/local_rap.obj"
  "original-opennt-netlib.lib" "original-opennt-xactsrv.lib")
add_custom_target(redirector-providers DEPENDS "${CMAKE_BINARY_DIR}/redirector-netapi-provider-test.exe")
set(console_fixture ${ccpu_memory_inputs})
list(REMOVE_ITEM console_fixture "obj/tests/ccpu_bounded_execution_fixture_seams.obj")
string(REPLACE " legacy_stdio_definitions.lib" "" console_system "${redirector_system}")
worker_unit("obj/tests/console_input_contract_fixture.obj"
  "${NTVDM_REPO}/test/integration/console_input_contract_fixture.c" "${profile_1}")
worker_link("console-input-contract.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
  "${console_system}" INPUTS "obj/tests/console_input_contract_fixture.obj" ${console_fixture})
add_custom_target(console-contracts DEPENDS "${CMAKE_BINARY_DIR}/console-input-contract.exe")
foreach(pair IN ITEMS "softpc-delay-heartbeat|softpc_delay_heartbeat_fixture|nt_timer"
    "softpc-ica-lock|softpc_ica_lock_fixture|nt_eoi")
  string(REPLACE "|" ";" parts "${pair}")
  list(GET parts 0 name)
  list(GET parts 1 source)
  list(GET parts 2 original)
  worker_unit("obj/tests/${source}.obj" "${NTVDM_REPO}/test/mvdm-host/softpc.new/host/src/${source}.c" "${profile_1}")
  worker_link("${name}.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
    "kernel32.lib ntdll.lib" INPUTS "obj/tests/${source}.obj" "obj/host/${original}.obj")
endforeach()
add_custom_target(host-thread-boundaries DEPENDS "${CMAKE_BINARY_DIR}/softpc-delay-heartbeat.exe"
  "${CMAKE_BINARY_DIR}/softpc-ica-lock.exe")
set(callback_profile "/I\"${NTVDM_REPO}/src/mvdm-host/wow32\" /I\"${NTVDM_REPO}/tools/build/wow32/include\" ${profile_1} /I\"${NTVDM_REPO}/src/wow32-dll/include\" /I\"${NTVDM_REPO}/src/non-mvdm/public/internal/termsrv/inc\" /DWOW_ORIGINAL_THUNK_BUILD /Gy")
set(callback_objects)
foreach(source IN ITEMS t335_s3_original_callback_ccpu_fixture t335_s3_wcall16_unreachable_seams t335_s3_callback_test_boundary)
  set(extra)
  if(source STREQUAL "t335_s3_wcall16_unreachable_seams")
    set(extra /Gz)
  endif()
  worker_unit("obj/tests/callback/${source}.obj" "${NTVDM_REPO}/test/integration/wow-callback/${source}.c" "${callback_profile} ${extra}")
  list(APPEND callback_objects "obj/tests/callback/${source}.obj")
endforeach()
worker_unit("obj/tests/callback/wcall16.obj" "${NTVDM_REPO}/src/mvdm-host/wow32/wcall16.c" "${callback_profile} /Gz")
list(APPEND callback_objects "obj/tests/callback/wcall16.obj")
worker_unit("obj/tests/callback/lease.obj" "${NTVDM_REPO}/src/compat/wow_callback_frame_lease.c" "${callback_profile}")
list(APPEND callback_objects "obj/tests/callback/lease.obj")
set(callback_providers ${ccpu_memory_inputs})
set(callback_aliases)
foreach(symbol IN ITEMS getCS getIP getSS getSP getAX getBX getBP getSI getDI setSP setIP setSS)
  string(APPEND callback_aliases " /alternatename:_${symbol}=_c_${symbol}")
endforeach()
# The shared CCPU fixture already selects bounded seams before host archives.
# Preserve that fixture link policy; it is not a production link profile.
worker_link("original-callback-ccpu.exe" "/nologo /OPT:REF /force:multiple /alternatename:_CallBack16@16=_wow_original_CallBack16@16 ${callback_aliases} /out:$out /map:$out.map"
  "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib shell32.lib ole32.lib"
  INPUTS ${callback_objects} ${callback_providers})
add_custom_target(ccpu-callback DEPENDS "${CMAKE_BINARY_DIR}/original-callback-ccpu.exe"
  "${CMAKE_BINARY_DIR}/ccpu-memory-suite.exe")
add_custom_target(command-launch DEPENDS "${CMAKE_BINARY_DIR}/ntvdm-command-launch-test.exe")

worker_group(dem-directory-reset "dem-directory-reset-test.exe")
# The fixture uses the same header/profile owner as its actual painter objects.
get_target_property(planar_flags unit_obj_host_nt_ega_obj COMPILE_FLAGS)
string(REPLACE "/D_NO_CRT_STDIO_INLINE" "" planar_flags "${planar_flags}")
worker_unit("obj/tests/planar_painter_object_fixture.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc.new/host/src/planar_painter_object_fixture.c" "${planar_flags}")
worker_link("planar-object.exe" "/nologo /opt:ref /out:$out /map:$out.map"
  "kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/planar_painter_object_fixture.obj" "obj/host/nt_cga.obj"
    "obj/host/nt_ega.obj" "obj/host/nt_munge.obj")
worker_group(planar-painter "planar-object.exe")

# Redirector contracts reuse each selected production translation-unit profile.
get_target_property(remote_flags unit_obj_redir_vrremote_obj COMPILE_FLAGS)
foreach(source IN ITEMS src/mvdm-host/vdmredir/vrremote.c
    src/compat/opennt_support_rtl.c
    test/mvdm-host/vdmredir/remote_computer_name_test.c)
  get_filename_component(stem "${source}" NAME_WE)
  worker_unit("obj/tests/remote-name/${stem}.obj" "${NTVDM_REPO}/${source}"
    "${remote_flags} /Gy")
endforeach()
worker_link("remote-computer-name-test.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
  "kernel32.lib ntdll.lib advapi32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/remote-name/vrremote.obj"
    "obj/tests/remote-name/opennt_support_rtl.obj"
    "obj/tests/remote-name/remote_computer_name_test.obj")
worker_group(redirector-remote-name "remote-computer-name-test.exe")

get_target_property(enum_flags unit_obj_opennt_xactsrv_apisrv_obj COMPILE_FLAGS)
get_target_property(rap_flags unit_obj_compat_local_rap_obj COMPILE_FLAGS)
worker_unit("obj/tests/server-enum/local-rap-test.obj"
  "${NTVDM_REPO}/src/compat/local_rap.c"
  "${rap_flags} /FI\"${NTVDM_REPO}/test/non-mvdm/ds/netapi/xactsrv/enum_oem_binding.h\"")
worker_unit("obj/tests/server-enum/apisrv-test.obj"
  "${NTVDM_REPO}/src/non-mvdm/ds/netapi/xactsrv/apisrv.c"
  "${enum_flags} /Gy /FI\"${NTVDM_REPO}/test/non-mvdm/ds/netapi/xactsrv/server_enum_fixture_binding.h\"")
worker_unit("obj/tests/server-enum/apiuse-test.obj"
  "${NTVDM_REPO}/src/non-mvdm/ds/netapi/xactsrv/apiuse.c"
  "${enum_flags} /Gy /FI\"${NTVDM_REPO}/test/non-mvdm/ds/netapi/xactsrv/server_enum_fixture_binding.h\"")
worker_unit("obj/tests/server-enum/enum-test.obj"
  "${NTVDM_REPO}/test/non-mvdm/ds/netapi/xactsrv/server_enum_test.c" "${enum_flags} /Gy")
set(rap_fixture_libs
    "obj/tests/server-enum/local-rap-test.obj" "obj/compat/remote_rap.obj"
    "original-opennt-xactsrv.lib" "original-opennt-netlib.lib"
    "compat-rtl-status.lib" "common-opennt-compat.lib" "lib-crt-compat.lib")
set(rap_system_libs "netapi32.lib kernel32.lib ntdll.lib advapi32.lib legacy_stdio_definitions.lib")
worker_link("server-enum-test.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
  "${rap_system_libs}" INPUTS "obj/tests/server-enum/apiuse-test.obj"
    "obj/tests/server-enum/enum-test.obj" "obj/tests/server-enum/apisrv-test.obj" ${rap_fixture_libs})

set(rap_sources "${NTVDM_REPO}/test/non-mvdm/ds/netapi/rap")
set(rap_handlers "")
foreach(api IN ITEMS apiuse apiwksta apisvc apimsg)
  worker_unit("obj/tests/rap/${api}.obj"
    "${NTVDM_REPO}/src/non-mvdm/ds/netapi/xactsrv/${api}.c"
    "${enum_flags} /Gy /FI\"${rap_sources}/conversion_fixture_binding.h\"")
  list(APPEND rap_handlers "obj/tests/rap/${api}.obj")
endforeach()
worker_unit("obj/tests/rap-conversion.obj" "${rap_sources}/conversion.c" "${enum_flags} /Gy")
worker_link("rap-conversion-test.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
  "${rap_system_libs}" INPUTS "obj/tests/rap-conversion.obj" ${rap_handlers} ${rap_fixture_libs})

worker_unit("obj/tests/server-enum/remote-provider-test.obj"
  "${NTVDM_REPO}/test/compat/redirector_remote_unavailable_test.c"
  "/nologo /MT /O2 /Gy /I\"${NTVDM_REPO}/src\"")
worker_link("remote-provider-test.exe" "/nologo /OPT:REF /out:$out /map:$out.map"
  "netapi32.lib kernel32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/server-enum/remote-provider-test.obj"
    "obj/compat/remote_rap.obj")
worker_group(redirector-server-enum "server-enum-test.exe" "remote-provider-test.exe")
worker_group(server-enum-unit "server-enum-test.exe")
worker_group(remote-provider-unit "remote-provider-test.exe")

get_target_property(video7_flags unit_obj_host_nt_vga_obj COMPILE_FLAGS)
string(REPLACE "/D_NO_CRT_STDIO_INLINE" "" video7_flags "${video7_flags}")
worker_unit("obj/tests/video7_packed_painter_test.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc.new/host/src/video7_packed_painter_test.c" "${video7_flags}")
worker_link("video7-packed-painter.exe" "/nologo /opt:ref /out:$out /map:$out.map"
  "kernel32.lib user32.lib gdi32.lib"
  INPUTS "obj/tests/video7_packed_painter_test.obj" "obj/host/nt_vga.obj")
worker_group(video7-packed-painter "video7-packed-painter.exe")

# Actual CCPU execution/escape owners, with private TLS inspected only in tests.
get_target_property(abort_profile unit_obj_ccpu_c_main_obj COMPILE_FLAGS)
foreach(part IN ITEMS ccpu tls)
  worker_unit("obj/tests/wow_abort_${part}.obj"
    "${NTVDM_REPO}/test/integration/wow-callback/wow_callback_abort_${part}_fixture.c"
    "${abort_profile} /O2 /Gy /Gw")
endforeach()
get_target_property(abort_inputs image_cpu40_descriptor_domain_fixture_exe WORKER_LINK_INPUTS)
list(REMOVE_ITEM abort_inputs "obj/tests/cpu40_descriptor_domain_fixture.obj")
worker_link("wow-callback-abort-ccpu.exe" "/nologo /OPT:REF /force:multiple /out:$out /map:$out.map"
  "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib ole32.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/wow_abort_ccpu.obj" "obj/tests/wow_abort_tls.obj"
    "obj/ccpu/c_main.obj" "obj/tests/callback/lease.obj" ${abort_inputs})
worker_group(wow-callback-abort-ccpu "wow-callback-abort-ccpu.exe")

worker_group(ccpu-monitor-boundary "ccpu-monitor-boundary-test.exe")

worker_unit("obj/tests/vjoy_gameport.obj" "${NTVDM_REPO}/test/mvdm-host/vdd/vjoy/gameport_test.c"
  "${profile_18} /I \"${NTVDM_REPO}/src\"")
worker_link("vjoy-gameport-test.exe" "/nologo /out:$out" "kernel32.lib"
  INPUTS "obj/tests/vjoy_gameport.obj" "obj/vjoy/vjoy.obj")
worker_group(vjoy-gameport "vjoy-gameport-test.exe")
worker_group(ccpu-debug-context "debug-register-binding-test.exe" "ccpu-halt-reset-test.exe")
