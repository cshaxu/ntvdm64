# Only these targets embed the configured drive output directory.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${NTVDM_REPO}/test.ini")
# Preserve the public fixture names, including the DOS-visible short names.
set(drives "${NTVDM_REPO}/test/integration/private-drives")
set(compat "${NTVDM_REPO}/src/compat/xp-abi")
function(drive name image source)
  add_executable(drive-${name} EXCLUDE_FROM_ALL "${drives}/${source}.c" ${ARGN})
  set_target_properties(drive-${name} PROPERTIES OUTPUT_NAME "${image}"
    RUNTIME_OUTPUT_DIRECTORY "${NTVDM_WORK}/private-drives")
  target_include_directories(drive-${name} PRIVATE "${NTVDM_REPO}/src" "${compat}")
  target_compile_options(drive-${name} PRIVATE /W4 /WX)
  if(NOT name STREQUAL "setup-stage2")
    target_compile_options(drive-${name} PRIVATE /O2)
  endif()
endfunction()

if(NTVDM_ARCH STREQUAL "x64")
  drive(snapshot ccpu-snapshot ../observation/ccpu_worker_snapshot)
  drive(setup-stage2 setup-window-control ../observation/setup_window_control)
  set_target_properties(drive-setup-stage2 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${NTVDM_WORK}/private-drives/setup-addon")
  target_compile_options(drive-setup-stage2 PRIVATE /wd4201 /std:c11 /D_CRT_SECURE_NO_WARNINGS)
  target_include_directories(drive-setup-stage2 PRIVATE "${NTVDM_REPO}/src/ntcon-exe")
  target_link_libraries(drive-setup-stage2 PRIVATE lib-types user32 dbghelp)
else()
  add_executable(wow-timeline-probe EXCLUDE_FROM_ALL "${drives}/../wow-performance/timeline-probe.c")
  target_compile_options(wow-timeline-probe PRIVATE /O2 /W3 /D_CRT_SECURE_NO_WARNINGS)
  target_include_directories(wow-timeline-probe PRIVATE "${drives}/../observation")
  target_link_libraries(wow-timeline-probe PRIVATE user32 gdi32 psapi dbghelp)
  # Keep the archived acceptance observer intact. Instrument a separate test target.
  set(perf "${drives}/../wow-performance")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${perf}/timeline-probe.c")
  file(READ "${perf}/timeline-probe.c" detail)
  foreach(phase IN ITEMS main_responsive observation_end parent_recovered)
    string(REGEX MATCHALL "timeline_event[(]\"${phase}\"[^;]+[)];" calls "${detail}")
    string(FIND "${detail}" "timeline_event(\"${phase}\"" first)
    string(FIND "${detail}" "timeline_event(\"${phase}\"" last REVERSE)
    if(NOT calls OR first LESS 0 OR NOT first EQUAL last)
      message(FATAL_ERROR "WOW timeline boundary changed at ${phase}")
    endif()
    string(REPLACE "${calls}" "${calls} detail_sample(\"${phase}\",process,game_thread,option_dialog);" detail "${detail}")
  endforeach()
  string(REPLACE "Sleep(25);" "detail_wait();" detail "${detail}")
  string(REPLACE "command = options_command(game_window);"
    "detail_before(game_window,owner_pid,game_thread); command = options_command(game_window);" detail "${detail}")
  string(REPLACE "if (pid != owner_pid || !IsWindowVisible(window) ||"
    "if (pid == owner_pid) detail_window(window,game_window,pid); if (pid != owner_pid || !IsWindowVisible(window) ||" detail "${detail}")
  string(REPLACE "if (option_dialog) break;"
    "if (opening[0] && !disabled && !IsWindowEnabled(game_window)) { disabled=TRUE; timeline_event(\"owner_disabled\",game_window,owner_pid); } if (option_dialog) break;" detail "${detail}")
  string(REPLACE "visual_observe(option_dialog,game_thread,started);"
    "if (!opening[0]) visual_observe(option_dialog,game_thread,started);" detail "${detail}")
  string(REPLACE "shown = GetTickCount64();"
    "if (opening[0]) detail_ready(option_dialog,owner_pid); shown = GetTickCount64();" detail "${detail}")
  string(REPLACE "SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION" "SYNCHRONIZE | PROCESS_QUERY_INFORMATION" detail "${detail}")
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/wow-detail.c"
    CONTENT "#include \"detail.h\"\n${detail}" @ONLY NEWLINE_STYLE LF)
  add_executable(wow-timeline-detail EXCLUDE_FROM_ALL "${CMAKE_CURRENT_BINARY_DIR}/wow-detail.c")
  target_compile_options(wow-timeline-detail PRIVATE /O2 /W3 /D_CRT_SECURE_NO_WARNINGS)
  target_include_directories(wow-timeline-detail PRIVATE "${perf}" "${drives}/../observation")
  target_link_libraries(wow-timeline-detail PRIVATE user32 gdi32 psapi dbghelp)
endif()
