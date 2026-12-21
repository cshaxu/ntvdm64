# Compile the current ownership functions, not a copied cleanup algorithm.
function(get_cleanup_slice file begin end output)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
  file(READ "${file}" text)
  string(FIND "${text}" "${begin}" first)
  string(FIND "${text}" "${end}" last)
  if(first LESS 0 OR last LESS first)
    message(FATAL_ERROR "Get cleanup fixture boundary changed: ${output}")
  endif()
  math(EXPR length "${last}-${first}")
  string(SUBSTRING "${text}" ${first} ${length} body)
  file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/get-cleanup/${output}" CONTENT "${body}" @ONLY)
endfunction()
set(entry "${NTVDM_REPO}/src/ntsrv-exe/main.c")
get_cleanup_slice("${entry}" "static DWORD export_handles(" "error_status_t Server_Connect(" export.inc)
get_cleanup_slice("${entry}" "error_status_t Server_Get(PRPC_ASYNC_STATE" "error_status_t Server_Exit(" rpc.inc)
set(service_source "${NTVDM_REPO}/src/ntsrv-exe/opennt/source/base_service.c")
get_cleanup_slice("${service_source}" "static NTSTATUS service_dispatch(" "/* Check, Update, Get" dispatch.inc)
get_cleanup_slice("${service_source}"
  "DWORD OpenNtBaseServiceGet(OPENNT_BASE_CONNECTION" "DWORD OpenNtBaseServiceExit(" service.inc)
get_target_property(inputs image_basesrv_service_reservation_test_exe FAMILY_LINK_INPUTS)
get_target_property(flags image_basesrv_service_reservation_test_exe FAMILY_LINK_FLAGS)
list(REMOVE_ITEM inputs "obj/tests/base_service_reservation_test.obj" "obj/tests/base_service_fixture.obj")
family_unit("obj/tests/get_cleanup.obj" "${NTVDM_REPO}/test/ntsrv-exe/get_cleanup_test.c"
  "${native_flags} /we4013 /I \"${NTVDM_REPO}/src/ntsrv-exe/opennt/include\" /I \"${CMAKE_BINARY_DIR}/get-cleanup\" /Dterminate=mvdm_softpc_terminate /D_CSRSRV_ /O2 /UNDEBUG"
  "obj/basesrv/service.h" "get-cleanup/export.inc" "get-cleanup/rpc.inc" "get-cleanup/dispatch.inc" "get-cleanup/service.inc")
family_image("get-cleanup-test.exe" "${flags}" "obj/tests/get_cleanup.obj" ${inputs})
get_cleanup_slice("${NTVDM_REPO}/src/ntsrv-exe/opennt/source/service_core.c"
  "DWORD OpenNtBaseServiceConnect(" "DWORD OpenNtBaseServiceDisconnect(" connect.inc)
get_cleanup_slice("${NTVDM_REPO}/src/ntsrv-exe/opennt/source/worker_registry.c"
  "void service_free_worker_watch(" "VOID CALLBACK service_worker_terminated(" watch-free.inc)
family_unit("obj/tests/connect_cleanup.obj" "${NTVDM_REPO}/test/ntsrv-exe/opennt/source/connect_cleanup_test.c"
  "${native_flags} /we4013 /I \"${NTVDM_REPO}/src/ntsrv-exe/opennt/include\" /I \"${CMAKE_BINARY_DIR}/get-cleanup\" /Dterminate=mvdm_softpc_terminate /D_CSRSRV_ /O2 /UNDEBUG"
  "get-cleanup/connect.inc" "get-cleanup/watch-free.inc")
family_image("connect-cleanup-test.exe" "${flags}" "obj/tests/connect_cleanup.obj" ${inputs})
get_cleanup_slice("${NTVDM_REPO}/src/ntsrv-exe/opennt/source/worker_registry.c"
  "VOID CALLBACK service_worker_terminated(" "DWORD OpenNtBaseServiceRegisterNativeBackend(" worker-exit.inc)
family_unit("obj/tests/worker_wait.obj" "${NTVDM_REPO}/test/integration/ntsrv/worker_wait_test.c"
  "${native_flags} /we4013 /I \"${NTVDM_REPO}/src/ntsrv-exe/opennt/include\" /I \"${CMAKE_BINARY_DIR}/get-cleanup\" /Dterminate=mvdm_softpc_terminate /D_CSRSRV_ /O2"
  "get-cleanup/worker-exit.inc")
family_image("worker-wait-test.exe" "${flags}" "obj/tests/worker_wait.obj" ${inputs})
add_custom_target(ntsrv-cleanup-units DEPENDS get-cleanup-test.exe connect-cleanup-test.exe)
