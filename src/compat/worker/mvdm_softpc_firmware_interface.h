#pragma once
#include "../include/system_root.h"
#include "mvdm_firmware_interface.h"
int mvdm_softpc_system_find_file(const char *,char *,uint32_t);
int mvdm_softpc_system_copy_root(char *,uint32_t);
int mvdm_softpc_system_copy_system_directory(char *,uint32_t);
int mvdm_softpc_profile_shadow_system_ini(char *,uint32_t);
