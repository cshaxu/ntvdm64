#pragma once
#include "common/native-hook/installer_interface.h"
BOOL nthook_dll_legacy_type(DWORD type,DWORD flags);
BOOL nthook_dll_legacy_image(PCWSTR application,DWORD flags);
#define NTHOOK_DLL_COMMAND_CAPACITY 32768u
PCWSTR nthook_dll_image_tail(PCWSTR app,PCWSTR line,PWSTR path);
