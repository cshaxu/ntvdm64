cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/../../BuildTree.cmake")
project(ntvdm_w9xfat LANGUAGES C)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "FATCMP95 VDD requires MSVC x86")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")
set(CMAKE_C_FLAGS "" CACHE STRING "Explicit addon profile" FORCE)
set(CMAKE_C_FLAGS_RELEASE "/O2" CACHE STRING "Explicit addon profile" FORCE)
add_library(w9xfat-dll SHARED "${NTVDM_REPO}/src/addon/win9x-drv/w9xfat/dll/w9xfat.c")
set(w9xfat_identity "${NTVDM_REPO}/build/.ninja/addon/w9xfat-dll/source-inputs.json")
set_source_files_properties("${NTVDM_REPO}/src/addon/win9x-drv/w9xfat/dll/w9xfat.c"
  PROPERTIES OBJECT_DEPENDS "${w9xfat_identity}")
target_compile_options(w9xfat-dll PRIVATE /TC /W4 /WX /wd4191)
target_link_options(w9xfat-dll PRIVATE /EXPORT:FatInit=_FatInit@0 /EXPORT:FatDispatch=_FatDispatch@0)
set_target_properties(w9xfat-dll PROPERTIES OUTPUT_NAME W9XFAT
  RUNTIME_OUTPUT_DIRECTORY "${NTVDM_REPO}/build/.ninja/addon/w9xfat-dll")
add_executable(w9xfat-contract EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/addon/win9x-drv/w9xfat/dll/fat-addon-contract.c")
set_source_files_properties("${NTVDM_REPO}/test/addon/win9x-drv/w9xfat/dll/fat-addon-contract.c"
  PROPERTIES OBJECT_DEPENDS "${w9xfat_identity}")
target_compile_options(w9xfat-contract PRIVATE /TC /W4 /WX /wd4191)
