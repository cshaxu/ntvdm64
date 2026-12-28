cmake_minimum_required(VERSION 3.27)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/../BuildTree.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
set(CMAKE_TRY_COMPILE_CONFIGURATION Release)
project(ntvdm_fixtures LANGUAGES C)
if(NOT MSVC OR NOT NTVDM_ARCH MATCHES "^(x86|x64)$")
  message(FATAL_ERROR "Select the MSVC x86 or x64 fixture toolchain")
endif()
if((NTVDM_ARCH STREQUAL "x86" AND NOT CMAKE_SIZEOF_VOID_P EQUAL 4) OR
   (NTVDM_ARCH STREQUAL "x64" AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8))
  message(FATAL_ERROR "Fixture architecture/toolchain mismatch")
endif()
set(CMAKE_C_FLAGS "" CACHE STRING "Explicit fixture profile" FORCE)
set(CMAKE_C_FLAGS_RELEASE "" CACHE STRING "Explicit fixture profile" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")
set(NTVDM_OLE_PROVIDER "" CACHE STRING "Exact WOW32 build directory")
if(NTVDM_OLE_PROVIDER)
  if(NOT NTVDM_ARCH STREQUAL "x86")
    message(FATAL_ERROR "The WOW32 OLE peer requires x86")
  endif()
  include(win16-ole-peer.cmake)
  return()
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../SharedKvm.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/guest-probes.cmake")

ntvdm_sas_projection(guest-memory-coordination.c)
set_source_files_properties("${CMAKE_BINARY_DIR}/guest-memory-coordination.c"
  PROPERTIES COMPILE_OPTIONS /Gy)

function(fixture_objects name)
  set(sources)
  foreach(source IN LISTS ARGN)
    if(NOT IS_ABSOLUTE "${source}")
      set(source "${NTVDM_REPO}/${source}")
    endif()
    list(APPEND sources "${source}")
  endforeach()
  list(REMOVE_DUPLICATES sources)
  add_library(${name}_objects OBJECT ${sources})
  set_target_properties(${name}_objects PROPERTIES EXCLUDE_FROM_ALL TRUE)
  target_compile_options(${name}_objects PRIVATE /nologo /TC /W4 /Gy /std:c11)
  target_include_directories(${name}_objects PRIVATE
    "${NTVDM_REPO}/src" "${NTVDM_REPO}/src/compat/xp-abi" "${NTVDM_REPO}/src/ntvdm-exe/softpc")
endfunction()

function(fixture name link_mode)
  # Named OBJECT inputs keep their exact position in the custom link line.
  set(sources)
  set(shared)
  foreach(input IN LISTS ARGN)
    if(input MATCHES "^@(.+)$")
      list(LENGTH sources index)
      list(PREPEND shared "${index},$<TARGET_OBJECTS:${CMAKE_MATCH_1}_objects>")
    else()
      list(APPEND sources "${input}")
    endif()
  endforeach()
  fixture_objects(${name} ${sources})
  set(objects "$<TARGET_OBJECTS:${name}_objects>")
  foreach(entry IN LISTS shared)
    set(objects "$<LIST:INSERT,${objects},${entry}>")
  endforeach()
  if(name MATCHES "^(win31-probe-paths|wow-mine-host|wow-sol-gameplay|wow-latency-[0-9]+)$")
    list(APPEND objects "$<TARGET_FILE:lib-storage>" "$<TARGET_FILE:lib-base>")
  endif()
  if(NTVDM_ARCH STREQUAL "x86")
    set(fixture_manifest ${NTVDM_X86_HOST_MANIFEST})
  endif()
  # Preserve each runner's original CL-driven or explicit LINK library policy.
  if(link_mode STREQUAL "CL")
    set(link "${CMAKE_C_COMPILER}" /nologo /MT "/Fe${name}.exe")
    set(tail /link /OPT:REF "/MAP:${name}.exe.map"
      "$<TARGET_PROPERTY:${name}_objects,FIXTURE_LIBRARIES>")
  else()
    set(link "${CMAKE_LINKER}" /nologo /OPT:REF "/OUT:${name}.exe" "/MAP:${name}.exe.map")
    set(tail kernel32.lib "$<TARGET_PROPERTY:${name}_objects,FIXTURE_LIBRARIES>")
    if(link_mode STREQUAL "LINKDEFAULT")
      set(tail "$<TARGET_PROPERTY:${name}_objects,FIXTURE_LIBRARIES>")
    endif()
  endif()
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/${name}.exe"
    COMMAND ${link} ${objects} ${tail} ${fixture_manifest}
    DEPENDS ${name}_objects ${objects}
    BYPRODUCTS "${CMAKE_BINARY_DIR}/${name}.exe.map" ${${name}_link_byproducts}
    COMMAND_EXPAND_LISTS VERBATIM)
  add_custom_target(${name} DEPENDS "${CMAKE_BINARY_DIR}/${name}.exe")
