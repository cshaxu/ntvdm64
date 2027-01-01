#pragma once
#include "guest_fs.h"
#define GetEnvironmentVariableA compat_guest_fs_env_get
#define SetEnvironmentVariableA compat_guest_fs_env_set
