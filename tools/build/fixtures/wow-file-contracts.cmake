if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
set(owner "${NTVDM_REPO}/src/mvdm-host/wow32")
foreach(spec IN ITEMS "file_attributes_cleanup|wkfileio.c|WK32WOWFileSetAttributes"
    "current_directory|wdos.c|UpdateDosCurrentDirectory"
    "known_dll|wkman.c|WK32InitWowIsKnownDLL"
    "profile_selection|wkernel.c|W32PrivateProfileFileName"
    "module_filename_boundary|wkernel.c|WK32GetModuleFileName")
  string(REPLACE "|" ";" parts "${spec}")
  list(GET parts 0 name)
  list(GET parts 1 source)
  list(GET parts 2 function_name)
  ntvdm_function_body(body "${owner}/${source}" "${function_name}")
  file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/wow-${name}.inc" CONTENT "${body}" @ONLY)
  fixture(wow-file-${name} CL "test/mvdm-host/wow32/wow_${name}_fixture.c")
  set_property(TARGET wow-file-${name}_objects PROPERTY COMPILE_OPTIONS /nologo /TC /O2)
  target_compile_definitions(wow-file-${name}_objects PRIVATE "THUNK_SOURCE=\"wow-${name}.inc\"")
  target_include_directories(wow-file-${name}_objects PRIVATE "${CMAKE_BINARY_DIR}")
endforeach()
add_custom_target(wow-file-contracts DEPENDS wow-file-file_attributes_cleanup wow-file-current_directory wow-file-known_dll wow-file-profile_selection wow-file-module_filename_boundary)
