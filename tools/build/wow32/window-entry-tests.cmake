add_executable(wow-window-entry-scale EXCLUDE_FROM_ALL
  "${NTVDM_REPO}/test/compat/wow/window_entry_scale_fixture.c")
target_compile_options(wow-window-entry-scale PRIVATE /W4 /Gz /O2)
target_include_directories(wow-window-entry-scale PRIVATE
  "${private}" "${wow_private}" "${NTVDM_REPO}/src" "${NTVDM_REPO}/src/compat/include")
target_link_libraries(wow-window-entry-scale PRIVATE kernel32)
