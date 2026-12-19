include("${CMAKE_CURRENT_LIST_DIR}/../OriginalVdmConfig.cmake")
include(exports.cmake)
set(base "${NTVDM_REPO}/src/mvdm-host/softpc.new/base")
set(cvid_templates "${NTVDM_REPO}/src/mvdm-templates/new/cvidc")
set(cvid_renderer "${NTVDM_REPO}/tools/mvdm-templates/render.cmake")
set(cvid_output "${CMAKE_BINARY_DIR}/generated/cvidc")
file(GLOB cvid_inputs CONFIGURE_DEPENDS "${cvid_templates}/*.c.in" "${cvid_templates}/*.tpl")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${cvid_renderer}" ${cvid_inputs})
set(cvidc_tool "${NTVDM_REPO}/tools/build/native/cvidc.cmake")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DOUTPUT=${CMAKE_BINARY_DIR}/generated/cvidc_cpu_binding.inc"
  "-DBASE=${base}" -P "${cvidc_tool}" COMMAND_ERROR_IS_FATAL ANY)
# Reconfigure if a generated unit was removed from an existing build.
file(GLOB cvid_units CONFIGURE_DEPENDS "${cvid_output}/*.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${cvidc_tool}")
foreach(file IN ITEMS cvidc/c2cpusad.h cvidc/evidgen.h
    cpu/src/evid/vglob.c inc/egaports.h)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${base}/${file}")
endforeach()

include("${CMAKE_CURRENT_LIST_DIR}/../NativePcFont.cmake")
ntvdm_native_pc_font("${CMAKE_BINARY_DIR}/frontend-font/native_pc_font.h")
set(resource "${NTVDM_REPO}/src/mvdm-host/softpc.new/obj.vdm/resource.rc")
file(READ "${resource}" content)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${resource}")
foreach(name IN ITEMS bios1 bios4 v7vga)
  string(TOUPPER "${name}" symbol)
  set(path "${NTVDM_REPO}/src/mvdm-guest/softpc.new/roms/${name}.rom")
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "Missing original ROM: ${path}")
  endif()
  string(APPEND content "\nSOFTPC_${symbol} RCDATA \"${path}\"\n")
  list(APPEND worker_roms "${path}")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/softpc-embedded-roms.rc" CONTENT "${content}" @ONLY)

include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection(obj/basesrv/command-child-abort.inc "${NTVDM_REPO}/src/common/native-hook/installer.c"
  "DWORD nthook_abort_child(" "DWORD nthook_launcher_target(" "" TRUE)
ntvdm_source_projection(obj/basesrv/console-push-control.inc "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_event.c"
  "if (CntrlHandlerState & CNTRL_PUSHEXIT)" "if ( (CntrlHandlerState & CNTRL_PIFALLOWCLOSE)" "" FALSE)
ntvdm_source_projection(obj/basesrv/console-group-exit.inc "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_event.c"
  "void cmdPushExitInConsoleBuffer (void)" "/*:::::: Calculate no." "" FALSE)
ntvdm_function_body(text_vlt "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_graph.c" set_the_vlt)
ntvdm_source_projection(text-video-owner.inc "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_graph.c"
  "static void original_text_video_refresh_palette(void)" "" "${text_vlt}\n" FALSE)
ntvdm_guest_memory_projection(guest-memory-coordination-core.c "#define MVDM_SOFTPC_GUEST_MEMORY_COPY_CHUNK")
ntvdm_source_projection(generated/base-request-owner.inc "${NTVDM_REPO}/src/non-mvdm/base/win32/client/vdm.c"
  "void BaseDecodeVdmRequest(" "BOOL\nAPIENTRY\nGetNextVDMCommand" "#include \"compat/include/base_transport.h\"\n" FALSE)
