function(wow_generic_unit name input flags)
  wow_unit(${name}_fixture "${NTVDM_REPO}/test/mvdm-host/wow32/${input}" "${flags}")
  set_target_properties(${name}_fixture PROPERTIES EXCLUDE_FROM_ALL TRUE)
  set(objects "$<TARGET_OBJECTS:${name}_fixture>" "$<TARGET_OBJECTS:obj_callpr32_obj>")
  set(providers ${name}_fixture obj_callpr32_obj)
  set(output "${CMAKE_BINARY_DIR}/${name}.exe")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${CMAKE_C_COMPILER}" /nologo /MT "/Fe${output}" ${objects} /link ${NTVDM_X86_HOST_MANIFEST} /OPT:REF kernel32.lib legacy_stdio_definitions.lib
    DEPENDS ${providers} ${objects} COMMAND_EXPAND_LISTS VERBATIM)
  add_custom_target(${name} DEPENDS "${output}")
endfunction()

wow_generic_unit(wow-generic-helper-unit i386/wow_generic_helper_test.c "/nologo /MT")
include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_function_body(generic_body "${NTVDM_REPO}/src/mvdm-host/wow32/wkgthunk.c" WK32ICallProc32W)
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generic-call-exact.inc" CONTENT "${generic_body}\n" @ONLY)
wow_generic_unit(wow-generic-thunk-unit wow_generic_thunk_test.c "${wow_cflags}")
target_include_directories(wow-generic-thunk-unit_fixture PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
add_dependencies(wow-generic-thunk-unit_fixture wowit-generated)
