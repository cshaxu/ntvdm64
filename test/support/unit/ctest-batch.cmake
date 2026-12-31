# Reuse the exact objects of each standalone program. Keeping each unit in
# its own module isolates duplicate symbols and resets private CRT/static
# state on unload. Tests requiring process startup or death stay standalone.
add_executable(ctest-batch EXCLUDE_FROM_ALL test/support/unit/ctest_batch.c)
target_compile_options(ctest-batch PRIVATE /W4 /WX)
function(unit_module group target signature)
  set(module ctest-${target})
  add_library(${module} MODULE EXCLUDE_FROM_ALL "$<TARGET_OBJECTS:${target}>")
  set_target_properties(${module} PROPERTIES LINKER_LANGUAGE C)
  get_property(libraries TARGET ${target} PROPERTY LINK_LIBRARIES)
  if(libraries)
    target_link_libraries(${module} PRIVATE ${libraries})
  endif()
  get_property(options TARGET ${target} PROPERTY LINK_OPTIONS)
  if(signature STREQUAL "wmain")
    set(entry wmain)
  else()
    set(entry main)
  endif()
  target_link_options(${module} PRIVATE ${options} "/EXPORT:ctest_${signature}=${entry}")
  if(group)
    add_dependencies(${group} ctest-batch ${module})
  else()
    set_property(TARGET ${target} PROPERTY NTVDM_CASE_MODULE ${module})
    add_dependencies(${module} ctest-batch)
  endif()
endfunction()

# Process-directory probes use either the running image or private mocks.
# Worker probes join before return. Keep the real FreeConsole/AllocConsole
# transaction and process-fatal contracts separate.
foreach(owner IN ITEMS lib kvm)
  set(dir "${CMAKE_SOURCE_DIR}/test/${owner}")
  get_property(cases DIRECTORY "${dir}" PROPERTY TESTS)
  foreach(name IN LISTS cases)
    get_property(target TEST "${name}" DIRECTORY "${dir}" PROPERTY SHARED_TEST_TARGET)
    if(NOT target OR NOT (
        name MATCHES "^lib[.](base|types|ini|storage|audio/midi|audio/pcm/(linux|win32)|window/linux|window/win32/modifier_state|console/linux)(/|$)" OR
        name MATCHES "^lib[.]console/(lib_console|lib_console_event_gate|console_blocking_gate|win32/console_reader_failure)$" OR
        name MATCHES "^lib[.]console-broker/(broker_failure_output|broker_blocking_gate|console_broker)$" OR
        name MATCHES "^kvm[.](base|session/session)(/|$)" OR
        name MATCHES "^kvm[.]window/(geometry|window_failure_output|kvm_leaf_control_capacity|component|kvm_window_capture_contract|kvm_frame_damage_mouse|kvm_input_admission|window_keyboard_lifetime)$" OR
        name MATCHES "^kvm[.]console/(console_failure_output|worker_unavailable|kvm_console_retirement_barrier|console_keyboard_lifetime)$"))
      continue()
    endif()
    if(TARGET unit-${target})
      set(target unit-${target})
    endif()
    unit_module(shared-${owner}-tests ${target} void)
    set_property(TEST "${name}" DIRECTORY "${dir}" PROPERTY NTVDM_UNIT_MODULE ON)
  endforeach()
endforeach()
# The thread fixture joins every user on success. Forced retirement
# terminates the process on failure and invalidates the whole batch.
unit_module(compat-guest-fs-search-tests compat-guest-fs-path-concurrency wmain)
unit_module(compat-guest-fs-search-tests compat-guest-fs-search-core wmain)
unit_module(compat-command-path-contracts compat-command-guest-launch-test void)
unit_module(compat-command-path-contracts compat-guest-fs-path-contracts wmain)
unit_module(compat-command-path-contracts compat-guest-fs-application-test wmain)
unit_module(compat-command-path-contracts compat-command-launch-directory-test main)
set(dir "${CMAKE_SOURCE_DIR}/test/compat")
get_property(cases DIRECTORY "${dir}" PROPERTY TESTS)
foreach(name IN LISTS cases)
  if(name MATCHES "^compat[.](guest-fs[.](contract_|application_|search_core$|path_concurrency$)|command[.](guest_launch$|launch_))")
    set_property(TEST "${name}" DIRECTORY "${dir}" PROPERTY NTVDM_UNIT_MODULE ON)
  endif()
endforeach()

# Each profile reopens a fresh module. Its private file state, provider
# pointers and failure flags cannot leak to the next scenario.
unit_module(mvdm-host-dos-tests mvdm-host-dos-service-test main)
foreach(profile IN ITEMS environment-pages environment-replay handle-pages)
  set_property(TEST mvdm-host.dos.${profile} DIRECTORY test/mvdm-host/dos PROPERTY NTVDM_UNIT_MODULE ON)
endforeach()

foreach(role IN ITEMS file.identity file.output process-image.access pipe.pipe_pair pipe.pipe_transfer process-launch.attributes
    process-observation.observation process-observation.console_members process-observation.observation_failure rpc.async_call rpc.local_binding rpc.peer thread.thread)
  string(REGEX REPLACE "[._]" "-" stem "${role}")
  unit_module(lib-win32-unit-test-binaries lib-win32-test-${stem} void)
  set_property(TEST lib-win32.${role} DIRECTORY test/lib-win32 PROPERTY NTVDM_UNIT_MODULE ON)
endforeach()

# F-layer executable owners without a separate aggregate target.
unit_module("" monitor-trace-view-test void)
unit_module("" ntvwm-native-text-test void)
unit_module("" run16-image-admission-test void)
unit_module("" mvdm-command-capture-test main)
set_property(TEST ntmon-exe.trace.view DIRECTORY test/ntmon-exe PROPERTY NTVDM_UNIT_MODULE ON)
set_property(TEST ntvwm-exe.native.text DIRECTORY test/ntvwm-exe PROPERTY NTVDM_UNIT_MODULE ON)
set_property(TEST run16-exe.image.admission DIRECTORY test/run16-exe PROPERTY NTVDM_UNIT_MODULE ON)
set_property(TEST ntvdm-exe.command.capture DIRECTORY test/ntvdm-exe/command PROPERTY NTVDM_UNIT_MODULE ON)

foreach(role IN ITEMS console.fault_dialog wow.hard_error worker.host_context guest-fs.directory command.dispatch worker.termination worker.control_wait worker.pcm worker.debug_registers vm.provider vm.text vm.ingress vm.wake vm.notification
    guest-fs.package_load runtime.rtl_status console.video_buffer console.text_video_binding console.relative_mouse_bridge)
  string(REGEX REPLACE "[._]" "-" stem "${role}")
  unit_module(compat-module-tests compat-${stem}-test void)
  set_property(TEST compat.${role} DIRECTORY test/compat PROPERTY NTVDM_UNIT_MODULE ON)
endforeach()
