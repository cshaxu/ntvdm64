add_executable(ctest-batch EXCLUDE_FROM_ALL "${NTVDM_REPO}/test/support/unit/ctest_batch.c")
target_compile_options(ctest-batch PRIVATE /W4 /WX)
target_link_libraries(ctest-batch PRIVATE kernel32)

function(unit_module image entry dependencies objects)
  set(output "${CMAKE_BINARY_DIR}/ctest-${image}.dll")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${CMAKE_LINKER}" /nologo /machine:x86 /DLL /OPT:REF "/map:${output}.map" "/OUT:${output}" /EXPORT:ctest_${entry}=main
      ${objects} ${ARGN}
    DEPENDS ${dependencies} ${objects} BYPRODUCTS "${output}.map"
    COMMAND_EXPAND_LISTS VERBATIM)
  add_custom_target(unit-${image} DEPENDS ctest-batch "${output}")
endfunction()
