#pragma once
#include "compat/guest-fs/guest_drives_interface.h"
typedef enum { NTVDM_EXE_FS_IDLE_ONLY, NTVDM_EXE_FS_WORKER_FINAL } ntvdm_exe_fs_retirement;
DWORD ntvdm_exe_guest_fs_instances_begin(compat_guest_fs_drives *);
DWORD ntvdm_exe_guest_fs_instances_end(ntvdm_exe_fs_retirement);
