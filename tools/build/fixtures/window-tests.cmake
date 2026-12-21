ntvdm_source_projection(native-input-watch-owner.inc "${NTVDM_REPO}/src/worker-base/input_watch.c"
  "struct worker_base_input_watch {" "static DWORD fail_watch(" "" TRUE)
ntvdm_source_projection(native-input-watch-join.inc "${NTVDM_REPO}/src/worker-base/input_watch.c"
  "void worker_base_input_watch_destroy(" "" "" TRUE)
ntvdm_source_projection(native-publication-owner.inc "${NTVDM_REPO}/src/compat/private/publication.c"
  "struct worker_base_publication {" "static void signal_change(" "" TRUE)
ntvdm_source_projection(native-publication-join.inc "${NTVDM_REPO}/src/compat/private/publication.c"
  "void worker_base_publication_destroy(" "Publisher *worker_base_publication_create(" "" TRUE)
ntvdm_source_projection(native-membership-owner.inc "${NTVDM_REPO}/src/ntvwm-exe/main.c"
  "typedef struct native_membership {" "/* Called with the execution/I/O lock" "" TRUE)
ntvdm_source_projection(native-membership-join.inc "${NTVDM_REPO}/src/ntvwm-exe/main.c"
  "static void membership_close(" "static DWORD membership_initialize(" "" TRUE)
ntvdm_source_projection(native-guard-owner.inc "${NTVDM_REPO}/src/ntvwm-exe/console_state.c"
  "struct ntvwm_console_guard {" "/* WinEvent" "" TRUE)
ntvdm_source_projection(native-execution-owner.inc "${NTVDM_REPO}/src/ntvwm-exe/execution.c"
  "struct ntvwm_executions {" "typedef struct ntvwm_execution {" "" TRUE)
ntvdm_source_projection(native-guard-join.inc "${NTVDM_REPO}/src/ntvwm-exe/console_state.c"
  "void ntvwm_console_guard_stop(" "BOOL ntvwm_console_quiescent(" "" TRUE)
ntvdm_source_projection(native-execution-join.inc "${NTVDM_REPO}/src/ntvwm-exe/execution.c"
  "void ntvwm_executions_close(" "" "" TRUE)
ntvdm_source_projection(native-execution-finish.inc "${NTVDM_REPO}/src/ntvwm-exe/execution.c"
  "static void finish_request(" "void ntvwm_executions_note_broker_failure(" "" TRUE)
fixture(native-join CL test/ntvwm-exe/native_join_test.c)
fixture(input-watch-join CL test/worker-base/input_watch_join_test.c)
fixture(publication-join CL test/compat/publication_join_test.c)
foreach(name IN ITEMS native-join input-watch-join publication-join)
  target_include_directories(${name}_objects PRIVATE "${CMAKE_BINARY_DIR}")
endforeach()
add_custom_target(thread-join-units DEPENDS native-join input-watch-join publication-join)
foreach(name IN ITEMS membership_release_io end_io consume_input ntvwm_release_console_carrier)
  ntvdm_function_body(carrier_${name} "${NTVDM_REPO}/src/ntvwm-exe/main.c" "${name}")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/native-release-io.inc" CONTENT "${carrier_membership_release_io}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/native-end-io.inc" CONTENT "${carrier_end_io}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/native-consume-input.inc" CONTENT "${carrier_consume_input}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/native-release-carrier.inc" CONTENT "${carrier_ntvwm_release_console_carrier}" @ONLY)
ntvdm_source_projection(native_input_geometry.inc "${NTVDM_REPO}/src/ntvwm-exe/presentation.c"
  "DWORD ntvwm_presentation_input(" "DWORD ntvwm_presentation_capture(" "" FALSE)
ntvdm_source_projection(native-trace.c "${NTVDM_REPO}/src/compat/private/native_publication.c"
  "#include \"compat/include/native_console_publication.h\"" "void ntvwm_publication_set_cells(" "" TRUE)
set(window_diagnostics "${CMAKE_BINARY_DIR}/native-trace.c"
  src/lib-win32/process-observation/console_members.c)
fixture(native-input-geometry CL test/ntvwm-exe/native_input_geometry_test.c)
fixture(native-window-sizing CL test/integration/observation/native_window_sizing_probe.c)
fixture(ntvwm-carrier-guard CL test/integration/native-console/ntvwm_carrier_guard_test.c
  src/ntvwm-exe/console_state.c ${window_diagnostics})
fixture(ntvwm-carrier-order CL test/ntvwm-exe/ntvwm_carrier_order_test.c)
target_include_directories(ntvwm-carrier-order_objects PRIVATE "${CMAKE_BINARY_DIR}")
fixture(ntvwm-close-priority CL test/integration/native-console/ntvwm_close_priority_test.c src/worker-base/shutdown_close.c)
fixture_objects(window_state src/ntvwm-exe/console_state.c ${window_diagnostics})
set_property(TARGET window_state_objects PROPERTY COMPILE_OPTIONS /nologo /W4)
fixture(ntvwm-console-state CL test/integration/native-console/ntvwm_console_state_test.c @window_state)
fixture(ntvwm-palette-geometry CL test/integration/native-console/ntvwm_palette_geometry_test.c ${window_diagnostics})
set(window_tests native-input-geometry native-window-sizing ntvwm-carrier-guard
  ntvwm-carrier-order ntvwm-close-priority ntvwm-console-state ntvwm-palette-geometry)
foreach(name IN LISTS window_tests)
  set_property(TARGET ${name}_objects PROPERTY COMPILE_OPTIONS /nologo /O2 /W4)
  set_property(TARGET ${name}_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
endforeach()
foreach(name IN ITEMS native-input-geometry native-window-sizing ntvwm-carrier-guard)
  target_compile_options(${name}_objects PRIVATE /WX)
endforeach()
target_compile_options(native-input-geometry_objects PRIVATE /TC /std:c11)
target_include_directories(native-input-geometry_objects PRIVATE "${CMAKE_BINARY_DIR}")
set_property(TARGET native-input-geometry_objects PROPERTY FIXTURE_LIBRARIES /STACK:8388608)
foreach(name IN ITEMS ntvwm-carrier-guard ntvwm-palette-geometry)
  target_compile_definitions(${name}_objects PRIVATE _WIN32_WINNT=0x0A00)
endforeach()
set_property(TARGET ntvwm-console-state_objects PROPERTY COMPILE_OPTIONS /nologo /W4)
set_property(TARGET ntvwm-console-state_objects PROPERTY FIXTURE_LIBRARIES "user32.lib;/incremental:no")
include("${CMAKE_CURRENT_LIST_DIR}/../NativePcFont.cmake")
ntvdm_native_pc_font("${CMAKE_BINARY_DIR}/native_pc_font.h")
foreach(name IN ITEMS ntvwm-close-priority)
  target_sources(${name}_objects PRIVATE "${CMAKE_BINARY_DIR}/native_pc_font.h")
  target_include_directories(${name}_objects PRIVATE "${CMAKE_BINARY_DIR}")
  target_compile_options(${name}_objects PRIVATE /GL /Gy)
  set_property(TARGET ${name}_objects PROPERTY FIXTURE_LIBRARIES "user32.lib;/LTCG")
endforeach()
list(REMOVE_ITEM window_tests native-input-geometry ntvwm-carrier-order)
add_custom_target(window-contracts DEPENDS ${window_tests})
