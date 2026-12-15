include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
set(trace_source "${NTVDM_REPO}/src/compat/wow_user_registration_state.c")
set(trace_bodies "")
foreach(name IN ITEMS registration_trace_open registration_trace_close
    wow_user_registration_trace registration_trace_class
    registration_trace_context)
  ntvdm_function_body(body "${trace_source}" ${name})
  string(APPEND trace_bodies "${body}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/wow-registration-trace.inc"
  CONTENT "${trace_bodies}" @ONLY)
add_executable(wow-registration-trace EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/compat/wow_registration_trace_error_fixture.c")
target_compile_options(wow-registration-trace PRIVATE /W4 /Gz /O2)
target_include_directories(wow-registration-trace PRIVATE
  "${NTVDM_REPO}/src" "${NTVDM_REPO}/src/compat/include" "${CMAKE_BINARY_DIR}")
target_link_libraries(wow-registration-trace PRIVATE kernel32)
