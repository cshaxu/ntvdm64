add_library(compat-command-path-test-inputs STATIC
  "${CMAKE_SOURCE_DIR}/src/compat/command/command_vm_capture.c")
target_include_directories(compat-command-path-test-inputs PUBLIC
  "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/compat/include")
target_compile_options(compat-command-path-test-inputs PRIVATE /W4 /WX)
target_link_libraries(compat-command-path-test-inputs PUBLIC compat-guest-fs-file-test-inputs ntdll user32)

add_executable(compat-command-guest-launch-test "${CMAKE_CURRENT_SOURCE_DIR}/command/guest_launch_test.c")
add_executable(compat-guest-fs-application-test "${CMAKE_CURRENT_SOURCE_DIR}/guest-fs/application_test.c")
add_executable(compat-command-launch-directory-test "${CMAKE_CURRENT_SOURCE_DIR}/command/launch_directory_test.c")
foreach(target IN ITEMS compat-command-guest-launch-test compat-guest-fs-application-test compat-command-launch-directory-test)
  set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/compat-command-tests")
  target_compile_options(${target} PRIVATE /W4 /WX)
  target_link_libraries(${target} PRIVATE compat-command-path-test-inputs)
endforeach()
add_custom_target(compat-command-path-contracts DEPENDS
  compat-command-guest-launch-test compat-guest-fs-application-test compat-command-launch-directory-test)
add_test(NAME "compat.command.guest_launch" COMMAND compat-command-guest-launch-test)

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
add_test(NAME "compat.guest-fs.application_lookup" COMMAND compat-guest-fs-application-test "${application_fixture}/mapped.ini")
add_test(NAME "compat.guest-fs.application_bom" COMMAND compat-guest-fs-application-test "${application_fixture}/unsupported.ini" reject)
file(TO_NATIVE_PATH "${application_fixture}/drive/WORK" application_work)
add_test(NAME "compat.command.launch_directory" COMMAND compat-command-launch-directory-test
  "${application_fixture}/mapped.ini" "${application_work}")
foreach(profile IN ITEMS reject missing direct direct-path direct-missing)
  add_test(NAME "compat.command.launch_${profile}" COMMAND compat-command-launch-directory-test
    "${application_fixture}/mapped.ini" "${application_work}" "${profile}")
endforeach()
