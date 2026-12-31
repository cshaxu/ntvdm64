# Exercise the same inline task-list edges with controlled and native USER.
include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection(wow_idle.inc "${wow_bindings}/handlers.c"
  "void WINAPI compat_wow_idle_before_wait(" "static BOOL WINAPI compat_wow_leave(" "" TRUE)
set(input_tests)
foreach(name IN ITEMS wow_native_input_group_fixture wow_native_input_focus_fixture
    wow_input_membership_fixture wow_input_lifetime_fixture)
  if(name STREQUAL "wow_input_membership_fixture")
    set(source "test/compat/wow/input_membership_fixture.c")
  else()
    set(source "test/integration/wow-host/${name}.c")
  endif()
  add_library(${name}_object OBJECT "${NTVDM_REPO}/${source}")
  set_target_properties(${name}_object PROPERTIES EXCLUDE_FROM_ALL TRUE)
  if(name STREQUAL "wow_input_membership_fixture")
    target_include_directories(${name}_object PRIVATE "${CMAKE_BINARY_DIR}")
  endif()
  target_compile_options(${name}_object PRIVATE /nologo /MT /O2 /Gz /W4)
  target_include_directories(${name}_object PRIVATE "${wow_bindings}" "${NTVDM_REPO}/src"
    "${NTVDM_REPO}/src/wow32-dll" "${NTVDM_REPO}/src/compat/include")
  if(name STREQUAL "wow_input_lifetime_fixture")
    target_compile_options(${name}_object PRIVATE /WX)
  endif()
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/${name}.exe"
    COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} /MACHINE:X86 /OPT:REF
      "/OUT:${CMAKE_BINARY_DIR}/${name}.exe" "/MAP:${CMAKE_BINARY_DIR}/${name}.map"
      $<TARGET_OBJECTS:${name}_object> kernel32.lib user32.lib
    DEPENDS ${name}_object $<TARGET_OBJECTS:${name}_object>
    BYPRODUCTS "${CMAKE_BINARY_DIR}/${name}.map" COMMAND_EXPAND_LISTS VERBATIM)
  if(name STREQUAL "wow_input_lifetime_fixture")
    add_custom_target(wow-input-lifetime-exe DEPENDS "${CMAKE_BINARY_DIR}/${name}.exe")
  else()
    unit_module(${name} void ${name}_object "$<TARGET_OBJECTS:${name}_object>" kernel32.lib user32.lib)
  endif()
  list(APPEND input_tests "${CMAKE_BINARY_DIR}/${name}.exe")
endforeach()
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/input-membership-object.txt"
  CONTENT "$<TARGET_OBJECTS:obj_compat_handlers_obj>\n")
add_custom_target(native-input-contracts DEPENDS ${input_tests})
