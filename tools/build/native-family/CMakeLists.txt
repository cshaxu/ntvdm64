cmake_minimum_required(VERSION 3.25)
set(NTVDM_BINARY_DIR "${CMAKE_BINARY_DIR}")
include("${CMAKE_CURRENT_LIST_DIR}/../BuildTree.cmake")
project(ntvdm_native_family LANGUAGES C RC)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Native components require the MSVC AMD64 environment")
endif()
if(NOT NTVDM_COMPONENT MATCHES "^(worker|frontend|monitor|launcher|service)$")
  message(FATAL_ERROR "Select one native product component")
endif()
set(CMAKE_C_FLAGS "" CACHE STRING "Explicit per-unit profiles" FORCE)
set(CMAKE_C_FLAGS_RELEASE "" CACHE STRING "Explicit per-unit profiles" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_C_COMPILER_LAUNCHER "${NTVDM_COMPILER_LAUNCHER}")
get_filename_component(msvc_bin "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(NTVDM_LIB NAMES lib.exe PATHS "${msvc_bin}" NO_DEFAULT_PATH REQUIRED)
find_program(NTVDM_MIDL NAMES midl.exe REQUIRED)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/obj/basesrv")
set(rpc "${CMAKE_BINARY_DIR}/obj/basesrv")
add_custom_command(OUTPUT "${rpc}/service_c.c" "${rpc}/service_s.c" "${rpc}/service.h"
  COMMAND "${NTVDM_MIDL}" /nologo /env x64 /target NT100 /prefix client Client_
    /prefix server Server_ /I "${NTVDM_REPO}/src/common/protocol"
    /acf "${NTVDM_REPO}/src/common/protocol/service.acf"
    /out "${rpc}" /h service.h /cstub service_c.c /sstub service_s.c
    "${NTVDM_REPO}/src/common/protocol/service.idl"
  DEPENDS "${NTVDM_REPO}/src/common/protocol/service.idl"
    "${NTVDM_REPO}/src/common/protocol/service.acf"
    "${NTVDM_REPO}/src/common/protocol/vdm_protocol_interface.h" VERBATIM)
add_custom_command(OUTPUT "${rpc}/rpc_management_c.c" "${rpc}/rpc_management.h"
  COMMAND "${NTVDM_MIDL}" /nologo /env x64 /target NT100
    /acf "${NTVDM_REPO}/src/common/protocol/rpc_management.acf"
    /client stub /server none /out "${rpc}" /h rpc_management.h /cstub rpc_management_c.c
    "${NTVDM_REPO}/src/common/protocol/rpc_management.idl"
  DEPENDS "${NTVDM_REPO}/src/common/protocol/rpc_management.idl"
    "${NTVDM_REPO}/src/common/protocol/rpc_management.acf" VERBATIM)

include(../SourceManifest.cmake)
include(../win32/consumer.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/../ObjectAliases.cmake")

function(family_unit output source flags)
  string(MAKE_C_IDENTIFIER "unit_${output}" unit)
  if(NOT IS_ABSOLUTE "${source}")
    set(source "${CMAKE_BINARY_DIR}/${source}")
  endif()
  if(source MATCHES "/src/(mvdm-host|non-mvdm)/")
    message(FATAL_ERROR "Unadmitted original source: ${source}")
  endif()
  if(source MATCHES "/src/lib-win32/(.+)[.]c$")
    lib_win32_input("${CMAKE_MATCH_1}" "${CMAKE_BINARY_DIR}/${output}")
  else()
    family_compile("${unit}" "${source}" "${flags}" ${ARGN})
    set_property(GLOBAL APPEND PROPERTY ntvdm_objects "${output}")
  endif()
  get_filename_component(directory "${CMAKE_BINARY_DIR}/${output}" DIRECTORY)
  file(MAKE_DIRECTORY "${directory}")
  set_property(GLOBAL APPEND PROPERTY family_outputs "${output}")
  if(EXISTS "${source}")
    ntvdm_manifest_input("${unit}" "${source}")
    set_property(GLOBAL APPEND PROPERTY family_manifest
      "{\"path\":\"${source}\",\"sha256\":\"@hash_${unit}@\",\"object\":\"${output}\"}")
  endif()
endfunction()

function(family_compile unit source flags)
  string(APPEND flags " /I \"${NTVDM_REPO}/src/compat/xp-abi\"")
  add_library(${unit} OBJECT "${source}")
  set_target_properties(${unit} PROPERTIES EXCLUDE_FROM_ALL TRUE COMPILE_FLAGS "${flags}")
  set(dependencies)
  foreach(dependency IN LISTS ARGN)
    if(NOT IS_ABSOLUTE "${dependency}")
      set(dependency "${CMAKE_BINARY_DIR}/${dependency}")
    endif()
    list(APPEND dependencies "${dependency}")
  endforeach()
  if(dependencies)
    set_property(SOURCE "${source}" APPEND PROPERTY OBJECT_DEPENDS "${dependencies}")
  endif()
endfunction()

function(family_archive output)
  ntvdm_object_consumer("${output}" ${ARGN})
  set(inputs)
  foreach(input IN LISTS ARGN)
    list(APPEND inputs "${CMAKE_BINARY_DIR}/${input}")
  endforeach()
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/${output}"
    COMMAND "${NTVDM_LIB}" /nologo "/out:${output}" ${inputs}
    DEPENDS ${inputs} VERBATIM)
  set_property(GLOBAL APPEND PROPERTY family_outputs "${output}")
endfunction()

set(protocol "${NTVDM_REPO}/src/common/protocol")
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/version.res"
  COMMAND "${CMAKE_RC_COMPILER}" /nologo /foversion.res "${protocol}/version.rc"
  DEPENDS "${protocol}/version.rc" "${protocol}/version_interface.h" VERBATIM)

