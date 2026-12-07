add_library(command-path-test-inputs STATIC
  "${CMAKE_SOURCE_DIR}/src/compat/mvdm_command_launch.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_drives.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_application.c"
  "${CMAKE_SOURCE_DIR}/src/lib-win32/process-image/application_search.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_files.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_fs.c")
target_include_directories(command-path-test-inputs PUBLIC
  "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/compat/include")
target_compile_options(command-path-test-inputs PRIVATE /W4 /WX)
target_link_libraries(command-path-test-inputs PUBLIC ntdll user32)

add_executable(mvdm-command-guest-launch-test command_guest_launch.c)
add_executable(guest-application-test application.c)
add_executable(guest-launch-directory-test "${CMAKE_SOURCE_DIR}/test/integration/private-drives/launch-directory.c")
foreach(target IN ITEMS mvdm-command-guest-launch-test guest-application-test guest-launch-directory-test)
  target_compile_options(${target} PRIVATE /W4 /WX)
  target_link_libraries(${target} PRIVATE command-path-test-inputs)
endforeach()
add_custom_target(command-path-contracts DEPENDS
  mvdm-command-guest-launch-test guest-application-test guest-launch-directory-test)
add_test(NAME mvdm-command-guest-launch COMMAND mvdm-command-guest-launch-test)
