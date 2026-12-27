cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/../BuildTree.cmake")
set(CMAKE_OBJECT_PATH_MAX 230)
project(ntvdm_worker LANGUAGES C RC)
option(SPC486 "Enable the original SPC486 extensions in the x86 CCPU worker" ON)
option(WHP_WORKER_ONLY "Generate isolated x64 WHP research inputs" OFF)
if(WHP_WORKER_ONLY)
  if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "WHP research requires MSVC x64")
  endif()
  set(worker_midl_env x64)
elseif(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "The CCPU worker requires the MSVC x86 environment")
else()
  set(worker_midl_env win32)
endif()
foreach(language IN ITEMS C RC)
  set(CMAKE_${language}_FLAGS "" CACHE STRING "Explicit source profiles" FORCE)
  set(CMAKE_${language}_FLAGS_RELEASE "" CACHE STRING "Explicit source profiles" FORCE)
endforeach()
# Runtime selection is explicit per unit, including test-only providers.
set(CMAKE_MSVC_RUNTIME_LIBRARY "")
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")
get_filename_component(msvc_bin "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(NTVDM_LIB NAMES lib.exe PATHS "${msvc_bin}" NO_DEFAULT_PATH REQUIRED)
find_program(NTVDM_MIDL NAMES midl.exe REQUIRED)
include(../SourceManifest.cmake)
include(targets.cmake)
include(original-sources.cmake)
include(generated.cmake)
set(rpc "${CMAKE_BINARY_DIR}/obj/basesrv")
file(MAKE_DIRECTORY "${rpc}")
add_custom_command(OUTPUT "${rpc}/service_s.c" "${rpc}/service_c.c" "${rpc}/service.h"
  COMMAND "${NTVDM_MIDL}" /nologo /env ${worker_midl_env} /target NT100 /prefix client Client_
    /prefix server Server_ /I "${NTVDM_REPO}/src/common/protocol"
    /acf "${NTVDM_REPO}/src/common/protocol/service.acf"
    /out "${rpc}" /h service.h /cstub service_c.c /sstub service_s.c
    "${NTVDM_REPO}/src/common/protocol/service.idl"
  DEPENDS "${NTVDM_REPO}/src/common/protocol/service.idl"
    "${NTVDM_REPO}/src/common/protocol/service.acf"
    "${NTVDM_REPO}/src/common/protocol/vdm_protocol_interface.h" VERBATIM)
add_custom_command(OUTPUT "${rpc}/rpc_management_c.c" "${rpc}/rpc_management.h"
  COMMAND "${NTVDM_MIDL}" /nologo /env ${worker_midl_env} /target NT100
    /acf "${NTVDM_REPO}/src/common/protocol/rpc_management.acf"
    /client stub /server none /out "${rpc}" /h rpc_management.h /cstub rpc_management_c.c
    "${NTVDM_REPO}/src/common/protocol/rpc_management.idl"
  DEPENDS "${NTVDM_REPO}/src/common/protocol/rpc_management.idl"
    "${NTVDM_REPO}/src/common/protocol/rpc_management.acf" VERBATIM)
if(NOT WHP_WORKER_ONLY)
  include(native-inputs.cmake)
endif()
include(profiles.cmake)
include(../SharedKvm.cmake)
# WOW32 configures in a separate graph. Export the actual archive path
# so a renamed Lib target cannot silently pick up a stale file.
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/wow32-lib-base.cmake"
  CONTENT "set(worker_lib_base \"$<TARGET_FILE:lib-base>\" \"$<TARGET_FILE:lib-base-core>\")\n")
include(softpc-sync.cmake)
include(source-groups.cmake)
include(units.cmake)
include(observation-tests.cmake)
include(resource-tests.cmake)
include(oem-tests.cmake)
include(xms-tests.cmake)
include(diagnostic-tests.cmake)
include(setup-disk-trace.cmake)
include(exit-trace.cmake)
include(cpu-tests.cmake)
include(dpmi-tests.cmake)
include(keyboard-tests.cmake)
get_property(manifest GLOBAL PROPERTY worker_manifest)
list(JOIN manifest ",\n" manifest)
ntvdm_manifest("{\"architecture\":\"x86\",\"sources\":[\n${manifest}\n]}\n")
if(NOT NTVDM_VSDEVCMD)
  set(NTVDM_VSDEVCMD "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/Tools/VsDevCmd.bat")
endif()
configure_file(run-ninja-parallel.cmd.in "${CMAKE_BINARY_DIR}/run-ninja-parallel.cmd" @ONLY)
configure_file("../wow32/msvc-x86.cmd.in" "${CMAKE_BINARY_DIR}/msvc-x86.cmd" @ONLY)
add_custom_target(product ALL DEPENDS "${CMAKE_BINARY_DIR}/ntvdm.exe"
  "${CMAKE_BINARY_DIR}/VDMREDIR.dll"
  "${CMAKE_BINARY_DIR}/nthook32.dll")

add_custom_target(frontend-library DEPENDS
  "${CMAKE_BINARY_DIR}/frontend-window-library-test.exe"
  "${CMAKE_BINARY_DIR}/frontend-window-keyboard-test.exe")
include(cpu-preprocess.cmake)

include(object-contracts.cmake)
include(lifecycle-tests.cmake)
get_property(cpu_images GLOBAL PROPERTY worker_cpu_images)
list(JOIN cpu_images "\n" cpu_images)
file(GENERATE OUTPUT "unit-cpu-images.txt" CONTENT "${cpu_images}\n")
