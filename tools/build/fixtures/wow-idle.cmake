if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
fixture(wow-idle-tasks CL test/integration/observation/wow_idle_tasks_probe.c)
set_property(TARGET wow-idle-tasks_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4 /WX)
add_custom_target(wow-idle-hosts DEPENDS wow-idle-tasks)
set(root "${CMAKE_BINARY_DIR}/guest-probes/idle")
file(MAKE_DIRECTORY "${root}")
set(source "${NTVDM_REPO}/test/integration/observation/wow_common_dialog_identity.c")
add_custom_command(OUTPUT "${root}/CDLHOST.DLL" "${root}/dialog.lib"
  COMMAND ${NTVDM_COMPILER_LAUNCHER} "${CMAKE_C_COMPILER}" /nologo /c /D_WINDLL /O2 /MT "${source}" "/Fo${root}/dialog.obj"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /LD /MT "${root}/dialog.obj" /link user32.lib "/OUT:${root}/CDLHOST.DLL" "/IMPLIB:${root}/dialog.lib"
    /EXPORT:CommonDialogIdentity=_CommonDialogIdentity@4
  DEPENDS "${source}" "${CMAKE_C_COMPILER}"
  BYPRODUCTS "${root}/dialog.obj" "${root}/dialog.exp"
  WORKING_DIRECTORY "${root}" VERBATIM)
add_custom_target(wow-idle-probes DEPENDS wow-idle-hosts "${root}/CDLHOST.DLL" "${root}/dialog.lib")
