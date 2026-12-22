cmake_minimum_required(VERSION 3.21)

include("${CMAKE_CURRENT_LIST_DIR}/OutputPath.cmake")
file(TO_CMAKE_PATH "${FIXTURE_BUILD}" FIXTURE_BUILD)
file(REAL_PATH "${CMAKE_CURRENT_LIST_DIR}/../.." checkout)
set(cache "${checkout}/build/.ninja")
cmake_path(IS_PREFIX cache "${FIXTURE_BUILD}" NORMALIZE inside_cache)
if(NOT inside_cache OR FIXTURE_BUILD STREQUAL cache)
  message(FATAL_ERROR "Fixture graphs must use the repository Ninja cache")
endif()
require_build_output("${CMAKE_CURRENT_LIST_DIR}/../.." "${FIXTURE_BUILD}/configure-build.lock")
# Configure and build of a fixture graph form one operation. Different tests
# may configure this graph with different compile-time probe options.
file(LOCK "${FIXTURE_BUILD}/configure-build.lock" GUARD PROCESS TIMEOUT 180)
# Keep the x86 fixture lock. Only the OLE peer graph depends on the
# selected WOW32 map, which otherwise invalidates every shell probe.
if(FIXTURE_TARGET STREQUAL "win16-ole-peer")
  string(APPEND FIXTURE_BUILD "-ole")
  require_build_output("${checkout}" "${FIXTURE_BUILD}/CMakeCache.txt")
endif()
if(NOT FIXTURE_TARGET STREQUAL "win31-profile")
  find_program(compiler cl REQUIRED)
endif()
if(FIXTURE_TARGET STREQUAL "win31-profile")
  set(source "${CMAKE_CURRENT_LIST_DIR}/win31-profile")
  set(options "-DNTVDM_WIN31_INSTALL=${NTVDM_WIN31_INSTALL}")
elseif(ADDON_GRAPH)
  set(source "${CMAKE_CURRENT_LIST_DIR}/addon")
  set(options -DNTVDM_USE_CCACHE=ON)
elseif(FIXTURE_TARGET STREQUAL "all" OR FIXTURE_TARGET STREQUAL "guest-tree-copy")
  set(source "${CMAKE_CURRENT_LIST_DIR}/native")
  find_program(stage_node node REQUIRED)
  set(options "-DNTVDM_STAGE_NODE:FILEPATH=${stage_node}")
else()
  set(source "${CMAKE_CURRENT_LIST_DIR}/fixtures")
  set(options "-DNTVDM_ARCH=${NTVDM_ARCH}" -DNTVDM_USE_CCACHE=ON)
  foreach(key IN ITEMS NTVDM_SERIAL_MASK NTVDM_MESSAGE_MASK NTVDM_PRINT_OUTPUT_DIR
      NTVDM_OLE_PROVIDER NTVDM_MEDIA_ORIGINAL_ROOT NTVDM_REMOTE_ENUM_STATUS)
    if(NOT DEFINED ${key})
      if(key MATCHES "_MASK$|_STATUS$")
        set(${key} 0)
      else()
        set(${key} "")
      endif()
    endif()
    list(APPEND options "-D${key}=${${key}}")
  endforeach()
endif()
# Reuse only a successfully configured graph with the same options, tools
# and cache. Ninja tracks included CMake files and regenerates as necessary.
set(cache "${FIXTURE_BUILD}/CMakeCache.txt")
set(stamp "${FIXTURE_BUILD}/fixture-config.sha256")
string(SHA256 signature "${source}|${options}|${compiler}|${CMAKE_COMMAND}|${CMAKE_VERSION}|$ENV{WindowsSDKVersion}|$ENV{VCToolsVersion}")
if(EXISTS "${stamp}" AND EXISTS "${cache}" AND EXISTS "${FIXTURE_BUILD}/build.ninja")
  file(READ "${stamp}" previous)
  file(SHA256 "${cache}" digest)
endif()
# Recompute addon source hashes even for backdated inputs.
if(ADDON_GRAPH OR NOT previous STREQUAL "${signature}:${digest}")
  file(REMOVE "${stamp}")
  execute_process(COMMAND "${CMAKE_COMMAND}" -S "${source}"
    -B "${FIXTURE_BUILD}" -G Ninja -DCMAKE_BUILD_TYPE=Release ${options} COMMAND_ERROR_IS_FATAL ANY)
  file(SHA256 "${cache}" digest)
  file(WRITE "${stamp}" "${signature}:${digest}")
endif()
# The x64 base contracts link the actual product objects. Refresh the
# producers before Ninja evaluates dependencies in the fixture graph.
if(NTVDM_ARCH STREQUAL "x64")
  foreach(spec IN ITEMS "base-resource|service|resources"
      "base-classifier-path|launcher|capture" "base-vdm-config|service|config-command")
    string(REPLACE "|" ";" fields "${spec}")
    list(GET fields 0 contract)
    if(contract IN_LIST FIXTURE_TARGET)
      list(GET fields 1 role)
      list(GET fields 2 object)
      execute_process(COMMAND "${CMAKE_COMMAND}" --build
        "${CMAKE_CURRENT_LIST_DIR}/../../build/.ninja/msvc-x64-release/${role}"
        --target "obj/opennt-base-bindings/${object}.obj" COMMAND_ERROR_IS_FATAL ANY)
    endif()
  endforeach()
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${FIXTURE_BUILD}" --target "${FIXTURE_TARGET}"
  COMMAND_ERROR_IS_FATAL ANY)
