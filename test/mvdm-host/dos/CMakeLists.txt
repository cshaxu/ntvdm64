include_directories("${CMAKE_SOURCE_DIR}/src/compat/xp-abi" "${CMAKE_SOURCE_DIR}/src/compat/include")
include("${CMAKE_SOURCE_DIR}/tools/build/SourceProjection.cmake")
set(dos "${CMAKE_SOURCE_DIR}/src/mvdm-host/dos")
file(RELATIVE_PATH out "${CMAKE_BINARY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")

# Exercise the service statements themselves, including their failure exits.
ntvdm_source_projection("${out}/deliver.inc" "${dos}/command/cmdmisc.c"
  "    if (DosEnvCreated) {" "    STOREWORD(pCMDInfo->fBatStatus" "" TRUE)
ntvdm_source_projection("${out}/replay.inc" "${dos}/command/cmdenv.c"
  "    if (lpszzcmdEnv16 != NULL)" "    lpszzVDMEnv = realloc(pVDMEnvBlk->lpszzEnv, pVDMEnvBlk->cchEnv);" "" TRUE)
ntvdm_source_projection("${out}/setvar.inc" "${dos}/command/cmdenv.c"
  "BOOL  cmdSetEnvironmentVariable(" "DWORD cmdExpandEnvironmentStrings(" "" TRUE)
ntvdm_source_projection("${out}/table.inc" "${dos}/dem/demfile.c"
  "#include \"compat/include/dos_jft.h\"" "/** VDDAllocateDosHandle -" "" TRUE)
ntvdm_source_projection("${out}/allocate.inc" "${dos}/dem/demfile.c"
  "SHORT VDDAllocateDosHandle (" "/** VDDAssociateNtHandle -" "" TRUE)
ntvdm_source_projection("${out}/release.inc" "${dos}/dem/demfile.c"
  "BOOL VDDReleaseDosHandle (" "/** VDDRetrieveNtHandle -" "" TRUE)
ntvdm_source_projection("${out}/lookup.inc" "${dos}/dem/demfile.c"
  "HANDLE VDDRetrieveNtHandle (" "" "" TRUE)
ntvdm_sas_projection(memory.inc)

add_executable(mvdm-host-dos-service-test dos_service_test.c "${CMAKE_CURRENT_BINARY_DIR}/memory.inc"
  "${CMAKE_SOURCE_DIR}/src/compat/guest-memory/lease.c"
  "${CMAKE_SOURCE_DIR}/src/compat/worker/host_context.c")
target_include_directories(mvdm-host-dos-service-test PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_SOURCE_DIR}/src")
target_compile_definitions(mvdm-host-dos-service-test PRIVATE _CRT_SECURE_NO_WARNINGS)
target_compile_options(mvdm-host-dos-service-test PRIVATE /W4 /WX /Gy)
target_link_options(mvdm-host-dos-service-test PRIVATE /OPT:REF)
target_compile_features(mvdm-host-dos-service-test PRIVATE c_std_11)
add_custom_target(mvdm-host-dos-tests DEPENDS mvdm-host-dos-service-test)
foreach(scenario IN ITEMS environment-pages environment-replay handle-pages)
  add_test(NAME mvdm-host.dos.${scenario} COMMAND mvdm-host-dos-service-test ${scenario})
endforeach()
