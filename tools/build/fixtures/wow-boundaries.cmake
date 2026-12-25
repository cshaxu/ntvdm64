# Independent current boundary contracts; no private historical build graph.
fixture(wow-gdi-alias CL test/compat/wow/gdi_alias_fixture.c src/compat/wow/wow_gdi_alias.c)
set_property(TARGET wow-gdi-alias_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX)
set_property(TARGET wow-gdi-alias_objects PROPERTY FIXTURE_LIBRARIES gdi32.lib)
fixture(wow-gdi-alias-scale CL test/compat/wow/gdi_alias_scale_fixture.c src/compat/wow/wow_gdi_alias.c)
set_property(TARGET wow-gdi-alias-scale_objects PROPERTY COMPILE_OPTIONS /nologo /TC /O2 /W4 /WX)
set_property(TARGET wow-gdi-alias-scale_objects PROPERTY FIXTURE_LIBRARIES gdi32.lib)
fixture(wow-registry-provider CL test/compat/wow/registry_provider_fixture.c)
set_property(TARGET wow-registry-provider_objects PROPERTY COMPILE_OPTIONS /nologo /TC /O2 /W4)
set_property(TARGET wow-registry-provider_objects PROPERTY FIXTURE_LIBRARIES advapi32.lib ntdll.lib user32.lib)
fixture(wow-registry-overlay CL test/compat/wow/t461_registry_overlay_fixture.c)
set_property(TARGET wow-registry-overlay_objects PROPERTY FIXTURE_LIBRARIES advapi32.lib ntdll.lib user32.lib)
add_dependencies(wow-registry-provider wow-registry-overlay)
if(NTVDM_ARCH STREQUAL "x86")
  fixture(wow-hard-error-decoder CL src/ntvdm-exe/win32/wow_hard_error_decoder.c
    test/ntvdm-exe/win32/wow_hard_error_decoder_fixture.c
    test/ntvdm-exe/win32/wow_hard_error_request_fixture.c)
  target_include_directories(wow-hard-error-decoder_objects PRIVATE "${NTVDM_REPO}/src/ntvdm-exe/win32")
  target_include_directories(wow-hard-error-decoder_objects PRIVATE
    "${NTVDM_REPO}/src/compat/include"
    "${NTVDM_REPO}/src/compat/xp-abi"
    "${NTVDM_REPO}/src/compat/xp-abi")
  set_property(TARGET wow-hard-error-decoder_objects PROPERTY COMPILE_OPTIONS
    /nologo /TC /MT /W4 /DWINNT
    "/FI${NTVDM_REPO}/src/compat/xp-abi/nt.h")
  set_property(TARGET wow-hard-error-decoder_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  ntvdm_source_projection(native-hook.inc "${NTVDM_REPO}/src/mvdm-host/wow32/wuhook.c"
    "ul = (ULONG)SetWindowsHookEx(iHook, (HOOKPROC)HkData.Proc32,\n                                        (HINSTANCE)HkData.hMod, ThreadId);" "\n            HkData.hHook = (HANDLE)ul;" "" TRUE)
  fixture(wow-hook-native-binding CL test/compat/wow/hook_native_binding_fixture.c)
  target_include_directories(wow-hook-native-binding_objects PRIVATE "${CMAKE_BINARY_DIR}" "${NTVDM_REPO}/src/compat/include")
  set_property(TARGET wow-hook-native-binding_objects PROPERTY COMPILE_OPTIONS /nologo /TC /O2 /W4)
endif()
if(NTVDM_ARCH STREQUAL "x86")
  fixture(wow-print-provider CL test/integration/observation/wow_print_provider_probe.c)
  set_property(TARGET wow-print-provider_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4 /WX)
  set_property(TARGET wow-print-provider_objects PROPERTY FIXTURE_LIBRARIES gdi32.lib)
endif()
ntvdm_source_projection(wow-picture.inc "${NTVDM_REPO}/src/compat/wow/handlers.c"
  "static HANDLE WINAPI compat_wow_picture(" "static HBITMAP WINAPI compat_wow_bitmap(" "" TRUE)
fixture(wow-cursor-resource-route LINK test/compat/wow/cursor_resource_route_fixture.c)
set_property(TARGET wow-cursor-resource-route_objects PROPERTY INCLUDE_DIRECTORIES
  "${CMAKE_BINARY_DIR}" "${NTVDM_REPO}/src/compat/include" "${NTVDM_REPO}/src")
target_compile_definitions(wow-cursor-resource-route_objects PRIVATE _USER32_ UNICODE _UNICODE
  CreateIconFromResourceEx=compat_wow_test_fixture_create_cursor_from_resource
  LoadImageW=compat_wow_test_fixture_load_cursor_image)
target_compile_options(wow-cursor-resource-route_objects PRIVATE /WX)
set_property(TARGET wow-cursor-resource-route_objects PROPERTY FIXTURE_LIBRARIES user32.lib)

if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
fixture(wow-reply-payload CL test/integration/observation/wow_reply_payload_control.c)
set_property(TARGET wow-reply-payload_objects PROPERTY COMPILE_OPTIONS /nologo /TC /O2 /W4 /WX)
set_property(TARGET wow-reply-payload_objects PROPERTY FIXTURE_LIBRARIES /INCREMENTAL:NO user32.lib)

if(NTVDM_ARCH STREQUAL "x86")
  foreach(kind IN ITEMS cursor bitmap)
    if(kind STREQUAL "cursor")
      set(unit wucursor.c)
      set(symbol WU32LoadCursor)
    else()
      set(unit wuser.c)
      set(symbol WU32LoadBitmap)
    endif()
    ntvdm_function_body(body "${NTVDM_REPO}/src/mvdm-host/wow32/${unit}" "${symbol}")
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/${kind}-call.inc" CONTENT "${body}" @ONLY)
    fixture(wow-${kind}-call LINK test/mvdm-host/wow32/wow_${kind}_call_fixture.c)
    set_property(TARGET wow-${kind}-call_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX)
    target_include_directories(wow-${kind}-call_objects PRIVATE "${CMAKE_BINARY_DIR}")
  endforeach()
  set_property(TARGET wow-cursor-call_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  fixture(wow-cursor-resource LINK test/integration/wow_cursor_resource_fixture.c)
  set_property(TARGET wow-cursor-resource_objects PROPERTY INCLUDE_DIRECTORIES
    "${CMAKE_BINARY_DIR}" "${NTVDM_REPO}/src/compat/include" "${NTVDM_REPO}/src")
  target_compile_options(wow-cursor-resource_objects PRIVATE /WX)
  set_property(TARGET wow-cursor-resource_objects PROPERTY FIXTURE_LIBRARIES user32.lib gdi32.lib)
  add_custom_target(wow-resource-calls DEPENDS wow-cursor-call wow-bitmap-call wow-cursor-resource)
endif()

if(NTVDM_ARCH STREQUAL "x86")
  fixture(wow-winsock-provider CL test/integration/observation/wow_winsock_provider_probe.c)
  set_property(TARGET wow-winsock-provider_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4 /WX)
  set_property(TARGET wow-winsock-provider_objects PROPERTY FIXTURE_LIBRARIES ws2_32.lib)
endif()
