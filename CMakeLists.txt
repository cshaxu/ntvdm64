cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include(tools/build/BuildTree.cmake)
project(ntvdm64_host_tools LANGUAGES C)
option(SPC486 "Enable the original SPC486 extensions in the x86 CCPU worker" ON)
if(NOT MSVC)
  message(FATAL_ERROR "The admitted host source islands require MSVC /MT; GCC is not a product profile")
endif()
# CMake-only static test libraries must use the MSVC librarian, including when
# an older manifest-only tree cached GNU ar from the ambient tool PATH.
get_filename_component(_msvc_bin "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(NTVDM_LIBRARIAN NAMES lib.exe PATHS "${_msvc_bin}" NO_DEFAULT_PATH REQUIRED)
set(CMAKE_AR "${NTVDM_LIBRARIAN}")
if(NOT NTVDM_ARCHITECTURE MATCHES "^(x86|x64)$")
  message(FATAL_ERROR "Select NTVDM_ARCHITECTURE=x86 or x64")
endif()
if((NTVDM_ARCHITECTURE STREQUAL "x86" AND NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
   OR (NTVDM_ARCHITECTURE STREQUAL "x64" AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8))
  message(FATAL_ERROR "Use the matching Visual Studio developer environment; do not mix architecture trees")
endif()
# FORCE also clears an old launcher when a non-cache preset is selected.
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}" CACHE STRING "Repository-local optional cache" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
enable_testing()
add_subdirectory(test/lib-win32 shared-tests EXCLUDE_FROM_ALL)
include(tools/build/SharedKvm.cmake)
add_subdirectory(test/lib lib-tests EXCLUDE_FROM_ALL)
# Keep the shared tree untouched. Only the storage tests use a private
# copy of its actual source list with file calls bound to memory.
get_target_property(storage_inputs lib-storage SOURCES)
get_target_property(storage_dir lib-storage SOURCE_DIR)
list(TRANSFORM storage_inputs PREPEND "${storage_dir}/")
add_library(unit-storage STATIC EXCLUDE_FROM_ALL ${storage_inputs} test/support/unit/storage_stream.c)
target_compile_options(unit-storage PUBLIC "/FI${CMAKE_SOURCE_DIR}/test/support/unit/storage_stream.h")
target_compile_features(unit-storage PUBLIC c_std_11)
target_link_libraries(unit-storage PUBLIC lib-types lib-base)
foreach(case IN ITEMS storage-file storage-medium storage-read storage-utf8 linux-file win32-file)
  set(target lib-test-storage-${case})
  get_target_property(links ${target} LINK_LIBRARIES)
  if(NOT links STREQUAL "lib-storage")
    message(FATAL_ERROR "Unexpected storage test links: ${target} ${links}")
  endif()
  get_target_property(storage_tests ${target} SOURCES)
  list(TRANSFORM storage_tests PREPEND "${CMAKE_SOURCE_DIR}/test/lib/" REGEX "^[^:/]+/")
  add_executable(unit-${target} EXCLUDE_FROM_ALL ${storage_tests})
  lib_test_assertions(unit-${target})
  target_link_libraries(unit-${target} PRIVATE unit-storage)
  add_dependencies(shared-lib-tests unit-${target})
endforeach()
# Keep rpcndr.h's "small" macro out of the upstream directory fixture.
foreach(directory IN ITEMS process-directory linux-process-directory win32-process-directory)
  target_compile_definitions(lib-test-base-${directory} PRIVATE WIN32_LEAN_AND_MEAN)
endforeach()
add_subdirectory(test/kvm kvm-tests EXCLUDE_FROM_ALL)
add_subdirectory(test/support/shared-kvm shared-frontend EXCLUDE_FROM_ALL)
add_dependencies(shared-kvm-tests shared-frontend)
add_subdirectory(test/compat compat-tests EXCLUDE_FROM_ALL)
include(tools/build/SourceProjection.cmake)
ntvdm_sas_unit_inputs()
add_subdirectory(test/mvdm-host/softpc-new/base/ccpu386 ccpu-tests EXCLUDE_FROM_ALL)
add_subdirectory(test/mvdm-host/dos dos-tests EXCLUDE_FROM_ALL)
add_subdirectory(test/ntvdm-exe/softpc softpc-tests EXCLUDE_FROM_ALL)
add_subdirectory(test/ntvdm-exe/command command-tests EXCLUDE_FROM_ALL)
add_subdirectory(test/ntvwm-exe ntvwm-tests EXCLUDE_FROM_ALL)
add_subdirectory(test/ntmon-exe ntmon-tests EXCLUDE_FROM_ALL)
add_subdirectory(test/run16-exe run16-tests EXCLUDE_FROM_ALL)
include(test/support/unit/ctest-batch.cmake)
set(unit_inputs lib-win32-unit-test-binaries shared-lib-tests shared-kvm-tests mvdm-host-ccpu386-bios-width-test
  mvdm-host-dos-tests
  compat-module-tests compat-worker-termination-test compat-vm-provider-test
  compat-vm-notification-test ntvdm-vm-executor-test mvdm-vm-execute-test
  compat-vm-ingress-test compat-vm-wake-test guest-fs-instances-test
  mvdm-command-capture-test compat-command-path-contracts compat-vm-text-test ntvwm-native-text-test
  compat-console-video-buffer-test run16-image-admission-test
  monitor-trace-view-test compat-worker-debug-registers-test compat-console-text-video-binding-test compat-console-relative-mouse-bridge-test
  compat-guest-fs-search-tests compat-guest-fs-path-concurrency compat-guest-fs-path-contracts)
add_custom_target(unit-test-binaries DEPENDS ${unit_inputs})
# Use the same test/<owner> boundary as CTest discovery.
include(tools/build/LayerScope.cmake)
foreach(input IN LISTS unit_inputs)
  get_target_property(dir ${input} SOURCE_DIR)
  file(RELATIVE_PATH rel "${CMAKE_SOURCE_DIR}/test" "${dir}")
  string(REGEX MATCH "^[^/]+" owner "${rel}")
  list(APPEND units_${owner} ${input})
  get_target_property(module ${input} NTVDM_CASE_MODULE)
  if(module)
    add_dependencies(unit-test-binaries ${module})
    list(APPEND units_${owner} ${module})
  endif()
  if(NOT owner MATCHES "^(lib|kvm)$" AND NOT dir IN_LIST labeled_dirs)
    get_property(cases DIRECTORY "${dir}" PROPERTY TESTS)
    if(cases)
      set_tests_properties(${cases} DIRECTORY "${dir}" PROPERTIES LABELS "unit;${owner}")
    endif()
    list(APPEND labeled_dirs "${dir}")
  endif()
endforeach()
foreach(layer IN LISTS layers)
  layer_owners("${layer}" selected)
  add_custom_target(unit-test-from-${layer})
  foreach(owner IN LISTS selected)
    if(units_${owner})
      add_dependencies(unit-test-from-${layer} ${units_${owner}})
    endif()
  endforeach()
endforeach()

# Stable subtrees own their source composition and native build targets.
# Bootstrap fixed data transformers with native tools, before legacy graph
# owners consume generated headers. The remaining graph migration is separate.
execute_process(COMMAND cmd.exe /d /c call "${CMAKE_SOURCE_DIR}/tools/build/bootstrap.cmd"
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/obj.vdm/ntvdm.src"
  "${CMAKE_SOURCE_DIR}/src/ntvdm-exe/export_ordinals.csv"
  "${CMAKE_SOURCE_DIR}/src/non-mvdm/base/win32/client/vdm.c"
  "${CMAKE_SOURCE_DIR}/tools/build/native/cvidc.cpp"
  "${CMAKE_SOURCE_DIR}/tools/build/native/font.c"
  "${CMAKE_SOURCE_DIR}/tools/build/native/tib.cpp"
  "${CMAKE_SOURCE_DIR}/tools/build/native/CMakeLists.txt"
  "${CMAKE_SOURCE_DIR}/tools/build/bootstrap.cmd"
  "${CMAKE_SOURCE_DIR}/src/mvdm-guest/softpc.new/roms/v7vga.rom"
  "${CMAKE_SOURCE_DIR}/src/compat/include/generated/x86/prod/sas4gen.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/cvidc/c2cpusad.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/cvidc/cpu4gen.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/cvidc/evidgen.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/cvidc/sinit011.c"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/cvidc/sinit012.c"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/cvidc/sinit013.c"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/vdd/mscdex/vdd/sources"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/vdd/mscdex/vdd/vcdex.def"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/cpu/src/evid/vglob.c"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/inc/sas.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/inc/gvi.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/inc/egagraph.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/inc/gfx_upd.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/inc/egaports.h"
  "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/host/inc/nt_graph.h")
if(NTVDM_ARCHITECTURE STREQUAL "x86")
  set(_worker_tree "${CMAKE_BINARY_DIR}/worker")
  execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_SOURCE_DIR}/tools/build/worker"
    -B "${_worker_tree}" -G Ninja "-DCMAKE_BUILD_TYPE=Release"
    "-DSPC486=${SPC486}"
    "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
    "-DNTVDM_USE_CCACHE=${NTVDM_USE_CCACHE}" "-DNTVDM_CCACHE_EXECUTABLE=${NTVDM_CCACHE_EXECUTABLE}"
    COMMAND_ERROR_IS_FATAL ANY)
  add_custom_target(worker COMMAND cmd /d /c "${_worker_tree}/run-ninja-parallel.cmd"
    ntvdm.exe VCDEX.DLL VDMREDIR.dll NTVDMD.DLL VJOY.DLL nthook32.dll
    ntvwm.exe ntcon.exe ntmon.exe run16.exe ntsrv.exe
    BYPRODUCTS "${_worker_tree}/ntvdm.lib"
    USES_TERMINAL)
  # WOW32 consumes the actual parent's import library; configure only
  # after that producer has run, never borrow an older library to configure.
  file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/wow32-toolchain.txt"
    CONTENT "@CMAKE_COMMAND@ @CMAKE_VERSION@" @ONLY)
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/wow32/build.ninja"
    COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_SOURCE_DIR}/tools/build/wow32"
      -B "${CMAKE_BINARY_DIR}/wow32" -G Ninja "-DCMAKE_BUILD_TYPE=Release"
      "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
      "-DNTVDM_PARENT_IMPORT_LIBRARY=${_worker_tree}/ntvdm.lib"
      "-DNTVDM_USE_CCACHE=${NTVDM_USE_CCACHE}" "-DNTVDM_CCACHE_EXECUTABLE=${NTVDM_CCACHE_EXECUTABLE}"
    DEPENDS "${_worker_tree}/ntvdm.lib"
      "${CMAKE_BINARY_DIR}/wow32-toolchain.txt"
      "${CMAKE_SOURCE_DIR}/tools/build/wow32/CMakeLists.txt"
      "${CMAKE_SOURCE_DIR}/src/mvdm-host/wow32/sources.inc"
      "${CMAKE_SOURCE_DIR}/src/mvdm-host/wow32/wow32.def"
    VERBATIM)
  add_custom_target(wow32
    COMMAND cmd /d /c "${_worker_tree}/msvc-x86.cmd"
      "${CMAKE_MAKE_PROGRAM}" -C "${CMAKE_BINARY_DIR}/wow32" wow32.dll
    DEPENDS worker "${CMAKE_BINARY_DIR}/wow32/build.ninja" USES_TERMINAL)
