#pragma once
#include "common/native-hook/installer.h"
DWORD nthook_legacy_type(DWORD candidate,DWORD flags,DWORD *type);
DWORD nthook_legacy_type_flags(PCWSTR application,DWORD flags,DWORD *type);
DWORD nthook_native_subsystem(HANDLE child,DWORD *subsystem);
