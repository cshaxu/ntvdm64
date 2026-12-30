include_directories("${CMAKE_SOURCE_DIR}/src/compat/xp-abi")
set(_capture_coordination "${CMAKE_CURRENT_BINARY_DIR}/guest-memory-coordination.c")
include("${CMAKE_SOURCE_DIR}/tools/build/SourceProjection.cmake")
ntvdm_sas_projection(guest-memory-coordination.c)
ntvdm_source_projection(command-streams.c "${CMAKE_SOURCE_DIR}/src/compat/command/command_request.c"
  "#include \"compat/command/mvdm_command_launch_request_interface.h\"" "void compat_command_launch_destroy(" "" TRUE)
add_executable(mvdm-command-capture-test
  command_capture_test.c
  "${_capture_coordination}"
  "${CMAKE_SOURCE_DIR}/src/compat/guest-memory/lease.c"
  "${CMAKE_SOURCE_DIR}/src/compat/command/command.c"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/command/command_launch.c"
  "${CMAKE_SOURCE_DIR}/src/compat/command/command_capture.c"
  "${CMAKE_SOURCE_DIR}/src/compat/command/command_vm_capture.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest-fs/guest_fs.c"
  "${CMAKE_BINARY_DIR}/command-streams.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest-fs/guest_oem.c")
target_include_directories(mvdm-command-capture-test PRIVATE
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/command"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/softpc")
target_compile_options(mvdm-command-capture-test PRIVATE /W4 /WX /Gy)
set_property(SOURCE "${CMAKE_SOURCE_DIR}/src/compat/command/command_capture.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest-fs/guest_fs.c"
  APPEND PROPERTY COMPILE_OPTIONS /DNTVDM_COMMAND_CAPTURE_UNIT "/FI${CMAKE_SOURCE_DIR}/test/support/unit/image_lookup_mock.h")
target_compile_features(mvdm-command-capture-test PRIVATE c_std_11)
target_link_options(mvdm-command-capture-test PRIVATE /OPT:REF)
target_link_libraries(mvdm-command-capture-test PRIVATE compat-host-context-input compat-text-input compat-display-input ntdll shell32 pathcch)
add_test(NAME ntvdm-exe.command.capture COMMAND mvdm-command-capture-test)
