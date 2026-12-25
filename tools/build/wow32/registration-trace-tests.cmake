include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection(wow-registration-trace.inc "${compat}/wow/wow_user_failure.c"
  "void WINAPI compat_wow_user_retirement_trace(" "/* A native operation" "" FALSE)
add_executable(wow-registration-trace EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/compat/wow/registration_trace_error_fixture.c")
target_compile_options(wow-registration-trace PRIVATE /W4 /Gz /O2)
target_include_directories(wow-registration-trace PRIVATE
  "${NTVDM_REPO}/src" "${NTVDM_REPO}/src/compat/include" "${CMAKE_BINARY_DIR}")
target_link_libraries(wow-registration-trace PRIVATE kernel32)
