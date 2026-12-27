# Independently authored observation binaries, never original guest rebuilds.
find_program(NTVDM_NASM NAMES nasm.exe REQUIRED)
set(guest_probe_root "${CMAKE_BINARY_DIR}")
function(guest_probe group filename source)
  set(input "${NTVDM_REPO}/test/integration/observation/${source}")
  set(directory "${guest_probe_root}/guest-probes/${group}")
  set(output "${directory}/${filename}")
  set(includes)
  if(source STREQUAL "win31_startup_contract.asm")
    list(APPEND includes "${NTVDM_REPO}/test/integration/observation/win31_audio.inc" "${NTVDM_REPO}/test/integration/observation/win31_midi_warning.inc")
  endif()
  file(MAKE_DIRECTORY "${directory}")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${NTVDM_NASM}" -f bin -I "${NTVDM_REPO}/test/integration/observation/" ${ARGN} -o "${output}" "${input}"
    DEPENDS "${input}" "${NTVDM_NASM}" ${includes} VERBATIM)
  set_property(GLOBAL APPEND PROPERTY "guest_${group}" "${output}")
  set_property(GLOBAL APPEND PROPERTY guest_outputs "${output}")
endfunction()
