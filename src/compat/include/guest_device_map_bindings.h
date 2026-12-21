#pragma once
#include "guest_device_map.h"
#define NtQueryInformationProcess compat_guest_query_process_information
#include "guest_fs.h"
#define GetDriveTypeA compat_fs_GetDriveTypeA
