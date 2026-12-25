#pragma once
#include <windows.h>
HMODULE WINAPI compat_guest_fs_package_load(PCSTR image);
#undef LoadLibrary
#define LoadLibrary compat_guest_fs_package_load
