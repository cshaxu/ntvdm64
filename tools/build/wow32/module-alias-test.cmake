# Compile the original alias owner inside the fixture with two system input seams.
get_target_property(module_alias_flags original_wole2 COMPILE_FLAGS)
wow_unit(module_alias_fixture
  "${NTVDM_REPO}/test/mvdm-host/wow32/wow_module_alias_fixture.c"
  "${module_alias_flags}")
add_dependencies(module_alias_fixture wowit-generated)
set_property(TARGET module_alias_fixture PROPERTY EXCLUDE_FROM_ALL TRUE)
set(output "${CMAKE_BINARY_DIR}/module-alias.exe")
add_custom_command(OUTPUT "${output}"
  COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} /machine:x86 /subsystem:console
    "/out:${output}" "/map:${output}.map"
    $<TARGET_OBJECTS:module_alias_fixture>
    kernel32.lib ntdll.lib oldnames.lib
  DEPENDS module_alias_fixture
    $<TARGET_OBJECTS:module_alias_fixture>
  COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(wow-module-alias DEPENDS "${output}")
unit_module(module-alias void module_alias_fixture "$<TARGET_OBJECTS:module_alias_fixture>" kernel32.lib ntdll.lib oldnames.lib)
