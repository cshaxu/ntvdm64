if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
set(native "${NTVDM_REPO}/test/integration/observation/wow_clipboard_native_bridge.c")
set(outputs)
foreach(dib 0 1)
  set(root "${CMAKE_BINARY_DIR}/guest-probes/clipboard/native-${dib}")
  file(MAKE_DIRECTORY "${root}")
  set(flags)
  if(dib)
    list(APPEND flags /DCLIPBOARD_DIB)
  endif()
  add_custom_command(OUTPUT "${root}/GENHOST.DLL" "${root}/GENHOST.lib"
    COMMAND ${NTVDM_COMPILER_LAUNCHER} "${CMAKE_C_COMPILER}" /nologo /c /D_WINDLL /MT /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS
      ${flags} "/Fo${root}/cliphost.obj"  "${native}"
    COMMAND "${CMAKE_C_COMPILER}" /nologo /LD /MT "${root}/cliphost.obj" "/Fe${root}/GENHOST.DLL" /link "/IMPLIB:${root}/GENHOST.lib" user32.lib /EXPORT:ClipboardBridge=_ClipboardBridge@12
    DEPENDS "${native}" "${CMAKE_C_COMPILER}"
    BYPRODUCTS "${root}/cliphost.obj" "${root}/GENHOST.exp"
    WORKING_DIRECTORY "${root}" VERBATIM)
  list(APPEND outputs "${root}/GENHOST.DLL" "${root}/GENHOST.lib")
endforeach()
set(root "${CMAKE_BINARY_DIR}/guest-probes/clipboard")
add_custom_command(OUTPUT "${root}/CLIPRET.EXE"
  COMMAND ${NTVDM_COMPILER_LAUNCHER} "${CMAKE_C_COMPILER}" /nologo /c /MT /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS
    /DCLIPBOARD_RETIREMENT_WITNESS "/Fo${root}/retirement.obj"
    "${native}"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /MT "${root}/retirement.obj" "/Fe${root}/CLIPRET.EXE" /link user32.lib
  DEPENDS "${native}" "${CMAKE_C_COMPILER}"
  BYPRODUCTS "${root}/retirement.obj" WORKING_DIRECTORY "${root}" VERBATIM)
add_custom_target(wow-clipboard-probes DEPENDS ${outputs} "${root}/CLIPRET.EXE")