else()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/tools/build/win32/CMakeLists.txt"
    "${CMAKE_SOURCE_DIR}/tools/build/win32/units.cmake")
  execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_SOURCE_DIR}/tools/build/win32"
    -B "${CMAKE_BINARY_DIR}/win32" -G Ninja "-DCMAKE_BUILD_TYPE=Release"
    "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
    "-DNTVDM_USE_CCACHE=${NTVDM_USE_CCACHE}" "-DNTVDM_CCACHE_EXECUTABLE=${NTVDM_CCACHE_EXECUTABLE}"
    COMMAND_ERROR_IS_FATAL ANY)
  foreach(_component Worker Frontend Monitor Launcher Service)
    string(TOLOWER "${_component}" _name)
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_SOURCE_DIR}/tools/build/native-family"
      -B "${CMAKE_BINARY_DIR}/${_name}" -G Ninja "-DCMAKE_BUILD_TYPE=Release"
      "-DNTVDM_COMPONENT=${_name}" "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
      "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
      "-DNTVDM_USE_CCACHE=${NTVDM_USE_CCACHE}" "-DNTVDM_CCACHE_EXECUTABLE=${NTVDM_CCACHE_EXECUTABLE}"
      COMMAND_ERROR_IS_FATAL ANY)
    add_custom_target(native-${_name} COMMAND cmd /d /c
      "${CMAKE_BINARY_DIR}/${_name}/run-ninja.cmd" USES_TERMINAL)
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/tools/build/hook/CMakeLists.txt"
    "${CMAKE_SOURCE_DIR}/tools/build/hook/run-ninja.cmd.in")
  execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_SOURCE_DIR}/tools/build/hook"
    -B "${CMAKE_BINARY_DIR}/hook" -G Ninja "-DCMAKE_BUILD_TYPE=Release"
    "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
    "-DNTVDM_USE_CCACHE=${NTVDM_USE_CCACHE}" "-DNTVDM_CCACHE_EXECUTABLE=${NTVDM_CCACHE_EXECUTABLE}"
    "-DNTVDM_LAUNCHER_FILE=${CMAKE_BINARY_DIR}/launcher/run16.exe"
    COMMAND_ERROR_IS_FATAL ANY)
  add_custom_target(hook64 COMMAND cmd /d /c "${CMAKE_BINARY_DIR}/hook/run-ninja.cmd" USES_TERMINAL)
endif()
