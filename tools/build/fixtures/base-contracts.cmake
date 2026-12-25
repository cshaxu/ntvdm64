# Tests link selected product objects, never duplicate provider builds.
if(NOT NTVDM_ARCH STREQUAL "x64")
  return() # x86 contracts are linked in the worker graph.
endif()
function(base_contract name source object owner)
  set(product "${NTVDM_REPO}/build/.ninja/msvc-x64-release/${owner}/obj/opennt-base-bindings/${object}.obj")
  add_library(${name}_objects OBJECT "${NTVDM_REPO}/test/compat/${source}")
  set_target_properties(${name}_objects PROPERTIES EXCLUDE_FROM_ALL TRUE)
  target_compile_options(${name}_objects PRIVATE /nologo /W4 /WX /external:W0)
  target_include_directories(${name}_objects SYSTEM PRIVATE
    "${NTVDM_REPO}/src/compat/xp-abi" "${NTVDM_REPO}/src/compat/include")
  target_include_directories(${name}_objects PRIVATE "${NTVDM_REPO}/src")
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/${name}.exe"
    COMMAND "${CMAKE_C_COMPILER}" /nologo /MT "/Fe${CMAKE_BINARY_DIR}/${name}.exe"
      $<TARGET_OBJECTS:${name}_objects> "${product}" /link advapi32.lib ntdll.lib legacy_stdio_definitions.lib
    DEPENDS ${name}_objects $<TARGET_OBJECTS:${name}_objects> "${product}"
    COMMAND_EXPAND_LISTS VERBATIM)
  add_custom_target(${name} DEPENDS "${CMAKE_BINARY_DIR}/${name}.exe")
endfunction()
base_contract(base-classifier-path base/classifier_path_test.c capture launcher)
base_contract(base-resource server/resource_test.c resources service)
base_contract(base-vdm-config server/vdm_config_test.c config-command service)