function(family_image output flags)
  ntvdm_object_consumer("${output}" ${ARGN})
  get_property(outputs GLOBAL PROPERTY family_outputs)
  set(inputs)
  set(dependencies)
  foreach(input IN LISTS ARGN)
    if(input IN_LIST outputs)
      set(input "${CMAKE_BINARY_DIR}/${input}")
      list(APPEND dependencies "${input}")
    endif()
    list(APPEND inputs "${input}")
  endforeach()
  if(output MATCHES "(^|/)(run16|ntsrv|ntmon|ntcon|ntvwm|ntvwm-execution-lifetime-test)[.]exe$")
    list(APPEND inputs "version.res")
    list(APPEND dependencies "${CMAKE_BINARY_DIR}/version.res")
  endif()
  separate_arguments(options NATIVE_COMMAND "${flags}")
  if(COMMAND shared_frontend_link)
    shared_frontend_link("${output}")
  endif()
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/${output}"
    COMMAND "${CMAKE_LINKER}" ${options} "/out:${output}" "/map:${output}.map" ${inputs}
    DEPENDS ${dependencies} source-manifest VERBATIM)
  string(MAKE_C_IDENTIFIER "image_${output}" target)
  add_custom_target(${target} DEPENDS "${CMAKE_BINARY_DIR}/${output}")
  set_property(TARGET ${target} PROPERTY FAMILY_LINK_INPUTS "${ARGN}")
  set_property(TARGET ${target} PROPERTY FAMILY_LINK_FLAGS "${flags}")
endfunction()

function(family_win32 group)
  set(inputs)
  foreach(name IN LISTS win32_${group})
    set(object "obj/lib-win32/${name}.obj")
    family_unit("${object}" "${NTVDM_REPO}/src/lib-win32/${name}.c" "")
    list(APPEND inputs "${object}")
  endforeach()
  family_archive("lib-${group}.lib" ${inputs})
endfunction()

set(family_flags "/nologo /c /MT /W4 /we4013 /we4311 /we4302 /Gy /showIncludes /DWINNT /D_NO_CRT_STDIO_INLINE /D_WIN32_WINNT=0x0A00")
include("${NTVDM_COMPONENT}.cmake")
include(diagnostics.cmake)
include(version-negatives.cmake)
get_property(manifest GLOBAL PROPERTY family_manifest)
list(JOIN manifest ",\n" manifest)
ntvdm_manifest("{\"architecture\":\"AMD64\",\"scope\":\"${NTVDM_COMPONENT}\",\"sources\":[\n${manifest}\n]}\n")
if(NOT NTVDM_VSDEVCMD)
  set(NTVDM_VSDEVCMD "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/Tools/VsDevCmd.bat")
endif()
configure_file("../hook/run-ninja.cmd.in" "${CMAKE_BINARY_DIR}/run-ninja.cmd" @ONLY)