endfunction()
if(NTVDM_ARCH STREQUAL "x86")
  fixture(ccpu-alu-oracle CL test/integration/observation/ccpu_alu_oracle.c)
endif()
fixture(lib-win32-test-process-image-application-search CL test/lib-win32/process-image/application_search_test.c
  src/lib-win32/process-image/application_search.c src/lib-win32/process-image/application.c)
set_property(TARGET lib-win32-test-process-image-application-search_objects PROPERTY FIXTURE_LIBRARIES shell32.lib)
fixture(common-native-hook-packet CL test/common/native-hook/packet_test.c src/common/native-hook/packet.c)
set_property(TARGET common-native-hook-packet_objects PROPERTY COMPILE_OPTIONS /nologo /std:c11)
target_compile_definitions(common-native-hook-packet_objects PRIVATE UNICODE _UNICODE _WIN32_WINNT=0x0A00)
fixture(common-codec-native-launch CL test/common/codec/native_launch_test.c src/common/codec/native_launch.c)
fixture(worker-base-channel CL test/worker-base/channel_test.c src/worker-base/channel.c)
# The guest TEB implementation is portable. Its production thread startup and
# x86 PEB layout are not part of the dual-architecture RTL/printer fixtures.
ntvdm_source_projection(guest-teb.c "${NTVDM_REPO}/src/compat/runtime/guest_threads.c"
  "static __declspec(thread) guest_teb_view compat_runtime_local_teb;" "static int compat_runtime_ready;"
  "#include \"compat/runtime/thread_context_interface.h\"\n#undef NtCurrentTeb\n" TRUE)
fixture_objects(rtl_input "${CMAKE_BINARY_DIR}/guest-teb.c")
fixture(rtl-counted-oem CL test/compat/guest-fs/rtl_counted_oem_test.c src/compat/guest-fs/guest_oem.c src/compat/guest-fs/guest_fs.c @rtl_input)
set_property(TARGET rtl-counted-oem_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib pathcch.lib)
fixture(monitor-printer CL test/compat/worker/monitor_printer_test.c
  src/compat/worker/monitor.c @rtl_input)
set_property(TARGET monitor-printer_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib advapi32.lib)
fixture(audio-output-observer CL test/integration/audio-output/audio_output_observer.c)
set_property(TARGET audio-output-observer_objects PROPERTY FIXTURE_LIBRARIES ole32.lib uuid.lib winmm.lib mmdevapi.lib)
fixture(logon-environment CL test/integration/observation/logon_environment.c)
set_property(TARGET logon-environment_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4 /WX)
set_property(TARGET logon-environment_objects PROPERTY FIXTURE_LIBRARIES userenv.lib advapi32.lib)
include(wow-host-contracts.cmake)
include(redir-contracts.cmake)
include(wow-idle.cmake)
include(wow-mine.cmake)
if(NTVDM_ARCH STREQUAL "x86")
  fixture(forcedos-parent CL test/integration/dos/forcedos_parent_probe.c)
  add_dependencies(guest-forcedos forcedos-parent wow-generic-normal)
