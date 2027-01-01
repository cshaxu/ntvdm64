cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
set(NTVDM_USE_CCACHE ON)
include("${CMAKE_CURRENT_LIST_DIR}/../BuildTree.cmake")
project(ntvdm_win95_machine_tests LANGUAGES C)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Win95 instruction fixtures require MSVC x64")
endif()

set(sdk "${CMAKE_CURRENT_BINARY_DIR}/sdk")
include(sdk.cmake)

get_filename_component(repo "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
include(../VerifySharedImport.cmake)
add_subdirectory("${repo}/src/lib" shared/lib EXCLUDE_FROM_ALL)
add_executable(win95-machine-tests
  "${repo}/test/addon/machine/machine.c"
  "${repo}/test/addon/mouse-drv/mouse-machine-test.c"
  "${repo}/test/addon/tools-com/nlsset-machine-test.c"
  "${repo}/test/addon/vdmboot/vdmboot-machine-test.c"
  "${repo}/test/addon/win1x-win2x-drv/pehook16-exe/pehook-machine-test.c"
  "${repo}/test/addon/win3x-win95-drv/insignia-386/insignia-machine-test.c"
  "${repo}/test/addon/win3x-win95-drv/mltitask-386/mltitask-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xlfn/386/lfncmp-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xlfn/386/jft-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xtimer/386/timer-machine-test.c")
target_include_directories(win95-machine-tests PRIVATE "${repo}/test/addon/machine" "${sdk}/unicorn/include")
target_compile_options(win95-machine-tests PRIVATE /W4 /WX /std:c11)
target_link_libraries(win95-machine-tests PRIVATE lib-storage "${sdk}/unicorn/lib/unicorn.lib")

find_program(nasm NAMES nasm REQUIRED)
include("${CMAKE_CURRENT_LIST_DIR}/../addon/LfnSources.cmake")
function(addon_fixture name owner source)
  set(driver "${repo}/src/addon/${owner}")
  if(source STREQUAL "w9xlfn.asm")
    list(TRANSFORM lfn_modules PREPEND "${driver}/" OUTPUT_VARIABLE includes)
  elseif(source STREQUAL "mltitask.asm")
    set(includes "${driver}/vm.inc" "${driver}/command.inc" "${driver}/input.inc" "${driver}/video.inc")
  endif()
  set(fixture "${repo}/test/addon/${owner}/machine-payload.asm")
  if(ARGC GREATER 3)
    set(fixture "${repo}/test/addon/${owner}/${ARGV3}")
  endif()
  set(payload "${CMAKE_CURRENT_BINARY_DIR}/${name}.bin")
  add_custom_command(OUTPUT "${payload}"
    COMMAND "${nasm}" -w-other -f bin -I "${driver}/" "${fixture}" -o "${payload}"
    DEPENDS "${fixture}" "${driver}/${source}" ${includes} "${nasm}" VERBATIM)
  add_custom_target(${name}-payload DEPENDS "${payload}")
  add_dependencies(win95-machine-tests ${name}-payload)
endfunction()
addon_fixture(pehook win1x-win2x-drv/pehook16-exe pehook16.asm)
addon_fixture(insignia win3x-win95-drv/insignia-386 insignia.asm)
addon_fixture(mltitask win3x-win95-drv/mltitask-386 mltitask.asm)
addon_fixture(lfncmp win9x-drv/w9xlfn/386 w9xlfn.asm)
addon_fixture(lfnjft win9x-drv/w9xlfn/386 w9xlfn.asm jft-payload.asm)

addon_fixture(tmrcmp win9x-drv/w9xtimer/386 w9xtimer.asm)
