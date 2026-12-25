# C2 receives only the retained private ABI declarations. Project adapters
# compile against the SDK, without inheriting the guest thunk substitutions.
set(compat "${NTVDM_REPO}/src/compat")
set(private "${compat}/xp-abi")
set(wow_bindings "${compat}/wow")
set(wow_private "${wow_bindings}")
find_file(wow_callconv CallConv.Inc PATHS ENV INCLUDE NO_DEFAULT_PATH NO_CACHE REQUIRED)
get_filename_component(wow_sdk_um "${wow_callconv}" DIRECTORY)
get_filename_component(wow_sdk_root "${wow_sdk_um}" DIRECTORY)
set(wow_original_include_dirs "${wow_sdk_root}" "${CMAKE_CURRENT_BINARY_DIR}"
  "${private}" "${private}/abi" "${CMAKE_CURRENT_LIST_DIR}/include")
set(wow_base "/nologo /TC /c /MT /W3 /Gz /std:c11 /Gy /showIncludes")
set(wow_dirs "/I \"${private}\" /I \"${NTVDM_REPO}/src\" /I \"${compat}/include\" /I \"${NTVDM_REPO}/src/mvdm-host/wow32\" /I \"${NTVDM_REPO}/src/mvdm-host/inc\" /I \"${NTVDM_REPO}/src/mvdm-host/softpc.new/base/inc\" /I \"${NTVDM_REPO}/src/mvdm-host/softpc.new/host/inc\"")
set(cflags "${wow_base} /Gw /we4013 /we4028 /D_NO_CRT_STDIO_INLINE /DWIN32 /DWINNT /DNTVDM /DCPU_40_STYLE /DNEW_CPU /DCCPU /DC_VID /DSPC386 /DSIM32 /DV7VGA /DANSI /DPROD /FI \"${compat}/xp-abi/nt.h\" ${wow_dirs}")
set(wow_cflags "${cflags} /DFE_SB /DWOW_ORIGINAL_THUNK_BUILD")
set(adapter_cflags "${wow_base} ${wow_dirs} /I \"${wow_private}\"")
