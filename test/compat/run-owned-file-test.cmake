execute_process(COMMAND node "${CMAKE_CURRENT_LIST_DIR}/run-owned-file-test.mjs"
  "${TEST_IMAGE}" "${TEST_PROFILE}" "${TEST_HOST_WITNESS}" COMMAND_ERROR_IS_FATAL ANY)
