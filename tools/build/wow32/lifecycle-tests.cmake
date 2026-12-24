# Consume the build-fixtures.cmd worker receipts. Do not launch a nested worker build.
get_filename_component(lifecycle_worker "${NTVDM_PARENT_IMPORT_LIBRARY}" DIRECTORY)
set(lifecycle_flags "${adapter_cflags} /I \"${NTVDM_REPO}/src/wow32-dll/include\"")
set(lifecycle_original_flags "${lifecycle_flags}")
wow_unit(lifecycle_native_imports "${NTVDM_REPO}/test/integration/wow-class/wow_worker_native_imports.asm" "")
set_property(TARGET lifecycle_native_imports PROPERTY EXCLUDE_FROM_ALL TRUE)
wow_unit(lifecycle_register_exports "${NTVDM_REPO}/src/ntvdm-exe/debugger/register_exports.c" "${lifecycle_flags}")
set_property(TARGET lifecycle_register_exports PROPERTY EXCLUDE_FROM_ALL TRUE)
string(REPLACE "/Gz" "/Gd" lifecycle_flags "${lifecycle_flags}")
foreach(pair IN ITEMS "seams|wow_combined_fixture_seams.c"
    "imports|wow_worker_static_imports.c")
  string(REPLACE "|" ";" pair "${pair}")
  list(GET pair 0 kind)
  list(GET pair 1 file)
  wow_unit(lifecycle_${kind} "${NTVDM_REPO}/test/integration/wow-class/${file}" "${lifecycle_flags}")
  set_property(TARGET lifecycle_${kind} PROPERTY EXCLUDE_FROM_ALL TRUE)
endforeach()
get_target_property(redir_flags original_wkfileio COMPILE_FLAGS)
wow_unit(lifecycle_wkfileio "${NTVDM_REPO}/src/mvdm-host/wow32/wkfileio.c" "${redir_flags} /DVdmRedirLoaded=wow_fixture_provider_VdmRedirLoaded")
set_property(TARGET lifecycle_wkfileio PROPERTY EXCLUDE_FROM_ALL TRUE)
get_target_property(lifecycle_provider wow32 SOURCES)
list(REMOVE_ITEM lifecycle_provider "$<TARGET_OBJECTS:original_wkfileio>" "$<TARGET_OBJECTS:obj_wow32_res>")
list(APPEND lifecycle_provider "$<TARGET_OBJECTS:lifecycle_wkfileio>")

add_library(lifecycle_provider STATIC EXCLUDE_FROM_ALL ${lifecycle_provider})
set_target_properties(lifecycle_provider PROPERTIES LINKER_LANGUAGE C)
function(wow_lifecycle_case kind source)
  set(fixture lifecycle_${kind})
  wow_unit(${fixture} "${NTVDM_REPO}/test/integration/wow-class/${source}" "${lifecycle_flags}")
  set_property(TARGET ${fixture} PROPERTY EXCLUDE_FROM_ALL TRUE)
  set(output "${CMAKE_BINARY_DIR}/lifecycle-${kind}.exe")
  file(STRINGS "${lifecycle_worker}/lifecycle-real-inputs.txt" worker_inputs)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${lifecycle_worker}/lifecycle-real-inputs.txt")
  set(lifecycle_direct "$<TARGET_OBJECTS:${fixture}>" ${ARGN})
  set(provider lifecycle_provider)
  list(APPEND lifecycle_direct
    "$<TARGET_OBJECTS:lifecycle_native_imports>"
    "$<TARGET_OBJECTS:lifecycle_imports>" "$<TARGET_OBJECTS:lifecycle_seams>" "$<TARGET_OBJECTS:lifecycle_register_exports>"
    "$<TARGET_OBJECTS:obj_wow32-system-import-abi-aliases_obj>"
    "$<TARGET_OBJECTS:obj_wow32-parent-import-abi-aliases_obj>")
  set(lifecycle_link_inputs ${lifecycle_direct} "$<TARGET_FILE:${provider}>" ${worker_inputs}
    ${imports}
    userenv.lib version.lib comdlg32.lib rpcrt4.lib kernel32.lib user32.lib gdi32.lib imm32.lib shell32.lib ole32.lib
    advapi32.lib ntdll.lib comctl32.lib wsock32.lib winmm.lib uuid.lib oldnames.lib libcmt.lib libvcruntime.lib libucrt.lib)
  file(GENERATE OUTPUT "${output}.rsp" CONTENT "\"$<JOIN:${lifecycle_link_inputs},\"\n\">\"\n")
  set(aliases ${wow_register_imports})
  list(FILTER aliases EXCLUDE REGEX ":(.*)set(AX|ES)@4=")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${CMAKE_LINKER}" /nologo ${NTVDM_X86_HOST_MANIFEST} /NODEFAULTLIB:ntvdm.lib ${aliases} "/alternatename:_setAX@4=_ntvdm_debug_setAX@4" "/alternatename:_setES@4=_ntvdm_debug_setES@4" "/out:${output}" "/map:${output}.map" "@${output}.rsp"
    DEPENDS "${output}.rsp" ${provider} ${fixture} ${parent} lifecycle_imports lifecycle_native_imports lifecycle_seams wow-imports
      ${lifecycle_direct} "$<TARGET_FILE:${provider}>" ${worker_inputs}
    COMMAND_EXPAND_LISTS VERBATIM)

  add_custom_target(wow-lifecycle-${kind} DEPENDS "${output}")
endfunction()
include(lifecycle-tasks.cmake)
include(lifecycle-menus.cmake)
get_target_property(typed_flags original_wuclass COMPILE_FLAGS)
wow_unit(lifecycle_thunk_scope "${NTVDM_REPO}/test/integration/wow-class/wow_user_thunk_scope_fixture.c" "${typed_flags}")
set_property(TARGET lifecycle_thunk_scope PROPERTY EXCLUDE_FROM_ALL TRUE)
wow_unit(lifecycle_typed_procedures "${NTVDM_REPO}/test/integration/wow-class/wow_typed_procedure_callers.c" "${typed_flags}")
set_property(TARGET lifecycle_typed_procedures PROPERTY EXCLUDE_FROM_ALL TRUE)
wow_lifecycle_case(window-borrow wow_page_domain_fixture.c
  "$<TARGET_OBJECTS:lifecycle_menu_tree>" "$<TARGET_OBJECTS:lifecycle_thunk_scope>"
  "$<TARGET_OBJECTS:lifecycle_typed_procedures>")
add_dependencies(wow-lifecycle-window-borrow wow-window-entry-scale
  wow-lifecycle-original-hook-cleanup wow-lifecycle-menu-resource wow-lifecycle-menu-cleanup
  wow-lifecycle-process-retirement wow-lifecycle-retirement-lock)
foreach(kind IN ITEMS class-query class-lifetime class-client window-procedure native-dispatch-gate thunk-scope
    graph-snapshot standard-class class-procedure native-creation
    creation-unwind window-reclaim original-modal initial-publication dialog-lifecycle
    terminal-schedule callback-graph hook-graph)
  add_custom_target(wow-lifecycle-${kind} DEPENDS wow-lifecycle-window-borrow)
endforeach()
