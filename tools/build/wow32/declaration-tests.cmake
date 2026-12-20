add_library(user_declarations OBJECT EXCLUDE_FROM_ALL "${NTVDM_REPO}/test/compat/user_declarations.c")
target_compile_options(user_declarations PRIVATE /we4133)
target_include_directories(user_declarations PRIVATE "${NTVDM_REPO}/src" "${NTVDM_REPO}/src/compat/include"
  "${NTVDM_REPO}/src/non-mvdm/public/internal/windows/inc"
  ${wow_original_include_dirs})
add_custom_target(wow-user-declarations DEPENDS user_declarations)
# Exercise the actual WOW class array and the bounds used by WALIAS.
ntvdm_source_projection("wow-class-range.h"
  "${NTVDM_REPO}/src/non-mvdm/public/internal/windows/inc/wowuserp.h"
  "#define FNID_START " "#define WOWCLASS_NOTHUNK" "" FALSE)
ntvdm_source_projection("wow-class-table.h"
  "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/clglobal.c"
  "static int aiClassWow[]" "void WINAPI wow_original_registration_exchange" "" FALSE)
add_library(user_capacity_overflow OBJECT EXCLUDE_FROM_ALL "${NTVDM_REPO}/test/compat/user_declarations.c")
target_include_directories(user_capacity_overflow PRIVATE "${CMAKE_BINARY_DIR}")
target_compile_definitions(user_capacity_overflow PRIVATE TEST_EXTRA_FNID=1)
add_custom_target(wow-user-capacity-overflow DEPENDS user_capacity_overflow)
