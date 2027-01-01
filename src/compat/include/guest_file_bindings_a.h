#pragma once
#include "guest_fs.h"
#undef GetWindowsDirectory
#define GetWindowsDirectory NtvdmGetWindowsDirectoryA
#define CreateFileA compat_guest_fs_create_file_a
