# Independently authored payloads; never part of a product release.
fixture(application-search-identity CL test/integration/application-search/application_search_identity_probe.c)
set_property(TARGET application-search-identity_objects PROPERTY FIXTURE_LIBRARIES
  "/subsystem:windows;/entry:wWinMainCRTStartup")
fixture(native-host-root-probe CL test/integration/observation/native_host_root_probe.c)
set_property(TARGET native-host-root-probe_objects PROPERTY FIXTURE_LIBRARIES
  "/subsystem:console;/entry:wmainCRTStartup")
set(probes application-search-identity native-host-root-probe)
foreach(kind IN ITEMS cui gui)
  fixture(mixed-batch-${kind} CL test/integration/mixed-batch/mixed_batch_probe.c)
  set_property(TARGET mixed-batch-${kind}_objects PROPERTY COMPILE_OPTIONS /nologo /W4 /we4013 /we4311 /we4302)
  target_compile_definitions(mixed-batch-${kind}_objects PRIVATE UNICODE _UNICODE)
  if(kind STREQUAL "gui")
    target_compile_definitions(mixed-batch-${kind}_objects PRIVATE BATCH_GUI)
    set_property(TARGET mixed-batch-${kind}_objects PROPERTY FIXTURE_LIBRARIES
      "/subsystem:windows;/entry:wWinMainCRTStartup;shell32.lib")
  else()
    set_property(TARGET mixed-batch-${kind}_objects PROPERTY FIXTURE_LIBRARIES
      "/subsystem:console;/entry:wmainCRTStartup")
  endif()
  list(APPEND probes mixed-batch-${kind})
endforeach()
if(NTVDM_ARCH STREQUAL "x86")
  fixture(console-prepend-native CL test/integration/native-console/console_prepend_native_test.c)
  fixture(frontend-capability-inheritance CL test/integration/native-console/frontend_capability_inheritance_test.c)
  set_property(TARGET frontend-capability-inheritance_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  fixture(wow-console-native CL test/integration/native-console/wow_console_native_test.c)
  set_property(TARGET wow-console-native_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  list(APPEND probes console-prepend-native frontend-capability-inheritance wow-console-native)
  configure_file("${NTVDM_REPO}/test/integration/native-console/native_guest_output.bat"
    "${CMAKE_BINARY_DIR}/native-guest-output.bat" @ONLY NEWLINE_STYLE CRLF)
  fixture(native-guest-output CL test/integration/native-console/native_guest_output_test.c)
  set_property(TARGET native-guest-output_objects PROPERTY COMPILE_OPTIONS /nologo /W4)
  set_property(TARGET native-guest-output_objects PROPERTY FIXTURE_LIBRARIES
    "/incremental:no;user32.lib")
  list(APPEND probes native-guest-output)
  add_library(unpaired-native-object OBJECT EXCLUDE_FROM_ALL
    "${NTVDM_REPO}/test/integration/native-launcher/run16_unpaired_native_test.c")
  target_compile_options(unpaired-native-object PRIVATE /nologo /W4)
  foreach(kind IN ITEMS cui gui)
    set(options /subsystem:console)
    if(kind STREQUAL "gui")
      set(options /subsystem:windows /entry:wmainCRTStartup)
    endif()
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/unpaired-${kind}.exe"
      COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} ${options} "/out:unpaired-${kind}.exe"
        $<TARGET_OBJECTS:unpaired-native-object> kernel32.lib
      DEPENDS unpaired-native-object $<TARGET_OBJECTS:unpaired-native-object>
      COMMAND_EXPAND_LISTS VERBATIM)
    list(APPEND probes "${CMAKE_BINARY_DIR}/unpaired-${kind}.exe")
  endforeach()
