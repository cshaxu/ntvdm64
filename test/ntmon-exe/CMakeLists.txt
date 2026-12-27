add_executable(monitor-trace-view-test trace_view_test.c
  "${CMAKE_SOURCE_DIR}/src/ntmon-exe/trace_view.c")
target_include_directories(monitor-trace-view-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
add_test(NAME ntmon-exe.trace.view COMMAND monitor-trace-view-test)
