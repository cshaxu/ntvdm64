# Narrow ABI projection: production return conversion and explicit-unload cleanup.
# Registration-provider lifecycle is outside this witness.
if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
set(bridge "${NTVDM_REPO}/src/compat/private/wow32/dispatch.c")
set(preamble "#include <windows.h>\nBOOLEAN WINAPI W32DllInitialize(PVOID,ULONG,PCONTEXT);\nvoid WINAPI wow_registry_binding_shutdown(void);\nBOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID reserved)\n{\n")
ntvdm_source_projection(wow-entry-abi.c "${bridge}" "    BOOL ok=W32DllInitialize(h,reason,reserved);" "" "${preamble}" TRUE)
fixture(wow-entry-boolean CL test/wow32-dll/wow_dll_entry_boolean_fixture.c "${CMAKE_BINARY_DIR}/wow-entry-abi.c")
set_property(TARGET wow-entry-boolean_objects PROPERTY COMPILE_OPTIONS /nologo /MT /W4)
fixture(wow-entry-loader CL test/wow32-dll/wow_dll_loader_fixture.c)
set_property(TARGET wow-entry-loader_objects PROPERTY COMPILE_OPTIONS /nologo /MT /W4)
add_library(wow-entry-provider SHARED
  "${NTVDM_REPO}/test/wow32-dll/wow_dll_loader_provider.c" "${CMAKE_BINARY_DIR}/wow-entry-abi.c")
set_target_properties(wow-entry-provider PROPERTIES EXCLUDE_FROM_ALL TRUE PREFIX "" OUTPUT_NAME "wow-entry-provider")
target_compile_options(wow-entry-provider PRIVATE /nologo /MT /W4)
add_custom_target(wow-entry-abi DEPENDS wow-entry-boolean wow-entry-loader wow-entry-provider)
