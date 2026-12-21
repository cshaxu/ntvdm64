# Project-owned conversions compile as C11 without forcing the XP worker headers.
set(binding_flags "/nologo /TC /c /MT /O2 /std:c11 /Gy /Gw /W4 /we4013 /we4028 /I\"${NTVDM_REPO}/src\" /I\"${NTVDM_REPO}/src/lib-nxvm\"")
foreach(binding IN ITEMS
    address arena ccpu_host command command_capture
    command_request command_vm_capture console_file console_win32 console_window
    dbg_registers dib display event_thread firmware
    guest_drive guest_environment guest_file_nt guest_fs guest_oem
    guest_threads hard_error host_context input_transport keyboard
    launch_check launch_dispatch launch_worker launcher lease
    media monitor mouse mouse_binding native_publication
    native_text pc_input pcm publication redirector_async
    roots server_config server_resources server_vdm termination
    text_io transport user_session vga vga_text
    vm_bridge vm_continuation vm_ingress vm_input vm_io
    vm_notify vm_text vm_wake wait worker_control
    wow_gdi_alias wow_page wow_registry wow_start_glass wow_worker_state)
  worker_unit("obj/compat/${binding}.obj"
    "${NTVDM_REPO}/src/compat/private/${binding}.c" "${binding_flags}")
endforeach()
foreach(binding IN ITEMS rtl_status mvdm_softpc_observation redirector_copy redirector_local redirector_remote)
  worker_unit("obj/compat/${binding}.obj"
    "${NTVDM_REPO}/src/compat/${binding}.c" "${binding_flags}")
endforeach()
