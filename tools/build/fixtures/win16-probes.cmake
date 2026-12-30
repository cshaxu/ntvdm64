# Independently authored Win16 witnesses; never rebuild original guest media.
if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
fixture(wow-discovery-peer CL test/integration/observation/wow_discovery_peer.c)
set_property(TARGET wow-discovery-peer_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4 /WX)
target_compile_definitions(wow-discovery-peer_objects PRIVATE _CRT_SECURE_NO_WARNINGS)
set_property(TARGET wow-discovery-peer_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
add_custom_target(win16-discovery DEPENDS wow-discovery-peer)
fixture(wow-callback-cost-unit CL test/integration/observation/wow_callback_cost_fixture.c)
set_property(TARGET wow-callback-cost-unit_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4)
target_compile_definitions(wow-callback-cost-unit_objects PRIVATE _CRT_SECURE_NO_WARNINGS)
set_property(TARGET wow-callback-cost-unit_objects PROPERTY FIXTURE_LIBRARIES kernel32.lib)

# The caller's fresh evidence directory is embedded by NASM, not patched later.
set(NTVDM_PRINT_OUTPUT_DIR "" CACHE STRING "Print witness output directory")
if(NOT NTVDM_PRINT_OUTPUT_DIR STREQUAL "")
  file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/guest-probes/win16")
  set(output "${CMAKE_BINARY_DIR}/guest-probes/win16/PRNPROBE")
  set(source "${NTVDM_REPO}/test/integration/observation/win16_print_probe.asm")
  add_custom_command(OUTPUT "${output}.EXE" "${output}.lst"
    COMMAND "${NTVDM_NASM}" "-DOUTPUT_DIR=\"${NTVDM_PRINT_OUTPUT_DIR}\""
      -f bin -o "${output}.EXE" -l "${output}.lst" "${source}"
    DEPENDS "${source}" "${NTVDM_NASM}" VERBATIM)
  add_custom_target(win16-print DEPENDS "${output}.EXE" "${output}.lst")
endif()
