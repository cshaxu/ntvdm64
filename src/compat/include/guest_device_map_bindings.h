#pragma once
#include "../guest-fs/guest_device_map_interface.h"
#define NtQueryInformationProcess compat_guest_fs_query_process_information
#include "guest_fs.h"
#define GetDriveTypeA compat_guest_fs_get_drive_type_a
