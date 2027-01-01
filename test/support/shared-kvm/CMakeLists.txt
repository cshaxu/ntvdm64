# MSVC link-map coverage for the public archives.
# Check archive resolution only, without opening a Console or Window.
add_executable(shared-frontend frontend_link.c)
target_compile_options(shared-frontend PRIVATE /std:c11)
target_link_libraries(shared-frontend PRIVATE kvm-session lib-console-broker)
set(map "${CMAKE_CURRENT_BINARY_DIR}/frontend.map")
target_link_options(shared-frontend PRIVATE "/MAP:${map}")
set(archives lib-base-core lib-window lib-console lib-console-broker kvm-base kvm-window kvm-console kvm-session)
# test/kvm checks the producers. This target owns only the local link.
get_property(edges TARGET shared-frontend PROPERTY LINK_LIBRARIES)
if(NOT edges STREQUAL "kvm-session;lib-console-broker")
  message(FATAL_ERROR "Unexpected shared frontend dependencies: ${edges}")
endif()
set_property(TARGET shared-frontend APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/verify-map.cmake")
add_custom_command(TARGET shared-frontend POST_BUILD
  COMMAND "${CMAKE_COMMAND}" "-Darchives=${archives}" "-Dmap=${map}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify-map.cmake"
  VERBATIM)
