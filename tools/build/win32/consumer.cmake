# Native images use independent Ninja graphs. Recheck the shared compiler
# graph on direct builds too. Publish only changed local aliases (Ninja restat).
include("${CMAKE_CURRENT_LIST_DIR}/units.cmake")
get_filename_component(pool "${CMAKE_BINARY_DIR}/../win32" ABSOLUTE)
include("${pool}/objects.cmake")

function(lib_win32_input name output)
  lib_win32_provider_target("${name}" unit)
  if(NOT obj_${unit})
    message(FATAL_ERROR "Unknown Win32 provider: ${name}")
  endif()
  set_property(GLOBAL APPEND PROPERTY win32_targets "${unit}")
  set_property(GLOBAL APPEND PROPERTY win32_outputs "${output}")
  set_property(GLOBAL APPEND_STRING PROPERTY win32_copy
    "file(COPY_FILE [[${obj_${unit}}]] [[${output}]] ONLY_IF_DIFFERENT)\n")
endfunction()

function(lib_win32_publish)
  get_property(units GLOBAL PROPERTY win32_targets)
  get_property(copies GLOBAL PROPERTY win32_copy)
  get_property(outputs GLOBAL PROPERTY win32_outputs)
  list(REMOVE_DUPLICATES units)
  string(REPLACE ";" " " targets "${units}")
  file(CONFIGURE OUTPUT lib-win32-inputs.cmake CONTENT
    "file(LOCK [[${pool}/build.lock]] TIMEOUT 120)
execute_process(COMMAND [[${CMAKE_MAKE_PROGRAM}]] -C [[${pool}]] ${targets} COMMAND_ERROR_IS_FATAL ANY)
${copies}" @ONLY)
  add_custom_target(lib-win32-inputs BYPRODUCTS ${outputs}
    COMMAND "${CMAKE_COMMAND}" -P lib-win32-inputs.cmake VERBATIM)
endfunction()
cmake_language(DEFER CALL lib_win32_publish)
