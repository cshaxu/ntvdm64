cmake_minimum_required(VERSION 3.20)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(lib_win32_tests C)
endif()
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
enable_testing()
add_subdirectory(process-hook process-hook/portable)

add_library(lib-win32-test-providers STATIC
  "${ROOT}/src/lib-win32/handle/duplicate.c"
  "${ROOT}/src/lib-win32/pipe/pipe_pair.c"
  "${ROOT}/src/lib-win32/pipe/pipe_transfer.c"
  "${ROOT}/src/lib-win32/process-image/image.c"
  "${ROOT}/src/lib-win32/process-observation/observation.c"
  "${ROOT}/src/lib-win32/process-launch/attributes.c"
  "${ROOT}/src/lib-win32/process-image/native_image.c")
target_link_libraries(lib-win32-test-providers PUBLIC ntdll)
target_include_directories(lib-win32-test-providers PUBLIC "${ROOT}/src")
target_compile_definitions(lib-win32-test-providers PUBLIC _WIN32_WINNT=0x0A00)
set(component_fixtures file/identity_test handle/duplicate_test pipe/pipe_pair_test pipe/pipe_transfer_test
    process-image/image_test process-image/access_test process-launch/attributes_test
    process-launch/child_test
    process-observation/console_members_test process-observation/observation_failure_test
    process-observation/observation_test rpc/local_binding_test rpc/peer_test)
if(MSVC)
  # The production thread wrapper uses Microsoft structured exception handling.
  target_sources(lib-win32-test-providers PRIVATE "${ROOT}/src/lib-win32/thread/thread.c")
  list(APPEND component_fixtures thread/thread_test)
endif()
set(shared_tests)
foreach(fixture IN LISTS component_fixtures)
  string(REGEX REPLACE "_test$" "" role "${fixture}")
  string(REPLACE "/" "." case "lib-win32.${role}")
  string(REGEX REPLACE "[/_]" "-" name "lib-win32-test-${role}")
  add_executable(${name} "${fixture}.c")
  target_link_libraries(${name} PRIVATE lib-win32-test-providers)
  add_test(NAME ${case} COMMAND ${name})
  set_tests_properties(${case} PROPERTIES TIMEOUT 30)
  list(APPEND shared_tests ${name})
endforeach()
target_sources(lib-win32-test-file-identity PRIVATE
  "${ROOT}/src/lib-win32/file/identity.c" "${ROOT}/src/lib-win32/file/native_path.c")
target_compile_options(lib-win32-test-file-identity PRIVATE
  "/FI${ROOT}/test/support/unit/file_identity_mock.h")
foreach(fixture link payload payload_test payload_direct)
  set(case "lib-win32.process-hook.${fixture}")
  string(REPLACE "_" "-" name "lib-win32-test-process-hook-${fixture}")
  add_executable(${name} "process-hook/${fixture}.c")
  target_link_libraries(${name} PRIVATE lib-win32-test-process-hook)
  if(fixture STREQUAL "payload_direct")
    add_test(NAME ${case} COMMAND ${name} "$<TARGET_FILE:${name}>")
  else()
    add_test(NAME ${case} COMMAND ${name})
  endif()
  # Each test owns its child and handles. No shared mutable fixture.
  set_tests_properties(${case} PROPERTIES TIMEOUT 60)
  list(APPEND shared_tests ${name})
endforeach()
target_sources(lib-win32-test-process-hook-link PRIVATE ../support/process-hook/late_patch.c ../support/process-hook/late_guard.c)
add_executable(lib-win32-test-process-hook-late-guard-race process-hook/late_guard_race.c
  ../support/process-hook/late_guard.c)
target_include_directories(lib-win32-test-process-hook-late-guard-race PRIVATE "${ROOT}/src")
target_compile_definitions(lib-win32-test-process-hook-late-guard-race PRIVATE PROCESS_HOOK_LATE_GUARD_TEST _WIN32_WINNT=0x0A00)
add_test(NAME lib-win32.process-hook.late_guard_race COMMAND lib-win32-test-process-hook-late-guard-race)
set_tests_properties(lib-win32.process-hook.late_guard_race PROPERTIES TIMEOUT 30)
add_executable(lib-win32-test-process-image-image-machine process-image/image_machine_test.c)
target_link_libraries(lib-win32-test-process-image-image-machine PRIVATE lib-win32-test-providers)
add_executable(lib-win32-test-process-hook-cross-payload process-hook/cross_payload.c)
target_link_libraries(lib-win32-test-process-hook-cross-payload PRIVATE lib-win32-test-process-hook)
add_library(lib-win32-test-process-hook-cross-helper SHARED process-hook/cross_helper.c
  process-hook/cross_helper.def)
set_target_properties(lib-win32-test-process-hook-cross-helper PROPERTIES PREFIX "" OUTPUT_NAME "cross-helper")
target_link_libraries(lib-win32-test-process-hook-cross-helper PRIVATE lib-win32-test-process-hook)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
  target_link_options(lib-win32-test-process-hook-payload-direct PRIVATE -municode)
  target_link_options(lib-win32-test-process-hook-cross-payload PRIVATE -municode)
  target_link_options(lib-win32-test-process-image-image-machine PRIVATE -municode)
endif()
add_custom_target(lib-win32-unit-test-binaries DEPENDS ${shared_tests}
  lib-win32-test-process-hook-late-guard-race)
add_custom_target(lib-win32-matrix DEPENDS lib-win32-test-process-hook-payload-direct
  lib-win32-test-process-image-image-machine lib-win32-test-process-hook-cross-payload lib-win32-test-process-hook-cross-helper)
add_custom_target(lib-win32-tests DEPENDS lib-win32-unit-test-binaries lib-win32-matrix)
