cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/../../BuildTree.cmake")
project(ntvdm_lfncmp95 LANGUAGES C)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "LFNCMP95 VDD requires MSVC x86")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")
set(CMAKE_C_FLAGS "" CACHE STRING "Explicit addon profile" FORCE)
set(CMAKE_C_FLAGS_RELEASE "/O2" CACHE STRING "Explicit addon profile" FORCE)
set(lfn_source "${NTVDM_REPO}/src/addon/win95-drv/lfncmp95-vdd/lfncmp95.c")
add_library(lfncmp95-vdd SHARED "${lfn_source}")
set(lfn_identity "${NTVDM_REPO}/build/.ninja/addon/lfncmp95-vdd/source-inputs.json")
set_source_files_properties("${lfn_source}"
  PROPERTIES OBJECT_DEPENDS "${lfn_identity}")
target_compile_options(lfncmp95-vdd PRIVATE /TC /W4 /WX /wd4191)
target_link_options(lfncmp95-vdd PRIVATE /EXPORT:LfnInit=_LfnInit@0 /EXPORT:LfnDispatch=_LfnDispatch@0)
set_target_properties(lfncmp95-vdd PROPERTIES OUTPUT_NAME LFNCMP95
  RUNTIME_OUTPUT_DIRECTORY "${NTVDM_REPO}/build/.ninja/addon/lfncmp95-vdd")
add_executable(lfncmp95-contract EXCLUDE_FROM_ALL "${NTVDM_REPO}/test/addon/win95-drv/lfncmp95-vdd/vdd-contract.c")
set_source_files_properties("${NTVDM_REPO}/test/addon/win95-drv/lfncmp95-vdd/vdd-contract.c"
  PROPERTIES OBJECT_DEPENDS "${lfn_identity}")
target_compile_options(lfncmp95-contract PRIVATE /TC /W4 /WX /wd4191)

target_link_options(lfncmp95-contract PRIVATE
  /EXPORT:getDS=_getDS@0 /EXPORT:getSI=_getSI@0
  /EXPORT:setCF /EXPORT:setAX=_setAX@4
  /EXPORT:MGetVdmPointer
  /EXPORT:compat_fs_CreateFileW=_compat_fs_CreateFileW@28
  /EXPORT:VDDAllocateDosHandle
  /EXPORT:VDDAssociateNtHandle
  /EXPORT:compat_fs_FindFirstFileW=_compat_fs_FindFirstFileW@8
  /EXPORT:demWOWLFNAllocateSearchHandle /EXPORT:demWOWLFNGetSearchHandle
  /EXPORT:demWOWLFNCloseSearchHandle)

add_executable(lfncmp95-load-failure EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/integration/lfncmp95/vdd-load-failure.c")
target_compile_options(lfncmp95-load-failure PRIVATE /TC /W4 /WX)
add_dependencies(lfncmp95-contract lfncmp95-load-failure)

target_link_options(lfncmp95-contract PRIVATE /EXPORT:dempLFNConvertFileTime)

# Test-only projection of the actual provider, never a copied implementation.
set(time_source "${NTVDM_REPO}/src/mvdm-host/dos/dem/demlfn.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${time_source}")
file(READ "${time_source}" time_text)
string(REPLACE "\r\n" "\n" time_text "${time_text}")
string(FIND "${time_text}" "DWORD dempLFNConvertFileTime(" time_start)
if(time_start LESS 0)
  message(FATAL_ERROR "Missing original DEM time provider")
endif()
string(SUBSTRING "${time_text}" ${time_start} -1 time_body)
string(FIND "${time_body}" "\n}" time_end)
if(time_end LESS 0)
  message(FATAL_ERROR "Missing DEM time provider end")
endif()
math(EXPR time_end "${time_end}+2")
string(SUBSTRING "${time_body}" 0 ${time_end} time_body)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/dem-time-original.inc" CONTENT "${time_body}\n" @ONLY)
target_include_directories(lfncmp95-contract PRIVATE "${CMAKE_BINARY_DIR}")
