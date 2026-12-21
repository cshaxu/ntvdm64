set(P "${ROOT}/src/lib-win32/process-hook")
if(NOT CMAKE_SIZEOF_VOID_P MATCHES "^(4|8)$")
  message(FATAL_ERROR "Only x86 and x64 are supported")
endif()
math(EXPR bits "8 * ${CMAKE_SIZEOF_VOID_P}")
add_library(process_hook STATIC fixture_staging.c "${P}/helper.c" "${P}/payload.c"
  "${P}/startup_hooks.c"
  "${P}/minhook/src/buffer.c"
  "${P}/minhook/src/trampoline.c" "${P}/minhook/src/hde/hde${bits}.c")
target_include_directories(process_hook PUBLIC "${ROOT}/src")
target_compile_definitions(process_hook PRIVATE UNICODE _UNICODE _WIN32_WINNT=0x0A00)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
  target_compile_options(process_hook PRIVATE -fno-omit-frame-pointer -fno-optimize-sibling-calls -fno-lto)
endif()
