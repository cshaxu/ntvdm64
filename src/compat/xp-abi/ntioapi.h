#pragma once
#include "../guest-fs/guest_file_nt_interface.h"
typedef FILE_INFORMATION_CLASS ADAPTER_FILE_INFORMATION_CLASS;
typedef ULONG ADAPTER_FS_INFORMATION_CLASS;
#ifndef FILE_REMOVABLE_MEDIA
#define FILE_REMOVABLE_MEDIA 0x00000001
#endif
