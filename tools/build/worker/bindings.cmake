# Project-owned conversions compile as C11 without forcing the XP worker headers.
set(binding_flags "/nologo /TC /c /MT /O2 /std:c11 /Gy /Gw /W4 /we4013 /we4028 /I\"${NTVDM_REPO}/src\"")
foreach(source IN ITEMS
    guest-memory/address guest-memory/arena worker/ccpu_host command/command
    command/command_capture command/command_request command/command_vm_capture console/console_file
    console/console_win32 console/console_window worker/dbg_registers console/dib
    console/display worker/event_thread worker/firmware guest-fs/guest_drive
    guest-fs/guest_environment guest-fs/guest_file_nt guest-fs/guest_fs guest-fs/guest_oem
    runtime/guest_threads wow/hard_error worker/host_context console/input_transport
    console/keyboard base/launch_check base/launch_dispatch base/launch_worker
    base/launcher guest-memory/lease guest-fs/media worker/monitor
    console/mouse console/mouse_binding guest-fs/package_load console/pc_input
    worker/pcm console/publication redirector/redirector_async guest-fs/roots
    server/server_config server/server_resources server/server_vdm worker/termination
    console/text_io console/transport wow/user_session console/vga
    console/vga_text vm/vm_bridge vm/vm_continuation vm/vm_ingress
    vm/vm_input vm/vm_io vm/vm_notify vm/vm_text
    vm/vm_wake worker/wait worker/worker_control wow/wow_gdi_alias
    wow/wow_page wow/wow_registry wow/wow_start_glass wow/wow_worker_state
    runtime/rtl_status worker/mvdm_softpc_observation redirector/redirector_copy redirector/redirector_local
    redirector/redirector_remote)
  get_filename_component(binding "${source}" NAME)
  worker_unit("obj/compat/${binding}.obj"
    "${NTVDM_REPO}/src/compat/${source}.c" "${binding_flags}")
endforeach()
