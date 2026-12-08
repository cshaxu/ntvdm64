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

set(application_fixture "${CMAKE_CURRENT_BINARY_DIR}/application-inputs")
file(MAKE_DIRECTORY "${application_fixture}/drive/WORK")
file(CONFIGURE OUTPUT "${application_fixture}/drive/APP.EXE" CONTENT "Lookup-only fixture\n")
file(TO_NATIVE_PATH "${application_fixture}/drive" application_drive)
file(CONFIGURE OUTPUT "${application_fixture}/mapped.ini" CONTENT "[Drives]\nC=@application_drive@\n" @ONLY)
string(ASCII 239 187 191 unsupported_bom)
file(CONFIGURE OUTPUT "${application_fixture}/unsupported.ini"
  CONTENT "@unsupported_bom@[Drives]\nC=@application_drive@\n" @ONLY)
add_test(NAME compat-guest-application-lookup COMMAND guest-application-test "${application_fixture}/mapped.ini")
add_test(NAME compat-guest-application-bom COMMAND guest-application-test "${application_fixture}/unsupported.ini" reject)
