# Compile complete production units under the fixtures' boundary overrides.
get_target_property(inputs image_basesrv_service_reservation_test_exe FAMILY_LINK_INPUTS)
get_target_property(flags image_basesrv_service_reservation_test_exe FAMILY_LINK_FLAGS)
list(REMOVE_ITEM inputs "obj/tests/base_service_reservation_test.obj" "obj/tests/base_service_fixture.obj")
set(cleanup_flags "${native_flags} /we4013 /I \"${NTVDM_REPO}/src/ntsrv-exe/opennt/include\" /Dterminate=mvdm_softpc_terminate /D_CSRSRV_ /O2 /UNDEBUG")
family_unit("obj/tests/get_cleanup.obj" "${NTVDM_REPO}/test/ntsrv-exe/get_cleanup_test.c"
  "${cleanup_flags}" "obj/basesrv/service.h")
family_image("get-cleanup-test.exe" "${flags}" "obj/tests/get_cleanup.obj" "obj/basesrv/stub.obj" ${inputs})
family_unit("obj/tests/connect_cleanup.obj" "${NTVDM_REPO}/test/ntsrv-exe/opennt/source/connect_cleanup_test.c"
  "${cleanup_flags}" "obj/basesrv/service.h")
family_image("connect-cleanup-test.exe" "${flags}" "obj/tests/connect_cleanup.obj" ${inputs})
family_unit("obj/tests/worker_wait.obj" "${NTVDM_REPO}/test/integration/ntsrv/worker_wait_test.c"
  "${cleanup_flags}" "obj/basesrv/service.h")
family_image("worker-wait-test.exe" "${flags}" "obj/tests/worker_wait.obj" ${inputs})
add_custom_target(ntsrv-cleanup-units DEPENDS get-cleanup-test.exe connect-cleanup-test.exe)
add_custom_target(ntsrv-scenarios DEPENDS basesrv-service-reservation-test.exe worker-wait-test.exe)
