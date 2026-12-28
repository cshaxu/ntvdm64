function(stage_dos outputs install directory)
  find_program(stage_node node REQUIRED)
  set(stage "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/stage-dos.mjs")
  set(inputs ${ARGN})
  list(TRANSFORM inputs PREPEND "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../assets/test/")
  set(files ${ARGN})
  list(TRANSFORM files PREPEND "${directory}/")
  add_custom_command(OUTPUT ${files}
    COMMAND "${stage_node}" "${stage}" "${install}" "${directory}" ${ARGN}
    DEPENDS ${inputs} "${stage}" VERBATIM)
  set(${outputs} ${files} PARENT_SCOPE)
endfunction()
