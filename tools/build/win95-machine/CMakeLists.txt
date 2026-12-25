cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
set(NTVDM_USE_CCACHE ON)
include("${CMAKE_CURRENT_LIST_DIR}/../BuildTree.cmake")
project(ntvdm_win95_machine_tests LANGUAGES C)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Win95 instruction fixtures require MSVC x64")
endif()

if(NOT EXISTS "${UNICORN_ARCHIVE}")
  message(FATAL_ERROR "Supply the pinned Unicorn 2.1.4 Windows x64 SDK archive")
endif()
file(SHA256 "${UNICORN_ARCHIVE}" archive_hash)
if(NOT archive_hash STREQUAL "d7107500c64ce5c168fbff6bef9485b5db1350050036f4cea568650cf8bdbdf5")
  message(FATAL_ERROR "Unicorn SDK archive differs from the pinned input")
endif()

set(sdk "${CMAKE_CURRENT_BINARY_DIR}/sdk")
if(NOT EXISTS "${sdk}/unicorn/lib/unicorn.lib" OR NOT EXISTS "${sdk}/unicorn/include/unicorn/unicorn.h")
  file(ARCHIVE_EXTRACT INPUT "${UNICORN_ARCHIVE}" DESTINATION "${sdk}"
    PATTERNS "unicorn/include/*" "unicorn/lib/unicorn.lib")
endif()
file(SHA256 "${sdk}/unicorn/lib/unicorn.lib" library_hash)
if(NOT library_hash STREQUAL "60a95ffb6572942b7db1f57901d23e664ed22a54a7d92dfcad15fc3e3ef1f724")
  message(FATAL_ERROR "Cached Unicorn library differs from the pinned archive")
endif()

get_filename_component(repo "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(addons "${repo}/src/addon/win9x-drv")
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
include(../VerifySharedImport.cmake)
add_subdirectory("${repo}/src/lib" shared/lib EXCLUDE_FROM_ALL)
add_executable(win95-machine-tests
  "${repo}/test/integration/support/win95-machine/machine.c"
  "${repo}/test/addon/mouse-drv/mouse-machine-test.c"
  "${repo}/test/addon/dos-device-machine-test.c"
  "${repo}/test/addon/tools-com/nlsset-machine-test.c"
  "${repo}/test/addon/vdmboot/vdmboot-machine-test.c"
  "${repo}/test/addon/win1x-win2x-drv/pehook16-exe/pehook-machine-test.c"
  "${repo}/test/addon/win3x-win95-drv/insignia-386/insignia-machine-test.c"
  "${repo}/test/addon/win3x-win95-drv/mltitask-386/mltitask-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xlfn/386/lfncmp-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xcore/386/rmm-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xcore/386/ios-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xcore/sys/compat-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xcore/sys/jft-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xlfn/386/jft-machine-test.c"
  "${repo}/test/addon/win3x-win95-drv/krnlexec-sys/krnl-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xcore/386/pdb-machine-test.c"
  "${repo}/test/addon/win9x-drv/w9xtimer/386/timer-machine-test.c")
target_include_directories(win95-machine-tests PRIVATE "${repo}/test/integration/support/win95-machine" "${sdk}/unicorn/include")
target_compile_options(win95-machine-tests PRIVATE /W4 /WX /std:c11)
target_link_libraries(win95-machine-tests PRIVATE lib-storage "${sdk}/unicorn/lib/unicorn.lib")

find_program(nasm NAMES nasm REQUIRED)
set(core_dir "${addons}/w9xcore/386")
set(core_fixture "${repo}/test/addon/win9x-drv/w9xcore/386/payload.asm")
function(machine_payload name define)
  add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${name}.bin"
    COMMAND "${nasm}" -w-other -f bin "-D${define}=1" "-I${core_dir}/"
      -o "${CMAKE_CURRENT_BINARY_DIR}/${name}.bin" "${core_fixture}"
    DEPENDS "${core_fixture}" "${core_dir}/w9xcore.asm" "${core_dir}/rmm.asm"
      "${core_dir}/ios.asm" "${core_dir}/pdb.asm" "${nasm}" VERBATIM)
  add_custom_target(${name}-payload DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${name}.bin")
endfunction()
machine_payload(rmm RMM_TEST)
machine_payload(ios TSR_TEST)
machine_payload(pdb PDB_TEST)
machine_payload(core CORE_TEST)
add_dependencies(win95-machine-tests rmm-payload pdb-payload core-payload)

function(mouse_payload name scenario)
  set(source "${repo}/test/integration/observation/${scenario}_mouse_driver_guest.asm")
  set(driver "${repo}/src/addon/mouse-drv/mouse.asm")
  set(payload "${CMAKE_CURRENT_BINARY_DIR}/${name}.com")
  add_custom_command(OUTPUT "${payload}"
    COMMAND "${nasm}" -f bin -I "${repo}/src/addon/mouse-drv/" ${ARGN}
      "${source}" -o "${payload}"
    DEPENDS "${source}" "${driver}" "${nasm}" VERBATIM)
  add_custom_target(${name} DEPENDS "${payload}")
  add_dependencies(win95-machine-tests ${name})
endfunction()
mouse_payload(mouse-real win101)
mouse_payload(mouse-reflector win31)
mouse_payload(mouse-reentry win31 -DMOUSE31_TEST_REENTRY)
mouse_payload(mouse-previous-owner win31 -DMOUSE31_TEST_PRIOR_PM)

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
addon_fixture(jft win9x-drv/w9xcore/sys jft.asm)
addon_fixture(lfnjft win9x-drv/w9xlfn/386 w9xlfn.asm jft-payload.asm)
addon_fixture(krnl win3x-win95-drv/krnlexec-sys krnlexec.asm)

addon_fixture(tmrcmp win9x-drv/w9xtimer/386 w9xtimer.asm)
