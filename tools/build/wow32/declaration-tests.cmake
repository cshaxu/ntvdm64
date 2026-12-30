include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection("wow-class-range.h" "${compat}/xp-abi/wowuserp.h"
  "enum {\n    WOWCLASS_UNKNOWN" "#define COLOR_ENDCOLORS" "" FALSE)
ntvdm_source_projection("wow-class-table.h" "${wow_bindings}/handlers.c"
  "{WOWCLASS_SCROLLBAR," "};\n    compat_wow_user_runtime_thread *t=wow_user_runtime_current();" "static int aiClassWow[]=" FALSE)
foreach(unit IN ITEMS user_declarations user_capacity_overflow)
  add_library(${unit} OBJECT EXCLUDE_FROM_ALL "${NTVDM_REPO}/test/compat/wow/user_declarations_test.c")
  target_include_directories(${unit} PRIVATE "${CMAKE_BINARY_DIR}")
endforeach()
target_compile_options(user_declarations PRIVATE /sourceDependencies "${CMAKE_BINARY_DIR}/user_declarations.includes.json")
target_compile_definitions(user_capacity_overflow PRIVATE COMPAT_WOW_TEST_EXTRA_FNID=1)
add_custom_target(wow-user-declarations DEPENDS user_declarations)
add_custom_target(wow-user-capacity-overflow DEPENDS user_capacity_overflow)
