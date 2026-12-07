if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
# Current reverse-message ownership contracts; historical failures stay in evidence.
function(reverse_slice output text start end)
  construction_region(body "${text}" "${start}" "${end}")
  string(LENGTH "${body}" size)
  string(LENGTH "${end}" suffix)
  math(EXPR size "${size}-${suffix}")
  string(SUBSTRING "${body}" 0 ${size} body)
  set(${output} "${body}" PARENT_SCOPE)
endfunction()
set(owner "${NTVDM_REPO}/src/mvdm-host/wow32")
construction_read(wow "${NTVDM_REPO}/src/mvdm-host/inc/wow.h")
construction_read(aliases "${owner}/walias.h")
construction_region(parm "${wow}" "typedef struct _PARMWP" "} PARM16, *PPARM16;")
reverse_slice(records "${aliases}" "typedef struct _THUNKTEXTDWORD" "#define MSG16NEEDSTHUNKING")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/reverse_types.h"
  CONTENT "#pragma pack(push,1)\n${parm}\n#pragma pack(pop)\n${records}" @ONLY)
# Reuse XP marker macros rather than emulating their pointer-bit contract.
construction_read(wowuser "${NTVDM_REPO}/src/non-mvdm/public/internal/windows/inc/wowuserp.h")
reverse_slice(marker_constants "${wowuser}" "#define WOWCLASS_RPL_MASK" "

")
reverse_slice(marker_macros "${wowuser}" "#define MarkWOWProc(vpfnProc,result)" "#else")
construction_read(compat_flags "${NTVDM_REPO}/src/mvdm-host/inc/wowcmpat.h")
reverse_slice(range_flag "${compat_flags}" "#define WOWCFEX_THUNKLBSELITEMRANGEEX" "
")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/reverse_xp_contract.h"
  CONTENT "${marker_constants}
${marker_macros}
${range_flag}
" @ONLY)
construction_read(structures "${owner}/wstruc.h")
reverse_slice(bodies "${structures}" "#define STACKORHEAPALLOC" "#define PUTINTARRAY16")
construction_read(user "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/inc/user.h")
reverse_slice(body "${user}" "#define MultDiv(" "\n")
string(APPEND bodies "\n\n${body}")
foreach(pair IN ITEMS "wstruc.c|getintarray16" "wstruc.c|putintarray16"
    "wmsgem.c|ThunkEMMsg16" "wmsgem.c|UnThunkEMMsg16"
    "wmsglb.c|ThunkLBMsg16" "wmsglb.c|UnThunkLBMsg16")
  string(REPLACE "|" ";" parts "${pair}")
  list(GET parts 0 unit)
  list(GET parts 1 name)
  ntvdm_function_body(body "${owner}/${unit}" "${name}")
  string(APPEND bodies "\n\n${body}")
endforeach()
set(native "${NTVDM_REPO}/src/non-mvdm/windows/core/ntuser/client/lboxrare.c")
ntvdm_function_body(body "${native}" "LBSetTabStops")
string(APPEND bodies "\n\n${body}")
construction_read(native "${native}")
reverse_slice(body "${native}" "        if (pLBIV->iTabPixelPositions != NULL) {" "        Unlock(&pLBIV->spwnd);")
string(APPEND bodies "\n\nVOID DestroyTabs(PLBIV pLBIV){\n${body}\n}")
construction_read(messages "${owner}/wmsg16.c")
reverse_slice(body "${messages}" "    case WM_WINHELP:" "    case WM_NCCALCSIZE:")
string(APPEND bodies "\n\nBOOL ThunkHelp(LPMSGPARAMEX lpmpex){LONG lParam=lpmpex->Parm16.WndProc.lParam;PLONG plParamNew=&lpmpex->lParam;switch(lpmpex->Parm16.WndProc.wMsg){\n${body}\n}return TRUE;}")
ntvdm_function_body(release "${owner}/wmsg16.c" UnThunkWMMsg16)
reverse_slice(body "${release}" "    case WM_WINHELP:" "    case WM_NCCALCSIZE:")
string(APPEND bodies "\n\nVOID UnThunkHelp(LPMSGPARAMEX lpmpex){switch(lpmpex->Parm16.WndProc.wMsg){\n${body}\n}}")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/reverse_exact.h" CONTENT "${bodies}" @ONLY)
fixture(wow-reverse-construction CL test/mvdm-host/wow32/wow_reverse_construction_fixture.c)
set_property(TARGET wow-reverse-construction_objects PROPERTY COMPILE_OPTIONS
  /nologo /TC /O2 /W4 /WX /wd4706 /wd4127 /wd4213)
target_include_directories(wow-reverse-construction_objects PRIVATE "${CMAKE_BINARY_DIR}")
set_property(TARGET wow-reverse-construction_objects PROPERTY FIXTURE_LIBRARIES user32.lib)
