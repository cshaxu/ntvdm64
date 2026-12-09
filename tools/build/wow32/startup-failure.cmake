wow_diagnostic_provider(startup-failure obj_opennt-user_queue_obj
  "${NTVDM_REPO}/test/integration/observation/wow_startup_failure_provider.c"
  "${CMAKE_BINARY_DIR}/wow32-x86.def")
wow_diagnostic_provider(shell-exception obj_compat_wow_shell_callback_obj
  "${NTVDM_REPO}/test/integration/observation/wow_shell_exception_provider.c"
  "${CMAKE_BINARY_DIR}/wow32-x86.def")

# The witness inspects original TD/VDM stack state, unlike the leaf provider.
wow_diagnostic_compile_profile(diagnostic_shell_exception_object original_wshell)
