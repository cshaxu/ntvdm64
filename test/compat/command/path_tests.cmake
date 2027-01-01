add_executable(compat-command-guest-launch-test command/guest_launch_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/command/command_vm_capture.c")
add_executable(compat-guest-fs-application-test guest-fs/application_test.c)
add_executable(compat-guest-fs-path-contracts guest-fs/guest_path_contracts_test.c)
foreach(target IN ITEMS compat-command-guest-launch-test compat-guest-fs-application-test compat-guest-fs-path-contracts)
  target_include_directories(${target} PRIVATE "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/src/compat/include" "${CMAKE_SOURCE_DIR}/src/compat/xp-abi")
  target_compile_options(${target} PRIVATE /W4 /WX)
  target_link_libraries(${target} PRIVATE ntdll user32 pathcch)
endforeach()
add_custom_target(compat-command-path-contracts DEPENDS
  compat-command-guest-launch-test compat-guest-fs-application-test compat-guest-fs-path-contracts)
add_test(NAME compat.command.guest_launch COMMAND compat-command-guest-launch-test)
add_test(NAME compat.guest-fs.application_lookup COMMAND compat-guest-fs-application-test)
add_test(NAME compat.guest-fs.drive_boundary COMMAND compat-guest-fs-path-contracts)
