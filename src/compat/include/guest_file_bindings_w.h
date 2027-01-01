#pragma once
#include "guest_fs.h"
#define CreateFileW compat_guest_fs_open_w
#define DefineDosDeviceW compat_guest_fs_define_dos_device_w
#ifdef MVDM_OEM_SCRATCH
#include "../guest-fs/guest_oem_conversion_interface.h"
#endif
