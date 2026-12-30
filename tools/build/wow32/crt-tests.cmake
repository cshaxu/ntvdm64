# Standalone CRT ABI checks and the actual WOW32 provider, with negative links.
add_library(lib-win32-test-crt-compat-object OBJECT EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/lib-win32/crt-compat/crt_compat_test.c")
target_compile_options(lib-win32-test-crt-compat-object PRIVATE /nologo /D_NO_CRT_STDIO_INLINE /D_CRT_SECURE_NO_WARNINGS)
add_library(lib-win32-test-crt-compat-provider OBJECT EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/src/lib-win32/crt-compat/crt_compat.c")
target_compile_options(lib-win32-test-crt-compat-provider PRIVATE /nologo)
foreach(unit IN ITEMS lib-win32-test-crt-compat-object lib-win32-test-crt-compat-provider)
  target_compile_options(${unit} PRIVATE /sourceDependencies "${CMAKE_BINARY_DIR}/${unit}.includes.json")
endforeach()
set(crt_root "${CMAKE_BINARY_DIR}/tests/crt")
file(MAKE_DIRECTORY "${crt_root}")
foreach(kind IN ITEMS standalone production)
  if(kind STREQUAL "standalone")
    set(provider "$<TARGET_OBJECTS:lib-win32-test-crt-compat-provider>")
  else()
    set(provider legacy_stdio_definitions.lib)
  endif()
  add_custom_command(OUTPUT "${crt_root}/${kind}.exe"
    COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} "/OUT:${crt_root}/${kind}.exe"
      $<TARGET_OBJECTS:lib-win32-test-crt-compat-object> ${provider}
    DEPENDS lib-win32-test-crt-compat-object lib-win32-test-crt-compat-provider $<TARGET_OBJECTS:lib-win32-test-crt-compat-object>
    COMMAND_EXPAND_LISTS VERBATIM)
endforeach()
add_custom_target(lib-win32-test-crt-compat-contracts DEPENDS "${crt_root}/standalone.exe" "${crt_root}/production.exe")
add_custom_target(lib-win32-test-crt-compat-runtime DEPENDS "${crt_root}/production.exe")
add_custom_target(lib-win32-test-crt-compat-missing
  COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} "/OUT:${crt_root}/missing.exe" $<TARGET_OBJECTS:lib-win32-test-crt-compat-object>
  DEPENDS lib-win32-test-crt-compat-object COMMAND_EXPAND_LISTS VERBATIM)
add_custom_target(lib-win32-test-crt-compat-duplicate
  COMMAND "${CMAKE_COMMAND}" -E copy $<TARGET_OBJECTS:lib-win32-test-crt-compat-provider> "${crt_root}/duplicate.obj"
  COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} "/OUT:${crt_root}/duplicate.exe"
    $<TARGET_OBJECTS:lib-win32-test-crt-compat-object> $<TARGET_OBJECTS:lib-win32-test-crt-compat-provider> "${crt_root}/duplicate.obj"
  DEPENDS lib-win32-test-crt-compat-object lib-win32-test-crt-compat-provider COMMAND_EXPAND_LISTS VERBATIM)
file(GENERATE OUTPUT "${crt_root}/standalone-object.txt" CONTENT "$<TARGET_OBJECTS:lib-win32-test-crt-compat-provider>\n")
