# Each fatal boundary must terminate without running hosted cleanup.
if(NOT DEFINED PROGRAM OR NOT FAULT MATCHES "^[1-4]$")
    message(FATAL_ERROR "Expected the capture fixture and one stop/join fault")
endif()
execute_process(COMMAND "${PROGRAM}" "${FAULT}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result STREQUAL "6" OR NOT output STREQUAL "fatal lifetime boundary\n")
    message(FATAL_ERROR "Fatal boundary ${FAULT}: ${result}; ${output}; ${error}")
endif()
