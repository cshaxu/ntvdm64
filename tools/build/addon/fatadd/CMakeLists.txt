cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/../../BuildTree.cmake")
project(ntvdm_fatadd LANGUAGES C)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "FATADD VDD requires MSVC x86")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")
set(CMAKE_C_FLAGS "" CACHE STRING "Explicit addon profile" FORCE)
set(CMAKE_C_FLAGS_RELEASE "/O2" CACHE STRING "Explicit addon profile" FORCE)
add_library(fatadd-vdd SHARED "${NTVDM_REPO}/src/addon/win95-drv/fatadd/fatadd.c")
set(fatadd_identity "${NTVDM_REPO}/build/.ninja/addon/fatadd-vdd/source-inputs.json")
set_source_files_properties("${NTVDM_REPO}/src/addon/win95-drv/fatadd/fatadd.c"
  PROPERTIES OBJECT_DEPENDS "${fatadd_identity}")
target_compile_options(fatadd-vdd PRIVATE /TC /W4 /WX /wd4191)
target_link_options(fatadd-vdd PRIVATE /EXPORT:FatInit=_FatInit@0 /EXPORT:FatDispatch=_FatDispatch@0)
set_target_properties(fatadd-vdd PROPERTIES OUTPUT_NAME FATADD
  RUNTIME_OUTPUT_DIRECTORY "${NTVDM_REPO}/build/.ninja/addon/fatadd-vdd")
add_executable(fatadd-contract EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/addon/win95-drv/fatadd/fat-addon-contract.c")
set_source_files_properties("${NTVDM_REPO}/test/addon/win95-drv/fatadd/fat-addon-contract.c"
  PROPERTIES OBJECT_DEPENDS "${fatadd_identity}")
target_compile_options(fatadd-contract PRIVATE /TC /W4 /WX /wd4191)
