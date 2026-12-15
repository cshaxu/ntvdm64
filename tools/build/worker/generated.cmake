include("${CMAKE_CURRENT_LIST_DIR}/../OriginalVdmConfig.cmake")
include(exports.cmake)
# Native DLL export omitted from the current SDK import library.
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/netapi32-extra.def"
  CONTENT "LIBRARY NETAPI32.DLL\nEXPORTS\n    NetServerEnumEx\n" @ONLY)
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/netapi32-extra.lib"
  COMMAND "${NTVDM_LIB}" /nologo /machine:x86
    "/def:${CMAKE_BINARY_DIR}/generated/netapi32-extra.def"
    "/out:${CMAKE_BINARY_DIR}/netapi32-extra.lib"
  DEPENDS "${CMAKE_BINARY_DIR}/generated/netapi32-extra.def" VERBATIM)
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
file(READ "${CMAKE_BINARY_DIR}/generated/cvidc_cpu_binding.inc" binding)
string(REGEX MATCHALL "X[(][^,]+,[ \t]*[A-Za-z_][A-Za-z0-9_]*[)]" matches "${binding}")
set(providers)
foreach(entry IN LISTS matches)
  string(REGEX REPLACE "X[(][^,]+,[ \t]*([^)]*)[)]" "\\1" name "${entry}")
  if(NOT name MATCHES "^(c_cpu_calc_q_ev_inst_for_time|c_sas_overwrite_memory)$|^mvdm_cvidc_")
    list(APPEND providers "${name}")
  endif()
endforeach()
list(REMOVE_DUPLICATES providers)
set(stubs "/* Generated test-only inert provider symbols. */\n")
foreach(name IN LISTS providers)
  string(APPEND stubs "void ${name}(void) {}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/cvidc_vector_provider_stubs.c" CONTENT "${stubs}" @ONLY)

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
ntvdm_source_projection(command-directory-owner.inc "${NTVDM_REPO}/src/mvdm-host/dos/dem/demgset.c"
  "int dem_command_directory_instance(" "" "" FALSE)
ntvdm_function_body(text_vlt "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_graph.c" set_the_vlt)
ntvdm_source_projection(text-video-owner.inc "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_graph.c"
  "static void original_text_video_refresh_palette(void)" "" "${text_vlt}\n" FALSE)
ntvdm_guest_memory_projection(guest-memory-coordination.c "#endif \t\t\t\t/* CCPU */")
ntvdm_guest_memory_projection(guest-memory-coordination-core.c "#define MVDM_SOFTPC_GUEST_MEMORY_COPY_CHUNK")
ntvdm_source_projection(generated/base-request-owner.inc "${NTVDM_REPO}/src/non-mvdm/base/win32/client/vdm.c"
  "void BaseDecodeVdmRequest(" "VOID\nAPIENTRY\nVDMOperationStarted" "#include \"compat/include/base_transport.h\"\n" FALSE)
