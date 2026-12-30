# Independently authored acceptance peers only. Never a runtime component or
# a substitute WOW provider. Objects/libraries belong to this architecture's
# existing stable Ninja tree; callers copy only test media to disposable runs.
if(NTVDM_ARCH STREQUAL "x86")
  add_executable(wow_dde_native_contract EXCLUDE_FROM_ALL
    "${NTVDM_REPO}/test/integration/observation/wow_dde_native_contract.c")
  target_compile_options(wow_dde_native_contract PRIVATE /O2 /W4 /WX)
  target_link_libraries(wow_dde_native_contract PRIVATE user32)
  set_target_properties(wow_dde_native_contract PROPERTIES
    OUTPUT_NAME DDECONTRACT RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/message-probes")
  add_library(wow_common_dialog_identity_host SHARED EXCLUDE_FROM_ALL
    "${NTVDM_REPO}/test/integration/observation/wow_common_dialog_identity.c")
  add_executable(wow_common_dialog_identity_control EXCLUDE_FROM_ALL
    "${NTVDM_REPO}/test/integration/observation/wow_common_dialog_identity.c")
  target_compile_definitions(wow_common_dialog_identity_control PRIVATE COMMON_IDENTITY_STANDALONE)
  foreach(target IN ITEMS wow_common_dialog_identity_host wow_common_dialog_identity_control)
    target_compile_options(${target} PRIVATE /O2 /W4 /WX)
    target_link_libraries(${target} PRIVATE user32)
    set_target_properties(${target} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/message-probes")
  endforeach()
  target_link_options(wow_common_dialog_identity_host PRIVATE
    /EXPORT:CommonDialogIdentity=_CommonDialogIdentity@4)
  set_target_properties(wow_common_dialog_identity_host PROPERTIES OUTPUT_NAME CDLHOST)
  set_target_properties(wow_common_dialog_identity_control PROPERTIES OUTPUT_NAME CDLCONTROL)
endif()
add_executable(wow_capture_native_control EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/integration/observation/wow_message_capture_control.c")
target_compile_options(wow_capture_native_control PRIVATE /O2 /W4 /WX)
target_link_libraries(wow_capture_native_control PRIVATE user32 version)
set_target_properties(wow_capture_native_control PROPERTIES
  OUTPUT_NAME MSGCAPTURE RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/message-probes")
add_executable(wow_pending_native_control EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/integration/observation/wow_pending_send_native_control.c")
target_compile_options(wow_pending_native_control PRIVATE /O2 /W4 /WX)
target_link_libraries(wow_pending_native_control PRIVATE user32)
set_target_properties(wow_pending_native_control PROPERTIES
  OUTPUT_NAME MSGDEATH RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/message-probes")
