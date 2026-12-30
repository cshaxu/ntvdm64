include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection("creation/creation-menu.inc"
  "${wow_bindings}/handlers.c" "HMENU WINAPI compat_wow_class_menu(" "" "" TRUE)
ntvdm_source_projection("creation/common.inc"
  "${wow_private}/commdlg.c" "static const compat_wow_common_dialog_callbacks *compat_wow_callbacks;" "" "" TRUE)
ntvdm_source_projection("creation/hooks.inc"
  "${NTVDM_REPO}/src/mvdm-host/wow32/wowhooks.c" "LONG WINAPI WU32StdHookProc(" "" "" TRUE)
ntvdm_source_projection("creation/free-idle.inc"
  "${NTVDM_REPO}/src/mvdm-host/wow32/wkman.c" "if (ptd->hIdleHook != NULL)" "// Free Special thunking list" "" FALSE)
ntvdm_source_projection("creation/task-owner.inc"
  "${NTVDM_REPO}/src/mvdm-host/wow32/wkman.c" "BOOL WINAPI wow_original_separate_launch(" "" "" FALSE)
ntvdm_source_projection("creation/set-idle.inc"
  "${NTVDM_REPO}/src/mvdm-host/wow32/wkman.c" "ULONG FASTCALL WK32WowSetIdleHook(" "/*++\n\n W32Thread - New Thread Starts Here" "" FALSE)
ntvdm_source_projection("creation/free-task.inc"
  "${wow_bindings}/bridge.c" "VOID WINAPI wow_original_task_retire_async(" "/* ConvertMenuItems16" "" TRUE)
set(creation_outputs)
foreach(kind IN ITEMS hook menu idle common-dialog)
  if(kind STREQUAL "hook")
    set(stem wow_hook_callback)
  elseif(kind STREQUAL "idle")
    set(stem wow_idle_hook)
  elseif(kind STREQUAL "common-dialog")
    set(stem wow_common_dialog_callback)
  else()
    set(stem wow_creation_menu)
  endif()
  set(flags "${adapter_cflags}")
  if(kind STREQUAL "idle" OR kind STREQUAL "hook")
    get_target_property(flags original_wkman COMPILE_FLAGS)
  endif()
  set(fixture_root test/integration/wow-class)
  if(kind STREQUAL "common-dialog" OR kind STREQUAL "menu")
    set(fixture_root test/integration/wow-controls)
  endif()
  wow_unit(creation_${kind} "${NTVDM_REPO}/${fixture_root}/${stem}_fixture.c"
    "${flags} /Gy /I \"${CMAKE_BINARY_DIR}/creation\"")
  set_property(TARGET creation_${kind} PROPERTY EXCLUDE_FROM_ALL TRUE)
  set(providers creation_${kind})
  set(inputs "$<TARGET_OBJECTS:creation_${kind}>")
  set(output "${CMAKE_BINARY_DIR}/creation-${kind}.exe")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} /machine:x86 /OPT:REF "/out:${output}" "/map:${output}.map"
      ${inputs} kernel32.lib user32.lib comctl32.lib legacy_stdio_definitions.lib
    DEPENDS ${providers} ${inputs} COMMAND_EXPAND_LISTS VERBATIM)
  set(entry void)
  if(kind STREQUAL "idle")
    set(entry main)
  endif()
  unit_module(creation-${kind} ${entry} "${providers}" "${inputs}" kernel32.lib user32.lib comctl32.lib legacy_stdio_definitions.lib)
  add_custom_target(wow-creation-${kind} DEPENDS "${output}")
  list(APPEND creation_outputs "${output}")
endforeach()
add_custom_target(wow-creation DEPENDS ${creation_outputs})
