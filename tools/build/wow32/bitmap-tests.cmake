# Use exactly the current DIB adapter and the original 16-bit thunk.
get_target_property(bitmap_flags obj_compat_handlers_obj COMPILE_FLAGS)
include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection(wow-bitmap.inc "${wow_bindings}/handlers.c"
  "static HBITMAP WINAPI compat_wow_bitmap(" "static void WINAPI compat_wow_drop(" "" TRUE)
string(APPEND bitmap_flags " /I \"${CMAKE_BINARY_DIR}\"")
ntvdm_function_body(bitmap_thunk "${NTVDM_REPO}/src/mvdm-host/wow32/wuser.c" WU32LoadBitmap)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/bitmap-call.inc" CONTENT "${bitmap_thunk}" @ONLY)
wow_unit(bitmap_thunk_integration
  "${NTVDM_REPO}/test/integration/wow-bitmap/wow_bitmap_thunk_integration_fixture.c"
  "${bitmap_flags} /I \"${CMAKE_BINARY_DIR}\"")
set_property(TARGET bitmap_thunk_integration PROPERTY EXCLUDE_FROM_ALL TRUE)
add_library(bitmap_resource OBJECT EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/integration/wow-bitmap/wow_bitmap_binding_fixture.rc")
target_include_directories(bitmap_resource PRIVATE "${NTVDM_REPO}/test/integration/wow-bitmap")
set_property(SOURCE "${NTVDM_REPO}/test/integration/wow-bitmap/wow_bitmap_binding_fixture.rc"
  APPEND PROPERTY OBJECT_DEPENDS "${NTVDM_REPO}/test/integration/wow-bitmap/fixture-bitmap.bmp")
set(bitmap_outputs)
foreach(kind IN ITEMS binding binding_failure)
  if(kind STREQUAL "binding")
    set(bitmap_fixture "test/integration/wow-bitmap/wow_bitmap_binding_fixture.c")
  else()
    set(bitmap_fixture "test/compat/wow/bitmap_bindings_test.c")
  endif()
  wow_unit(bitmap_${kind} "${NTVDM_REPO}/${bitmap_fixture}" "${bitmap_flags}")
  set_property(TARGET bitmap_${kind} PROPERTY EXCLUDE_FROM_ALL TRUE)
  set(providers bitmap_${kind})
  if(kind STREQUAL "binding")
    list(APPEND providers bitmap_thunk_integration bitmap_resource)
  endif()
  set(bitmap_objects)
  foreach(provider IN LISTS providers)
    list(APPEND bitmap_objects "$<TARGET_OBJECTS:${provider}>")
  endforeach()
  set(output "${CMAKE_BINARY_DIR}/bitmap-${kind}.exe")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} /machine:x86 /subsystem:console /opt:ref
      "/out:${output}" "/map:${output}.map" ${bitmap_objects}
      kernel32.lib user32.lib gdi32.lib ntdll.lib legacy_stdio_definitions.lib
    DEPENDS ${providers} ${bitmap_objects}
    COMMAND_EXPAND_LISTS VERBATIM)
  list(APPEND bitmap_outputs "${output}")
endforeach()
add_custom_target(wow-bitmap DEPENDS ${bitmap_outputs})
