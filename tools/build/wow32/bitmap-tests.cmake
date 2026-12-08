# Current product object closure; synthetic bitmap input is not guest media.
get_target_property(bitmap_flags obj_compat_wow_bitmap_bindings_obj COMPILE_FLAGS)
get_target_property(resource_flags obj_opennt-user_clres_obj COMPILE_FLAGS)
include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_function_body(bitmap_thunk "${NTVDM_REPO}/src/mvdm-host/wow32/wuser.c" WU32LoadBitmap)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/bitmap-call.inc" CONTENT "${bitmap_thunk}" @ONLY)
wow_unit(bitmap_thunk_integration
  "${NTVDM_REPO}/test/integration/wow-bitmap/wow_bitmap_thunk_integration_fixture.c"
  "${bitmap_flags} /I \"${CMAKE_BINARY_DIR}\"")
set_property(TARGET bitmap_thunk_integration PROPERTY EXCLUDE_FROM_ALL TRUE)
set(resource_source "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/clres.c")
ntvdm_source_projection("bitmap-original-prefix.inc" "${resource_source}"
  "#include \"precomp.h\"" "/***************************************************************************\\\n* SplFindResource" "" TRUE)
ntvdm_source_projection("bitmap-original-screen.inc" "${resource_source}"
  "HBITMAP Convert1BppToMonoBitmap(" "/***************************************************************************\\\n* LoadBitmapA" "" TRUE)
ntvdm_source_projection("bitmap-original-convert.inc" "${resource_source}"
  "HBITMAP BitmapFromDIB(" "/***************************************************************************\\\n* WOWServerLoadCreateMenu" "" TRUE)
ntvdm_source_projection("bitmap-original.c" "${resource_source}"
  "/***********************************************************************\\\n* DIBFromBitmap()" ""
  "#include \"bitmap-original-prefix.inc\"\n#include \"bitmap-original-screen.inc\"\n#include \"bitmap-original-convert.inc\"\n" TRUE)
wow_unit(bitmap_resource_owner "${CMAKE_BINARY_DIR}/bitmap-original.c"
  "${resource_flags} /DWOW_BITMAP_FIXTURE_BINDINGS /FI \"${NTVDM_REPO}/test/integration/wow-bitmap/bitmap-native-fixture.h\"")
set_property(TARGET bitmap_resource_owner PROPERTY EXCLUDE_FROM_ALL TRUE)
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
    set(bitmap_fixture "test/compat/wow_bitmap_bindings_test.c")
  endif()
  wow_unit(bitmap_${kind} "${NTVDM_REPO}/${bitmap_fixture}" "${bitmap_flags}")
  set_property(TARGET bitmap_${kind} PROPERTY EXCLUDE_FROM_ALL TRUE)
  set(providers bitmap_${kind})
  if(kind STREQUAL "binding")
    list(APPEND providers bitmap_thunk_integration bitmap_resource bitmap_resource_owner obj_compat_wow_bitmap_bindings_obj
      obj_opennt-user_cldib_obj obj_adapter-win32_chartran_obj obj_compat_ntuser_rtl_compat_obj)
  endif()
  set(objects)
  foreach(provider IN LISTS providers)
    list(APPEND objects "$<TARGET_OBJECTS:${provider}>")
  endforeach()
  set(output "${CMAKE_BINARY_DIR}/bitmap-${kind}.exe")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${CMAKE_LINKER}" /nologo /machine:x86 /subsystem:console /opt:ref
      "/out:${output}" "/map:${output}.map" ${objects}
      kernel32.lib user32.lib gdi32.lib ntdll.lib legacy_stdio_definitions.lib
    DEPENDS ${providers} ${objects}
    COMMAND_EXPAND_LISTS VERBATIM)
  list(APPEND bitmap_outputs "${output}")
endforeach()
add_custom_target(wow-bitmap DEPENDS ${bitmap_outputs})
