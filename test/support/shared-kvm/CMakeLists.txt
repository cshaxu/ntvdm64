# MSVC equivalent of the GNU-only public standalone consumer.
# Check archive resolution only, without opening a Console or Window.
add_executable(shared-frontend frontend_link.c)
target_compile_options(shared-frontend PRIVATE /std:c11)
target_link_libraries(shared-frontend PRIVATE kvm-session lib-console-broker)
set(map "${CMAKE_CURRENT_BINARY_DIR}/frontend.map")
target_link_options(shared-frontend PRIVATE "/MAP:${map}")
set(archives lib-base lib-window lib-console lib-console-broker kvm-base kvm-window kvm-console kvm-session)
foreach(owner IN ITEMS ${archives} lib-types kvm-types shared-frontend)
  foreach(property LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
    get_property(edges TARGET ${owner} PROPERTY ${property})
    foreach(edge IN LISTS edges)
      string(REGEX REPLACE "^[$]<LINK_ONLY:([^>]+)>$" "\\1" dep "${edge}")
      if(NOT dep IN_LIST archives AND NOT dep MATCHES "^(lib-types|kvm-types|user32|gdi32|bcrypt)$")
        message(FATAL_ERROR "Unexpected shared frontend dependency: ${owner} -> ${edge}")
      endif()
    endforeach()
  endforeach()
endforeach()
set_property(TARGET shared-frontend APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/verify-map.cmake")
add_custom_command(TARGET shared-frontend POST_BUILD
  COMMAND "${CMAKE_COMMAND}" "-Darchives=${archives}" "-Dmap=${map}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify-map.cmake"
  VERBATIM)
