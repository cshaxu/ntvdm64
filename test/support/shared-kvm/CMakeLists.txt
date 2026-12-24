# MSVC equivalent of the GNU-only public standalone consumer.
add_executable(shared-frontend "${NTVDM_REPO}/test/kvm/integration/frontend_smoke.c")
target_compile_options(shared-frontend PRIVATE /std:c11 /UNDEBUG)
target_link_libraries(shared-frontend PRIVATE kvm-session lib-console-broker)
lib_window_test_fixture(shared-frontend desktop)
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
add_custom_target(shared-frontend-check
  COMMAND "${CMAKE_COMMAND}" "-Darchives=${archives}" "-Dmap=${map}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/verify-map.cmake"
  DEPENDS shared-frontend VERBATIM)
add_test(NAME kvm.integration/kvm_frontend COMMAND shared-frontend)
set_tests_properties(kvm.integration/kvm_frontend PROPERTIES
  LABELS "integration;kvm;desktop" TIMEOUT 90 RESOURCE_LOCK "native_desktop;interactive")

# Launched directly under the observer to inherit its private ConHost.
add_executable(shared-viewport "${NTVDM_REPO}/test/integration/ntcon/shared_viewport_test.c")
target_compile_options(shared-viewport PRIVATE /std:c11)
target_link_libraries(shared-viewport PRIVATE kvm-session lib-console-broker)
