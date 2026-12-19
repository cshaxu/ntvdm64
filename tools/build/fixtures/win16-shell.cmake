if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
foreach(pair IN ITEMS "SHLPROBE|shell" "CBTPROB|hook" "WORDPROB|window_word"
    "CARETPRB|caret" "KEYPROBE|keyboard" "MEDPROBE|media")
  string(REPLACE "|" ";" parts "${pair}")
  list(GET parts 0 name)
  list(GET parts 1 stem)
  guest_probe(shell "${name}.EXE" "win16_${stem}_probe.asm")
endforeach()
guest_probe(shell SHLCHILD.EXE win16_shell_probe.asm -DCHILD)
guest_probe(shell CBTPROB-stay.EXE win16_hook_probe.asm -DHOOK_LEAVE_INSTALLED)
guest_probe(shell S44BOP.COM s44_vdd_bop.asm -DS41_ISOLATED)
guest_probe(shell SBAUDIO.COM dos_audio_probe.asm)
foreach(format 15 3 131 49153 49154)
  guest_probe(shell "CLIPREJ-${format}.EXE" win16_clipreject_probe.asm "-DFORMAT=${format}")
endforeach()
foreach(format 49153 49154)
  guest_probe(shell "CLIPREJ-${format}-ole.EXE" win16_clipreject_probe.asm
    "-DFORMAT=${format}" -DOLE_ROUNDTRIP)
endforeach()
foreach(drive RANGE 0 25)
  guest_probe(shell "CDPROBE-${drive}.COM" win16_optical_probe.asm "-DOPTICAL_DRIVE=${drive}")
endforeach()
get_property(outputs GLOBAL PROPERTY guest_shell)
set(root "${CMAKE_BINARY_DIR}/guest-probes/shell")
set(source "${NTVDM_REPO}/test/integration/observation/wow_caret_native_observer.c")
add_custom_command(OUTPUT "${root}/CARHOST.DLL" "${root}/caret.lib"
  COMMAND ${NTVDM_COMPILER_LAUNCHER} "${CMAKE_C_COMPILER}" /nologo /c /D_WINDLL /O2 "${source}" "/Fo${root}/caret.obj"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /LD /MT "${root}/caret.obj" /link user32.lib "/OUT:${root}/CARHOST.DLL" "/IMPLIB:${root}/caret.lib"
    /EXPORT:CaretObserve=_CaretObserve@12
  DEPENDS "${source}" "${CMAKE_C_COMPILER}"
  BYPRODUCTS "${root}/caret.obj" "${root}/caret.exp"
  WORKING_DIRECTORY "${root}" VERBATIM)
add_custom_target(win16-shell-probes DEPENDS ${outputs} "${root}/CARHOST.DLL" "${root}/caret.lib")

# The runtime runner verifies that this map's image matches its package input.
