#pragma once
#include "guest_fs.h"
#define RtlDosPathNameToNtPathName_U guest_DosPathNameToNtPathName_U
#define RtlGetFullPathName_U guest_GetFullPathName_U
#define GetDriveTypeA compat_fs_GetDriveTypeA
#define GetFileAttributesA compat_fs_GetFileAttributesA
#ifdef MVDM_OEM_SCRATCH
#include "guest_oem_conversion.h"
#endif
