if(NTVDM_ARCH STREQUAL "x64")
  fixture(private-mouse-probe CL test/integration/win101-mouse/win101_mouse_window_probe.c)
  fixture(win95-bootlogo-snapshot CL test/integration/observation/win95_bootlogo_snapshot.c)
  fixture(ccpu-paged-snapshot CL test/integration/observation/ccpu_paged_snapshot.c)
  set_property(TARGET ccpu-paged-snapshot_objects PROPERTY COMPILE_OPTIONS /nologo /W4 /WX /std:c11)
  set_property(TARGET ccpu-paged-snapshot_objects PROPERTY FIXTURE_LIBRARIES
    "/subsystem:console;/entry:wmainCRTStartup")
  set_property(TARGET win95-bootlogo-snapshot_objects PROPERTY COMPILE_OPTIONS /nologo /W4 /WX /std:c11)
  set_property(TARGET win95-bootlogo-snapshot_objects PROPERTY FIXTURE_LIBRARIES
    "/subsystem:console;/entry:wmainCRTStartup")
  fixture(window-surface-snapshot CL test/integration/observation/window_surface_snapshot.c)
  foreach(name IN ITEMS private-mouse-probe window-surface-snapshot)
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
  foreach(pair IN ITEMS "private-mouse-probe|probe" "window-surface-snapshot|surface")
    string(REPLACE "|" ";" parts "${pair}")
    list(GET parts 0 source)
    list(GET parts 1 name)
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/mouse-tools/${name}.exe"
      COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${source}.exe" "mouse-tools/${name}.exe"
      DEPENDS "${CMAKE_BINARY_DIR}/${source}.exe" VERBATIM)
  endforeach()
  add_custom_target(private-mouse-tools DEPENDS "${CMAKE_BINARY_DIR}/mouse-tools/mouse-hook.dll"
    "${CMAKE_BINARY_DIR}/mouse-tools/probe.exe" "${CMAKE_BINARY_DIR}/mouse-tools/surface.exe")
endif()
