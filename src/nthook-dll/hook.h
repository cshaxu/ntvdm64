#pragma once
#include "common/native-hook/installer.h"
BOOL nthook_legacy_type(DWORD type,DWORD flags);
BOOL nthook_legacy_image(PCWSTR application,DWORD flags);
#define NTHOOK_COMMAND_CAPACITY 32768u
PCWSTR nthook_image_tail(PCWSTR app,PCWSTR line,PWSTR path);
