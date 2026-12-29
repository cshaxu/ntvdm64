if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
foreach(kind IN ITEMS workers tasks)
  fixture(wow-idle-${kind} CL test/integration/observation/wow_idle_${kind}_probe.c)
  set_property(TARGET wow-idle-${kind}_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4 /WX)
endforeach()
add_custom_target(wow-idle-hosts DEPENDS wow-idle-workers wow-idle-tasks)
set(outputs)
set(source "${NTVDM_REPO}/test/integration/observation/win16_idle_probe.asm")
foreach(mode IN ITEMS separate shared)
  set(root "${CMAKE_BINARY_DIR}/guest-probes/idle/${mode}")
  file(MAKE_DIRECTORY "${root}")
  foreach(role IN ITEMS first peer)
    set(flags)
    set(name IDLPROBE)
    if(mode STREQUAL "shared")
      list(APPEND flags -DSHARED_WITNESS)
      if(role STREQUAL "first")
        list(APPEND flags -DTICK_LIMIT=16)
      else()
        list(APPEND flags -DNO_REGISTER -DTICK_LIMIT=4)
      endif()
    elseif(role STREQUAL "peer")
      list(APPEND flags -DTICK_LIMIT=12)
    endif()
    if(role STREQUAL "peer")
      set(name IDLPEER)
      list(PREPEND flags -DPEER)
    endif()
    add_custom_command(OUTPUT "${root}/${name}.EXE" "${root}/${role}.lst"
      COMMAND "${NTVDM_NASM}" -f bin ${flags} -o "${root}/${name}.EXE"
        -l "${root}/${role}.lst" "${source}"
      DEPENDS "${source}" "${NTVDM_NASM}" VERBATIM)
    list(APPEND outputs "${root}/${name}.EXE" "${root}/${role}.lst")
  endforeach()
endforeach()
add_custom_target(wow-idle-clients DEPENDS wow-idle-workers ${outputs})
guest_probe(idle CDLPROBE.EXE win16_common_dialog_probe.asm -DCOMMON_DIALOG_ROUNDS=16 -DCOMMON_DIALOG_IDENTITIES=1)
set(root "${CMAKE_BINARY_DIR}/guest-probes/idle")
set(source "${NTVDM_REPO}/test/integration/observation/wow_common_dialog_identity.c")
add_custom_command(OUTPUT "${root}/CDLHOST.DLL" "${root}/dialog.lib"
  COMMAND ${NTVDM_COMPILER_LAUNCHER} "${CMAKE_C_COMPILER}" /nologo /c /D_WINDLL /O2 /MT "${source}" "/Fo${root}/dialog.obj"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /LD /MT "${root}/dialog.obj" /link user32.lib "/OUT:${root}/CDLHOST.DLL" "/IMPLIB:${root}/dialog.lib"
    /EXPORT:CommonDialogIdentity=_CommonDialogIdentity@4
  DEPENDS "${source}" "${CMAKE_C_COMPILER}"
  BYPRODUCTS "${root}/dialog.obj" "${root}/dialog.exp"
  WORKING_DIRECTORY "${root}" VERBATIM)
add_custom_target(wow-idle-probes DEPENDS wow-idle-hosts ${outputs} "${root}/CDLPROBE.EXE" "${root}/CDLHOST.DLL" "${root}/dialog.lib")
