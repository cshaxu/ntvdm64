cmake_minimum_required(VERSION 3.21)

# Configure and build of a fixture graph form one operation. Different tests
# may configure this graph with different compile-time probe options.
file(LOCK "${FIXTURE_BUILD}/configure-build.lock" GUARD PROCESS TIMEOUT 180)
if(FIXTURE_TARGET STREQUAL "win31-profile")
  set(source "${CMAKE_CURRENT_LIST_DIR}/win31-profile")
  set(options "-DNTVDM_WIN31_INSTALL=${NTVDM_WIN31_INSTALL}")
else()
  set(source "${CMAKE_CURRENT_LIST_DIR}/fixtures")
  set(options "-DNTVDM_ARCH=${NTVDM_ARCH}" -DNTVDM_USE_CCACHE=ON)
  foreach(key IN ITEMS NTVDM_SERIAL_MASK NTVDM_MESSAGE_MASK NTVDM_PRINT_OUTPUT_DIR
      NTVDM_OLE_PROVIDER NTVDM_MEDIA_ORIGINAL_ROOT NTVDM_REMOTE_ENUM_STATUS)
    if(DEFINED ${key})
      list(APPEND options "-D${key}=${${key}}")
    endif()
  endforeach()
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${source}"
  -B "${FIXTURE_BUILD}" -G Ninja -DCMAKE_BUILD_TYPE=Release ${options} COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${FIXTURE_BUILD}" --target "${FIXTURE_TARGET}"
  COMMAND_ERROR_IS_FATAL ANY)
