#pragma once
#include "guest_fs.h"
#define RtlDosPathNameToNtPathName_U compat_guest_fs_dos_path_name_to_nt_path_name_u
#define RtlGetFullPathName_U compat_guest_fs_get_full_path_name_u
#define GetDriveTypeA compat_guest_fs_get_drive_type_a
#define GetFileAttributesA compat_guest_fs_get_file_attributes_a
#ifdef MVDM_OEM_SCRATCH
#include "../guest-fs/guest_oem_conversion_interface.h"
#endif
