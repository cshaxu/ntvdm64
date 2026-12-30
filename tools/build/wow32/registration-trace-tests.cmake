include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection(wow-registration-trace.inc "${compat}/wow/wow_user_failure.c"
  "void WINAPI compat_wow_user_retirement_trace(" "/* A native operation" "" FALSE)
add_library(wow-registration-trace_objects OBJECT EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/compat/wow/registration_trace_error_fixture.c")
target_compile_options(wow-registration-trace_objects PRIVATE /W4 /Gz /O2)
target_include_directories(wow-registration-trace_objects PRIVATE
  "${NTVDM_REPO}/src" "${NTVDM_REPO}/src/compat/include" "${CMAKE_BINARY_DIR}")
unit_program(wow-registration-trace void kernel32.lib)
