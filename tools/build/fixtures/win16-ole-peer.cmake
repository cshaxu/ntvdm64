set(root "${CMAKE_BINARY_DIR}/guest-probes/shell")
file(MAKE_DIRECTORY "${root}")
set(map "${NTVDM_OLE_PROVIDER}/wow32.dll.map")
file(READ "${map}" text)
string(REGEX MATCH "_wow_ole_convert_descriptor@8[ \t]+([0-9A-Fa-f]+)[ \t]+f" symbol "${text}")
if(NOT symbol)
  message(FATAL_ERROR "Missing original OLE provider symbol")
endif()
set(address "${CMAKE_MATCH_1}")
string(REGEX MATCH "Preferred load address is ([0-9A-Fa-f]+)" base "${text}")
if(NOT base)
  message(FATAL_ERROR "Missing provider load address")
endif()
math(EXPR rva "0x${address} - 0x${CMAKE_MATCH_1}")
if(rva LESS 0 OR rva GREATER 4294967295)
  message(FATAL_ERROR "Invalid provider RVA")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${map}")
set(source "${NTVDM_REPO}/test/integration/observation/wow_ole_descriptor_roundtrip.c")
add_custom_command(OUTPUT "${root}/OLEHOST.DLL" "${root}/ole.lib"
  COMMAND ${NTVDM_COMPILER_LAUNCHER} "${CMAKE_C_COMPILER}" /nologo /c /D_WINDLL /MT /O2 "/DOLE_PROVIDER_RVA=${rva}"
    "${source}" "/Fo${root}/ole.obj"
  COMMAND "${CMAKE_C_COMPILER}" /nologo /LD /MT "${root}/ole.obj" /link "/OUT:${root}/OLEHOST.DLL"
    "/IMPLIB:${root}/ole.lib" /EXPORT:OleRoundtrip=_OleRoundtrip@12
  DEPENDS "${source}" "${map}" "${NTVDM_OLE_PROVIDER}/wow32.dll" "${CMAKE_C_COMPILER}"
  BYPRODUCTS "${root}/ole.obj" "${root}/ole.exp"
  WORKING_DIRECTORY "${root}" VERBATIM)
add_custom_target(win16-ole-peer DEPENDS "${root}/OLEHOST.DLL" "${root}/ole.lib")
