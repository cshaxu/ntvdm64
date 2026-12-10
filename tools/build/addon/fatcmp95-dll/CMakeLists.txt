cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/../../BuildTree.cmake")
project(ntvdm_fatcmp95 LANGUAGES C)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "FATCMP95 VDD requires MSVC x86")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")
set(CMAKE_C_FLAGS "" CACHE STRING "Explicit addon profile" FORCE)
set(CMAKE_C_FLAGS_RELEASE "/O2" CACHE STRING "Explicit addon profile" FORCE)
add_library(fatcmp95-dll SHARED "${NTVDM_REPO}/src/addon/win95-drv/fatcmp95-dll/fatcmp95.c")
set(fatcmp95_identity "${NTVDM_REPO}/build/.ninja/addon/fatcmp95-dll/source-inputs.json")
set_source_files_properties("${NTVDM_REPO}/src/addon/win95-drv/fatcmp95-dll/fatcmp95.c"
  PROPERTIES OBJECT_DEPENDS "${fatcmp95_identity}")
target_compile_options(fatcmp95-dll PRIVATE /TC /W4 /WX /wd4191)
target_link_options(fatcmp95-dll PRIVATE /EXPORT:FatInit=_FatInit@0 /EXPORT:FatDispatch=_FatDispatch@0)
set_target_properties(fatcmp95-dll PROPERTIES OUTPUT_NAME FATCMP95
  RUNTIME_OUTPUT_DIRECTORY "${NTVDM_REPO}/build/.ninja/addon/fatcmp95-dll")
add_executable(fatcmp95-contract EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/addon/win95-drv/fatcmp95-dll/fat-addon-contract.c")
set_source_files_properties("${NTVDM_REPO}/test/addon/win95-drv/fatcmp95-dll/fat-addon-contract.c"
  PROPERTIES OBJECT_DEPENDS "${fatcmp95_identity}")
target_compile_options(fatcmp95-contract PRIVATE /TC /W4 /WX /wd4191)
