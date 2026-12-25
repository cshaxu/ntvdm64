execute_process(COMMAND node "${CMAKE_CURRENT_LIST_DIR}/run_owned_file_test.mjs"
  "${TEST_IMAGE}" "${TEST_PROFILE}" "${TEST_HOST_WITNESS}" COMMAND_ERROR_IS_FATAL ANY)
