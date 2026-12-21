include_directories("${CMAKE_SOURCE_DIR}/src/compat/private")
set(_capture_coordination "${CMAKE_CURRENT_BINARY_DIR}/guest-memory-coordination.c")
include("${CMAKE_SOURCE_DIR}/tools/build/SourceProjection.cmake")
ntvdm_sas_projection(guest-memory-coordination.c)
ntvdm_source_projection(command-streams.c "${CMAKE_SOURCE_DIR}/src/compat/private/command_request.c"
  "#include \"compat/include/mvdm_command_launch_request.h\"" "void ntvdm_command_launch_destroy(" "" TRUE)
add_executable(mvdm-command-capture-test
  command_capture.c
  "${_capture_coordination}"
  "${CMAKE_SOURCE_DIR}/src/compat/private/lease.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/command.c"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/command/source/mvdm_command_binding.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/command_capture.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/command_vm_capture.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/guest_fs.c"
  "${CMAKE_BINARY_DIR}/command-streams.c"
  "${CMAKE_SOURCE_DIR}/src/lib-win32/process-image/application_search.c"
  "${CMAKE_SOURCE_DIR}/src/lib-win32/process-image/application.c"
  "${CMAKE_SOURCE_DIR}/src/lib-win32/process-image/native_image.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/guest_oem.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/host_context.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/vm_text.c"
  "${CMAKE_SOURCE_DIR}/src/compat/private/display.c")
target_include_directories(mvdm-command-capture-test PRIVATE
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/command/include"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc/include")
target_compile_options(mvdm-command-capture-test PRIVATE /W4 /WX /Gy)
target_compile_features(mvdm-command-capture-test PRIVATE c_std_11)
target_link_options(mvdm-command-capture-test PRIVATE /OPT:REF)
target_link_libraries(mvdm-command-capture-test PRIVATE ntdll shell32 pathcch)
add_test(NAME mvdm-command-capture COMMAND mvdm-command-capture-test)
