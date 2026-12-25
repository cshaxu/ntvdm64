function(lib_win32_provider_target name output)
  string(REGEX REPLACE "[/_]" "-" role "${name}")
  set(${output} "lib-win32-${role}" PARENT_SCOPE)
endfunction()

# Relative source stems. A product selects whole archives or individual objects.
set(win32_rpc rpc/local_binding rpc/peer)
set(win32_pipe pipe/pipe_transfer pipe/pipe_pair)
set(win32_process-observation process-observation/observation process-observation/console_members)
set(win32_file file/identity file/native_path)
set(win32_process-launch process-launch/attributes process-launch/child)
set(win32_process-image process-image/image)
set(win32_handle handle/duplicate)
set(win32_process-hook process-hook/staging process-hook/helper process-hook/payload
  process-hook/startup_hooks process-hook/minhook/src/buffer
  process-hook/minhook/src/trampoline process-hook/minhook/src/hde/hde64)
set(providers ${win32_rpc} ${win32_pipe} ${win32_process-observation} ${win32_file}
  ${win32_process-launch} ${win32_process-image} ${win32_handle} ${win32_process-hook}
  process-image/native_image process-image/application process-image/application_search)
