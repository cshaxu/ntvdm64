# Tests link selected product objects, never duplicate provider builds.
if(NOT NTVDM_ARCH STREQUAL "x64")
  return() # x86 contracts are linked in the worker graph.
endif()
function(base_contract name source object owner)
  add_library(${name}_provider_objects OBJECT IMPORTED)
  set_property(TARGET ${name}_provider_objects PROPERTY IMPORTED_OBJECTS
    "${NTVDM_REPO}/build/.ninja/msvc-x64-release/${owner}/obj/base-srv-bindings/${object}.obj")
  fixture(${name} CL test/compat/${source} @${name}_provider)
  set_target_properties(${name}_objects PROPERTIES
    COMPILE_OPTIONS "/nologo;/W4;/WX;/external:W0"
    INCLUDE_DIRECTORIES "${NTVDM_REPO}/src"
    FIXTURE_LIBRARIES "advapi32.lib;ntdll.lib;legacy_stdio_definitions.lib")
  target_include_directories(${name}_objects SYSTEM PRIVATE
    "${NTVDM_REPO}/src/compat/xp-abi" "${NTVDM_REPO}/src/compat/include")
endfunction()
base_contract(base-classifier-path base/classifier_path_test.c capture launcher)
base_contract(base-resource server/resource_test.c resources service)
base_contract(base-vdm-config server/vdm_config_test.c config-command service)