else()
  add_custom_target(dos-observation-probes DEPENDS guest-observation)
  fixture(NOIOLIFE CL test/integration/native-console/frontend_loss_noio_test.c)
  set_property(TARGET NOIOLIFE_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  add_custom_target(frontend-lifetime DEPENDS NOIOLIFE guest-frontend-lifetime)
  fixture(console-handoff-pty CL test/integration/observation/console_handoff_pty_probe.c)
  set_property(TARGET console-handoff-pty_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  list(APPEND probes console-handoff-pty)
  fixture(private-mouse-probe CL test/integration/win101-mouse/win101_mouse_window_probe.c)
  fixture(console-live-snapshot CL test/integration/observation/console_live_snapshot.c)
  fixture(win95-bootlogo-snapshot CL test/integration/observation/win95_bootlogo_snapshot.c)
  fixture(ccpu-paged-snapshot CL test/integration/observation/ccpu_paged_snapshot.c)
  set_property(TARGET ccpu-paged-snapshot_objects PROPERTY COMPILE_OPTIONS /nologo /W4 /WX /std:c11)
  set_property(TARGET ccpu-paged-snapshot_objects PROPERTY FIXTURE_LIBRARIES
    "/subsystem:console;/entry:wmainCRTStartup")
  set_property(TARGET win95-bootlogo-snapshot_objects PROPERTY COMPILE_OPTIONS /nologo /W4 /WX /std:c11)
  set_property(TARGET win95-bootlogo-snapshot_objects PROPERTY FIXTURE_LIBRARIES
    "/subsystem:console;/entry:wmainCRTStartup")
  fixture(window-surface-snapshot CL test/integration/observation/window_surface_snapshot.c)
  foreach(name IN ITEMS private-mouse-probe console-live-snapshot window-surface-snapshot)
    set_property(TARGET ${name}_objects PROPERTY COMPILE_OPTIONS /nologo /std:c11)
    target_link_libraries(${name}_objects PRIVATE lib-types)
    set_property(TARGET ${name}_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
  endforeach()
  add_library(private-mouse-hook-object OBJECT EXCLUDE_FROM_ALL
    "${NTVDM_REPO}/test/integration/observation/private-mouse-input.c")
  target_compile_options(private-mouse-hook-object PRIVATE /nologo /std:c11)
  target_include_directories(private-mouse-hook-object PRIVATE "${NTVDM_REPO}/src"
    "${NTVDM_REPO}/src/ntcon-exe")
  target_link_libraries(private-mouse-hook-object PRIVATE lib-types)
  file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/mouse-tools")
  add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/mouse-tools/mouse-hook.dll"
    COMMAND "${CMAKE_LINKER}" /nologo /DLL /EXPORT:MouseInputHook
      /OUT:mouse-tools/mouse-hook.dll /IMPLIB:mouse-tools/mouse-hook.lib
      $<TARGET_OBJECTS:private-mouse-hook-object> user32.lib
    DEPENDS private-mouse-hook-object $<TARGET_OBJECTS:private-mouse-hook-object>
    BYPRODUCTS "${CMAKE_BINARY_DIR}/mouse-tools/mouse-hook.lib" "${CMAKE_BINARY_DIR}/mouse-tools/mouse-hook.exp"
    COMMAND_EXPAND_LISTS VERBATIM)
  foreach(pair IN ITEMS "private-mouse-probe|probe" "console-live-snapshot|console-snapshot" "window-surface-snapshot|surface")
    string(REPLACE "|" ";" parts "${pair}")
    list(GET parts 0 source)
    list(GET parts 1 name)
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/mouse-tools/${name}.exe"
      COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${source}.exe" "mouse-tools/${name}.exe"
      DEPENDS "${CMAKE_BINARY_DIR}/${source}.exe" VERBATIM)
  endforeach()
  add_custom_target(private-mouse-tools DEPENDS "${CMAKE_BINARY_DIR}/mouse-tools/mouse-hook.dll"
    "${CMAKE_BINARY_DIR}/mouse-tools/probe.exe" "${CMAKE_BINARY_DIR}/mouse-tools/surface.exe"
    "${CMAKE_BINARY_DIR}/mouse-tools/console-snapshot.exe")
  list(APPEND probes private-mouse-tools)
endif()
add_custom_target(native-payload-probes DEPENDS ${probes})
