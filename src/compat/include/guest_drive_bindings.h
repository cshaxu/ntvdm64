#pragma once
#include "guest_fs.h"
#define GetEnvironmentVariableA guest_env_get
#define SetEnvironmentVariableA guest_env_set
#define SetCurrentDirectoryA compat_fs_SetCurrentDirectoryA
