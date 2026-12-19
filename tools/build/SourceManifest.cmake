# Keep object selection in CMake. Ninja refreshes content hashes once per
# changed graph, without making every translation unit a configure input.
if(CMAKE_SCRIPT_MODE_FILE)
  file(STRINGS "source-index.txt" entries ENCODING UTF-8)
  foreach(entry IN LISTS entries)
    string(FIND "${entry}" "|" split)
    string(SUBSTRING "${entry}" 0 ${split} unit)
    math(EXPR split "${split}+1")
    string(SUBSTRING "${entry}" ${split} -1 source)
    file(SHA256 "${source}" hash_${unit})
  endforeach()
  configure_file(source-manifest.json.in source-manifest.json @ONLY)
  return()
endif()

function(ntvdm_manifest_input unit source)
  # Recreate missing configure-time projections. Build-time generators
  # such as MIDL already own their outputs in Ninja.
  cmake_path(IS_PREFIX CMAKE_BINARY_DIR "${source}" in_build)
  if(in_build)
    get_source_file_property(generated "${source}" GENERATED)
    if(NOT generated)
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
    endif()
  endif()
  set_property(GLOBAL APPEND PROPERTY manifest_sources "${source}")
  set_property(GLOBAL APPEND_STRING PROPERTY manifest_index "${unit}|${source}\n")
endfunction()

function(ntvdm_manifest content)
  get_property(index GLOBAL PROPERTY manifest_index)
  get_property(sources GLOBAL PROPERTY manifest_sources)
  list(REMOVE_DUPLICATES sources)
  file(GENERATE OUTPUT source-index.txt CONTENT "${index}")
  file(GENERATE OUTPUT source-manifest.json.in CONTENT "${content}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_BINARY_DIR}/source-index.txt" "${CMAKE_BINARY_DIR}/source-manifest.json.in")
  add_custom_command(OUTPUT source-manifest.json
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
    DEPENDS "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
      "${CMAKE_BINARY_DIR}/source-index.txt" "${CMAKE_BINARY_DIR}/source-manifest.json.in"
      ${sources} VERBATIM)
  # Only images consume graph-wide provenance. Individual library objects
  # must never acquire prerequisites on sources from outer layers.
  add_custom_target(source-manifest ALL DEPENDS "${CMAKE_BINARY_DIR}/source-manifest.json")
endfunction()
