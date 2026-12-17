include("${CMAKE_SOURCE_DIR}/tools/build/SourceProjection.cmake")
set(dos "${CMAKE_SOURCE_DIR}/src/mvdm-host/dos")
set(cpu "${CMAKE_SOURCE_DIR}/src/mvdm-host/softpc.new/base/ccpu386")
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
ntvdm_source_projection("${out}/memory.inc" "${cpu}/ccpusas4.c"
  "static uint8_t ccpu_guest_access(" "#endif \t\t\t\t/* CCPU */" "" TRUE)

add_executable(dos-service-test dos_service_test.c
  "${CMAKE_SOURCE_DIR}/src/compat/guest_location.c"
  "${CMAKE_SOURCE_DIR}/src/compat/guest_memory_lease.c"
  "${CMAKE_SOURCE_DIR}/src/compat/host_context.c")
target_include_directories(dos-service-test PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_SOURCE_DIR}/src")
target_compile_definitions(dos-service-test PRIVATE _CRT_SECURE_NO_WARNINGS)
target_compile_options(dos-service-test PRIVATE /W4 /WX /Gy)
target_link_options(dos-service-test PRIVATE /OPT:REF)
target_compile_features(dos-service-test PRIVATE c_std_11)
foreach(scenario IN ITEMS environment-pages environment-replay handle-pages)
  add_test(NAME dos-${scenario} COMMAND dos-service-test ${scenario})
endforeach()
