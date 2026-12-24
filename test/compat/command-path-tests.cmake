add_library(command-path-test-inputs STATIC
  "${CMAKE_SOURCE_DIR}/src/compat/private/command_vm_capture.c")
target_include_directories(command-path-test-inputs PUBLIC
  "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/compat/include")
target_compile_options(command-path-test-inputs PRIVATE /W4 /WX)
target_link_libraries(command-path-test-inputs PUBLIC compat-guest-file-test-inputs ntdll user32)

add_executable(mvdm-command-guest-launch-test "${CMAKE_CURRENT_LIST_DIR}/command_guest_launch.c")
add_executable(guest-application-test "${CMAKE_CURRENT_LIST_DIR}/application.c")
add_executable(guest-launch-directory-test "${CMAKE_CURRENT_LIST_DIR}/launch_directory_test.c")
foreach(target IN ITEMS mvdm-command-guest-launch-test guest-application-test guest-launch-directory-test)
  set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/compat-command-tests")
  target_compile_options(${target} PRIVATE /W4 /WX)
  target_link_libraries(${target} PRIVATE command-path-test-inputs)
endforeach()
add_custom_target(command-path-contracts DEPENDS
  mvdm-command-guest-launch-test guest-application-test guest-launch-directory-test)
add_test(NAME mvdm-command-guest-launch COMMAND mvdm-command-guest-launch-test)

set(application_fixture "${CMAKE_CURRENT_BINARY_DIR}/application-inputs")
file(MAKE_DIRECTORY "${application_fixture}/drive/WORK/SKIP.EXE")
foreach(image IN ITEMS APP.EXE WORK/ORDER.COM WORK/ORDER.EXE WORK/LOCAL.PIF LOCAL.COM
    BATCH.BAT SHORT.PIF WORK/RAW WORK/LATE LATE.COM SKIP.EXE WORK/HERE.EXE BIN.1/FILE.EXE
    "Program Files/APP.EXE" é/OEM.EXE)
  file(CONFIGURE OUTPUT "${application_fixture}/drive/${image}" CONTENT "Lookup-only fixture\n")
endforeach()
file(TO_NATIVE_PATH "${application_fixture}/drive" application_drive)
file(CONFIGURE OUTPUT "${application_fixture}/mapped.ini" CONTENT "[Drives]\nC=@application_drive@\n" @ONLY)
string(ASCII 239 187 191 unsupported_bom)
file(CONFIGURE OUTPUT "${application_fixture}/unsupported.ini"
  CONTENT "@unsupported_bom@[Drives]\nC=@application_drive@\n" @ONLY)
add_test(NAME compat-guest-application-lookup COMMAND guest-application-test "${application_fixture}/mapped.ini")
add_test(NAME compat-guest-application-bom COMMAND guest-application-test "${application_fixture}/unsupported.ini" reject)
file(TO_NATIVE_PATH "${application_fixture}/drive/WORK" application_work)
add_test(NAME compat-guest-launch-directory COMMAND guest-launch-directory-test
  "${application_fixture}/mapped.ini" "${application_work}")
foreach(profile IN ITEMS reject missing direct direct-path direct-missing)
  add_test(NAME "compat-guest-launch-${profile}" COMMAND guest-launch-directory-test
    "${application_fixture}/mapped.ini" "${application_work}" "${profile}")
endforeach()