endif()
include(wow-latency.cmake)
include(wow-ui-probes.cmake)
include(media-owner.cmake)
include(win95-probes.cmake)
if(NTVDM_ARCH STREQUAL "x64")
  fixture(suite-desktop LINK test/support/suite_desktop.c)
  target_compile_options(suite-desktop_objects PRIVATE /WX)
  set_property(TARGET suite-desktop_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
endif()
set(observer_targets)
foreach(pair IN ITEMS "console-startup-observer|test/integration/observation/console_startup_observer"
    "wow-exception-observer|test/integration/observation/wow_exception_observer"
    "input-milestone-test|test/support/input_milestone_test" "worker-window-snapshot|test/integration/observation/worker_window_snapshot"
    "run16-direct-command-observer|test/integration/native-launcher/run16_direct_command_observer"
    "terminal-observer|test/integration/observation/console_terminal_observer")
  string(REPLACE "|" ";" parts "${pair}")
  list(GET parts 0 name)
  list(GET parts 1 source)
  fixture(${name} LINK "${source}.c")
  set_property(TARGET ${name}_objects PROPERTY COMPILE_OPTIONS
    /nologo /TC /W4 /std:c11)
  if(NOT name STREQUAL "terminal-observer")
    target_compile_options(${name}_objects PRIVATE /WX /wd4201)
  endif()
  target_compile_definitions(${name}_objects PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_include_directories(${name}_objects PRIVATE
    "${NTVDM_REPO}/src/ntcon-exe")
  target_link_libraries(${name}_objects PRIVATE lib-types)
  set_property(TARGET ${name}_objects PROPERTY FIXTURE_LIBRARIES "user32.lib;dbghelp.lib")
  if(name STREQUAL "console-startup-observer")
    target_sources(${name}_objects PRIVATE "${NTVDM_REPO}/src/common/base-srv/scope.c")
    set_property(TARGET ${name}_objects APPEND PROPERTY FIXTURE_LIBRARIES rpcrt4.lib advapi32.lib)
  endif()
  list(APPEND observer_targets ${name})
endforeach()
if(NTVDM_ARCH STREQUAL "x86")
  fixture(clean-console-command-integration LINK test/integration/native-console/clean_console_command_integration.c)
  set_property(TARGET clean-console-command-integration_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX)
  set_property(TARGET clean-console-command-integration_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  list(APPEND observer_targets clean-console-command-integration)
endif()
add_custom_target(observation-tools DEPENDS ${observer_targets})
if(NTVDM_ARCH STREQUAL "x86")
  set_property(SOURCE "${NTVDM_REPO}/src/mvdm-host/suballoc/suballoc.c" APPEND PROPERTY COMPILE_DEFINITIONS i386)
  fixture(suballoc_lifecycle_fixture LINK src/mvdm-host/suballoc/suballoc.c
    test/mvdm-host/suballoc/suballoc_lifecycle_fixture.c)
  set_property(TARGET suballoc_lifecycle_fixture_objects PROPERTY COMPILE_OPTIONS
    /nologo /TC /W4 "/FI${NTVDM_REPO}/src/compat/xp-abi/nt.h")
  target_compile_definitions(suballoc_lifecycle_fixture_objects PRIVATE WIN32 WINNT)
  foreach(path IN ITEMS src/mvdm-host/inc src/compat/include src/compat/xp-abi)
    target_include_directories(suballoc_lifecycle_fixture_objects PRIVATE "${NTVDM_REPO}/${path}")
  endforeach()
  set_property(TARGET suballoc_lifecycle_fixture_objects PROPERTY FIXTURE_LIBRARIES
    "libcmt.lib;libvcruntime.lib;libucrt.lib")
  add_custom_target(suballoc-lifecycle DEPENDS suballoc_lifecycle_fixture)
endif()
fixture(ntioapi_native_fixture LINK src/compat/guest-fs/guest_file_nt.c test/compat/xp-abi/ntioapi_native_test.c)
set_property(TARGET ntioapi_native_fixture_objects PROPERTY COMPILE_OPTIONS
  /nologo /TC /W4 /std:c11 /we4013)
set_property(TARGET ntioapi_native_fixture_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib)
fixture(vdm_control_fixture LINK test/compat/xp-abi/vdm_control_test.c src/compat/worker/monitor.c @rtl_input)
set_property(TARGET vdm_control_fixture_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib)
set_property(TARGET vdm_control_fixture_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4)
set_source_files_properties("${NTVDM_REPO}/test/compat/xp-abi/vdm_control_test.c"
  PROPERTIES COMPILE_OPTIONS /std:c11)
foreach(path IN ITEMS src/compat/include src/compat/xp-abi)
  target_include_directories(vdm_control_fixture_objects PRIVATE "${NTVDM_REPO}/${path}")
endforeach()
add_custom_target(system-fixtures DEPENDS ntioapi_native_fixture vdm_control_fixture)
if(NTVDM_ARCH STREQUAL "x86")
  fixture(dos_find_layout_fixture LINKDEFAULT test/mvdm-host/dos/dem/dos_find_layout_test.c)
  set_property(TARGET dos_find_layout_fixture_objects PROPERTY COMPILE_OPTIONS
    /nologo /TC /W4 /std:c11 "/FI${NTVDM_REPO}/src/compat/xp-abi/nt.h")
  foreach(path IN ITEMS src/compat/include src/mvdm-host/dos/dem src/mvdm-host/inc
      src/compat/xp-abi
      src/mvdm-host/softpc.new/base/inc src/mvdm-host/softpc.new/host/inc)
    target_include_directories(dos_find_layout_fixture_objects PRIVATE "${NTVDM_REPO}/${path}")
  endforeach()
  add_dependencies(system-fixtures dos_find_layout_fixture)
endif()
if(NTVDM_ARCH STREQUAL "x86")
  foreach(pair IN ITEMS "S34N|test/integration/command-stream/command_native_child_fixture.c"
      "S34E|test/integration/command-stream/command_stream_echo_fixture.c"
      "command-stream-observer|test/integration/command-stream/command_stream_observer.c"
      "keymouse-capability-observer|test/integration/observation/keymouse_capability_observer.c")
    string(REPLACE "|" ";" parts "${pair}")
    list(GET parts 0 name)
    list(GET parts 1 source)
    fixture(${name} CL "${source}")
    set_property(TARGET ${name}_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4)
    set_property(TARGET ${name}_objects PROPERTY FIXTURE_LIBRARIES kernel32.lib)
    if(NOT name STREQUAL "keymouse-capability-observer")
      target_compile_options(${name}_objects PRIVATE /WX /O2)
    endif()
    if(name STREQUAL "S34E" OR name STREQUAL "keymouse-capability-observer")
      set_property(TARGET ${name}_objects APPEND PROPERTY FIXTURE_LIBRARIES user32.lib)
    endif()
  endforeach()
  add_custom_target(command-tools DEPENDS S34N S34E command-stream-observer)
  add_dependencies(guest-keymouse keymouse-capability-observer)
  add_custom_target(memory-profiles DEPENDS guest-ems guest-xms-common guest-xms-default
    guest-xms-reserved guest-xms-normal guest-xms-fault)
endif()
set(memory_provider_sources src/compat/guest-memory/lease.c
  src/compat/worker/host_context.c "${CMAKE_BINARY_DIR}/guest-memory-coordination.c")
# These CL tests share one provider profile. DEM and location use C11.
fixture_objects(memory_lease src/compat/guest-memory/lease.c)
fixture_objects(memory_context src/compat/worker/host_context.c)
fixture_objects(memory_coordination "${CMAKE_BINARY_DIR}/guest-memory-coordination.c")
set(memory_provider @memory_lease @memory_context @memory_coordination)
fixture(base-console-handle-contract CL test/compat/base/handle_test.c
  src/compat/base/launch_dispatch.c)
set_property(TARGET base-console-handle-contract_objects PROPERTY FIXTURE_LIBRARIES user32.lib ntdll.lib)
fixture(guest_memory_lease_boundary_test CL test/compat/guest-memory/guest_memory_lease_boundary_test.c
  @memory_lease)
fixture(guest_memory_lease_test CL test/ntvdm-exe/session/guest_memory_lease_test.c
  src/ntvdm-exe/session/session.c ${memory_provider})
fixture(guest_memory_coordination_test CL test/mvdm-host/softpc-new/base/ccpu386/guest_memory_coordination_test.c ${memory_provider})
ntvdm_source_projection(dem-handle-io.inc "${NTVDM_REPO}/src/mvdm-host/dos/dem/demhndl.c"
  "VOID demRead (VOID)" "/* demChgFilePtr -" "" TRUE)
fixture(dem_handle_io_test LINKDEFAULT test/mvdm-host/dos/dem/dem_handle_io_test.c ${memory_provider_sources})
target_include_directories(dem_handle_io_test_objects PRIVATE "${CMAKE_BINARY_DIR}")
target_compile_options(dem_handle_io_test_objects PRIVATE /std:c11)
add_custom_target(guest-memory DEPENDS dem_handle_io_test guest_memory_lease_boundary_test
  guest_memory_lease_test guest_memory_coordination_test guest_location_test)
fixture(redirector_async_publication_test LINK
  test/compat/redirector/async_publication_test.c
  src/compat/redirector/redirector_async.c src/compat/worker/host_context.c
  src/compat/guest-memory/lease.c
  src/compat/runtime/guest_threads.c src/lib-win32/thread/thread.c)
target_compile_options(redirector_async_publication_test_objects PRIVATE /std:c11)
set_property(TARGET redirector_async_publication_test_objects PROPERTY FIXTURE_LIBRARIES ntdll.lib)
add_custom_target(redirector-async DEPENDS redirector_async_publication_test)

# The former T280 and T282 generators compiled the exact same source fixture.
fixture(guest_location_test LINKDEFAULT
  test/mvdm-host/softpc-new/base/ccpu386/guest_location_test.c ${memory_provider_sources})
target_compile_options(guest_location_test_objects PRIVATE /std:c11)
add_custom_target(guest-location DEPENDS guest_location_test)
set(callback_control_sources test/compat/wow/callback_frame_lease_test.c
  src/compat/wow/callback.c)
fixture(wow_callback_frame_test LINKDEFAULT ${callback_control_sources})
target_compile_options(wow_callback_frame_test_objects PRIVATE /std:c11 /WX)
target_include_directories(wow_callback_frame_test_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
add_custom_target(wow-callback-frame DEPENDS wow_callback_frame_test)
if(NTVDM_ARCH STREQUAL "x86")
  fixture(wow_callback_frame_abi_test CL ${callback_control_sources})
  target_compile_options(wow_callback_frame_abi_test_objects PRIVATE /Gz /std:c11 /WX)
  target_compile_definitions(wow_callback_frame_abi_test_objects PRIVATE CHECK_WOW_STACK)
  target_include_directories(wow_callback_frame_abi_test_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
  add_custom_target(wow-callback-frame-abi DEPENDS wow_callback_frame_abi_test)
endif()

add_custom_target(redirector-contract DEPENDS redirector_async_publication_test)
if(NTVDM_ARCH STREQUAL "x86")
  add_library(redirector_original_objects OBJECT
    "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrnmpipe.c"
    "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrputil.c"
    "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrdisp.c"
    "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrmisc.c"
    "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrmslot.c"
    "${NTVDM_REPO}/src/mvdm-host/dos/command/cmdredir.c"
    "${NTVDM_REPO}/src/compat/redirector/redirector_local.c")
  set_target_properties(redirector_original_objects PROPERTIES EXCLUDE_FROM_ALL TRUE)
  target_compile_options(redirector_original_objects PRIVATE /nologo /TC /W4 /Gy /std:c11
    "/FI${NTVDM_REPO}/src/compat/xp-abi/nt.h"
    "/FI${NTVDM_REPO}/src/compat/include/thread_start_compat.h")
  target_compile_definitions(redirector_original_objects PRIVATE WIN32 WINNT NTVDM VDMREDIR_DLL CPU_40_STYLE CCPU)
  foreach(path IN ITEMS src src/ntvdm-exe/softpc src/mvdm-host/inc src/mvdm-host/vdmredir src/mvdm-host/dos/command
      src/compat/xp-abi
      src/mvdm-host/softpc.new/base/inc src/mvdm-host/softpc.new/host/inc
      src/compat/include)
    target_include_directories(redirector_original_objects PRIVATE "${NTVDM_REPO}/${path}")
  endforeach()
  add_dependencies(redirector-contract redirector_original_objects)
  fixture(xms_mapped_memory_test LINKDEFAULT
    test/mvdm-host/xms-486/xms_mapped_memory_fixture.c
    src/mvdm-host/suballoc/suballoc.c src/mvdm-host/xms.486/xmsmemr.c)
  target_compile_options(xms_mapped_memory_test_objects PRIVATE /std:c11
    "/FI${NTVDM_REPO}/src/compat/xp-abi/nt.h")
  target_compile_definitions(xms_mapped_memory_test_objects PRIVATE WIN_32 CPU_40_STYLE)
  foreach(path IN ITEMS src/compat/include src/compat/xp-abi src/mvdm-host/xms.486
      src/mvdm-host/inc
      src/mvdm-host/softpc.new/host/inc src/mvdm-host/softpc.new/base/inc)
    target_include_directories(xms_mapped_memory_test_objects PRIVATE "${NTVDM_REPO}/${path}")
  endforeach()
  add_custom_target(xms-mapped DEPENDS xms_mapped_memory_test)
endif()

if(NTVDM_ARCH STREQUAL "x86")
  fixture(xms_startup_test LINKDEFAULT test/mvdm-host/xms-486/xms_init_fixture.c
    src/mvdm-host/xms.486/xms.c
    src/mvdm-host/xms.486/xmsmemr.c src/mvdm-host/suballoc/suballoc.c)
  target_compile_options(xms_startup_test_objects PRIVATE /std:c11
    "/FI${NTVDM_REPO}/src/compat/xp-abi/nt.h")
  target_compile_definitions(xms_startup_test_objects PRIVATE WIN32 WINNT WIN_32 CPU_40_STYLE DEVL)
  foreach(path IN ITEMS src/compat/include src/compat/xp-abi src/mvdm-host/inc
      src/mvdm-host/xms.486 src/mvdm-host/softpc.new/base/inc
      src/compat/xp-abi)
    target_include_directories(xms_startup_test_objects PRIVATE "${NTVDM_REPO}/${path}")
  endforeach()
  add_custom_target(xms-startup DEPENDS xms_startup_test)
endif()
ntvdm_source_projection(redirector-copy.inc
  "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c"
  "#define MVDM_SOFTPC_GUEST_MEMORY_COPY_CHUNK" "int mvdm_guest_location_copy_to_guest(" "" TRUE)
fixture(redirector_guest_copy_test LINKDEFAULT
  test/integration/compat/redirector_guest_copy_fixture.c src/compat/redirector/redirector_copy.c
  src/ntvdm-exe/redir/mvdm_redirector_worker_copy.c)
target_include_directories(redirector_guest_copy_test_objects PRIVATE "${CMAKE_BINARY_DIR}")
target_compile_options(redirector_guest_copy_test_objects PRIVATE /std:c11
  "/FI${NTVDM_REPO}/test/integration/compat/redirector_oem_fixture_binding.h")
target_compile_definitions(redirector_guest_copy_test_objects PRIVATE WIN_32 VDMREDIR_DLL CPU_40_STYLE)
foreach(path IN ITEMS src/compat/include src/mvdm-host/inc src/mvdm-host/vdmredir
    src/mvdm-host/dos/command src/mvdm-host/softpc.new/base/inc src/mvdm-host/softpc.new/host/inc
    src/compat/xp-abi)
  target_include_directories(redirector_guest_copy_test_objects PRIVATE "${NTVDM_REPO}/${path}")
endforeach()
add_library(redirector_query_objects OBJECT
  "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrnetapi.c"
  "${NTVDM_REPO}/src/mvdm-host/vdmredir/vrremote.c")
set_target_properties(redirector_query_objects PROPERTIES EXCLUDE_FROM_ALL TRUE)
foreach(property IN ITEMS COMPILE_DEFINITIONS INCLUDE_DIRECTORIES)
  get_target_property(profile redirector_guest_copy_test_objects ${property})
  set_property(TARGET redirector_query_objects PROPERTY ${property} "${profile}")
endforeach()
target_include_directories(redirector_query_objects PRIVATE "${NTVDM_REPO}/src/non-mvdm/public/internal/net/inc")
target_compile_options(redirector_query_objects PRIVATE /nologo /TC /W4 /Gy /std:c11)
add_custom_target(redirector-guest-copy DEPENDS redirector_guest_copy_test redirector_query_objects)
add_custom_target(redirector-capacity DEPENDS redirector_guest_copy_test)

fixture(redirector-lifecycle-test LINKDEFAULT test/mvdm-host/vdmredir/redirector_lifecycle_test.c
  src/mvdm-host/vdmredir/vrmisc.c src/mvdm-host/vdmredir/vrinit.c)
get_target_property(includes redirector_query_objects INCLUDE_DIRECTORIES)
set_property(TARGET redirector-lifecycle-test_objects PROPERTY INCLUDE_DIRECTORIES "${includes}")
target_compile_options(redirector-lifecycle-test_objects PRIVATE /std:c11 "/FI${NTVDM_REPO}/src/compat/xp-abi/dlc_abi.h" "/I${NTVDM_REPO}/src/non-mvdm/public/sdk/inc")
target_compile_definitions(redirector-lifecycle-test_objects PRIVATE WIN_32 VDMREDIR_DLL NTVDM)
set_property(TARGET redirector-lifecycle-test_objects PROPERTY FIXTURE_LIBRARIES kernel32.lib)
add_custom_target(redirector-lifecycle DEPENDS redirector-lifecycle-test)

set(resource_session src/compat/guest-memory/lease.c
  src/ntvdm-exe/session/session.c src/compat/worker/host_context.c)
fixture_objects(resource_root src/compat/guest-fs/roots.c)
fixture_objects(resource_context src/compat/worker/host_context.c)
fixture_objects(resource_environment src/compat/guest-fs/guest_environment.c)
fixture_objects(resource_lease src/compat/guest-memory/lease.c)
fixture_objects(resource_session src/ntvdm-exe/session/session.c)
fixture(package-layout-fixture LINK @resource_lease @resource_session @resource_context
  src/ntvdm-exe/package_layout.c @resource_root test/ntvdm-exe/package_layout_fixture.c)
fixture(softpc-firmware-resource-fixture LINK src/compat/worker/firmware.c
  test/compat/worker/softpc_firmware_resource_fixture.c)
fixture(softpc-media-resource-fixture LINK @resource_context
  src/compat/guest-fs/media.c @resource_root @resource_environment
  test/compat/guest-fs/softpc_media_resource_fixture.c)
fixture(softpc-wow-boot-environment-fixture LINK @resource_root
  @resource_environment test/compat/guest-fs/softpc_wow_boot_environment_fixture.c)
foreach(name IN ITEMS resource_root resource_context resource_environment resource_lease resource_session
    package-layout-fixture softpc-firmware-resource-fixture
    softpc-media-resource-fixture softpc-wow-boot-environment-fixture)
  target_include_directories(${name}_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
endforeach()
foreach(name IN ITEMS package-layout-fixture softpc-media-resource-fixture softpc-wow-boot-environment-fixture)
  set_property(TARGET ${name}_objects PROPERTY FIXTURE_LIBRARIES pathcch.lib)
endforeach()
add_custom_target(package-resources DEPENDS package-layout-fixture softpc-media-resource-fixture)

include(thread-tests.cmake)
include(keyboard-tests.cmake)
include(window-tests.cmake)
include(native-probes.cmake)
include(console-api-probes.cmake)
include(observer-contracts.cmake)
include(mouse-callback.cmake)
include(clipboard-tests.cmake)
fixture(wow-control-draw-resources CL test/compat/wow/control_draw_state_test.c)
target_include_directories(wow-control-draw-resources_objects PRIVATE "${NTVDM_REPO}/src/compat/include")
set_property(TARGET wow-control-draw-resources_objects PROPERTY FIXTURE_LIBRARIES "user32.lib;gdi32.lib")
include(cpu-guest-probes.cmake)
include(win16-probes.cmake)
include(win16-message.cmake)
include(win16-shell.cmake)
include(wow-clipboard.cmake)
set(host_cpu_endian_test test/mvdm-host/softpc-new/host/inc/host_cpu_endian_test.c)
fixture(host-cpu-endian CL ${host_cpu_endian_test})
set_property(TARGET host-cpu-endian_objects PROPERTY COMPILE_OPTIONS /nologo /TC)
target_compile_definitions(host-cpu-endian_objects PRIVATE LITTLEND)
fixture(host-cpu-endian-default CL ${host_cpu_endian_test})
set_property(TARGET host-cpu-endian-default_objects PROPERTY COMPILE_OPTIONS /nologo /TC)
# Explicit rejection control, never a dependency of successful builds.
fixture(host-cpu-endian-reject CL ${host_cpu_endian_test})
set_property(TARGET host-cpu-endian-reject_objects PROPERTY COMPILE_OPTIONS /nologo /TC)
target_compile_definitions(host-cpu-endian-reject_objects PRIVATE CPU_30_STYLE)

# These historical profiles enabled /Gy only for the coordination unit.
foreach(target IN ITEMS guest_location_test xms_mapped_memory_test xms_startup_test)
  if(TARGET ${target}_objects)
    get_target_property(profile ${target}_objects COMPILE_OPTIONS)
    list(REMOVE_ITEM profile /Gy)
    set_property(TARGET ${target}_objects PROPERTY COMPILE_OPTIONS "${profile}")
  endif()
endforeach()
include(measurements.cmake)

include(base-contracts.cmake)

include(blocked-video.cmake)
include(console-contracts.cmake)
if(NTVDM_ARCH STREQUAL "x86")
  fixture(w9xfat-provider-unit CL test/addon/win9x-drv/w9xfat/dll/fat-addon-contract.c)
endif()
include(dpmi-buffer.cmake)

include(serial-baud.cmake)

include(wow-accelerator.cmake)

include(wow-common-dialog.cmake)

include(wow-copydata.cmake)

include(wow-dde.cmake)
include(wow-file-contracts.cmake)

include(wow-boundaries.cmake)
include(wow-construction.cmake)
include(wow-dib-contracts.cmake)
include(wow-output-contracts.cmake)
include(original-mouse-tests.cmake)
include(wow-provider-contracts.cmake)
include(presentation-contracts.cmake)
include(wow-parameter-map.cmake)
include(wow-return-unwind.cmake)
include(wow-reverse-construction.cmake)

# Managed observation declarations use the native compiler and tracked cache.
if(NTVDM_ARCH STREQUAL "x64")
  set(observer_compiler "$ENV{SystemRoot}/Microsoft.NET/Framework64/v4.0.30319/csc.exe")
  foreach(name IN ITEMS window-inspector tabstop-reader)
    string(REPLACE "-" "_" source_name "${name}")
    set(source "${NTVDM_REPO}/test/integration/observation/${source_name}.cs")
    file(TO_NATIVE_PATH "${source}" native_source)
    file(TO_NATIVE_PATH "${CMAKE_BINARY_DIR}/${name}.exe" native_output)
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/${name}.exe"
      COMMAND "${observer_compiler}" /nologo /target:exe /platform:anycpu
        "/out:${native_output}" "${native_source}"
      DEPENDS "${source}" "${observer_compiler}"
      VERBATIM)
    add_custom_target(${name} DEPENDS "${CMAKE_BINARY_DIR}/${name}.exe")
  endforeach()
endif()
fixture(win31-probe-paths CL test/integration/observation/win31_probe_paths.c)
fixture(addon-publication-file-lock CL test/integration/tools/addon-publication/addon_publication_file_lock.c)
fixture(startup-modal-fixture CL test/integration/observation/startup_modal_fixture.c)
set_property(TARGET startup-modal-fixture_objects PROPERTY FIXTURE_LIBRARIES user32.lib)

if(NTVDM_ARCH STREQUAL "x64")
  fixture(ntvwm-carrier-game CL test/integration/native-console/ntvwm_carrier_game_test.c)
  set_property(TARGET ntvwm-carrier-game_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS)
  set_property(TARGET ntvwm-carrier-game_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
endif()

fixture(native-vt-producer CL test/integration/native-console/native_vt_fidelity_test.c)
set_property(TARGET native-vt-producer_objects PROPERTY COMPILE_OPTIONS /nologo /MT /O2 /W4 /we4013 /std:c11 /D_WIN32_WINNT=0x0A00 /DWIN32_LEAN_AND_MEAN /DVT_PRODUCER_ONLY)

fixture(serial-port-mask CL test/integration/dos/serial_port_mask.c)
set_property(TARGET serial-port-mask_objects PROPERTY COMPILE_OPTIONS /nologo /MT /O2 /W4 /WX /std:c11)

include(wow-entry-abi.cmake)
include(interrupt-observer.cmake)

include(private-drives.cmake)
