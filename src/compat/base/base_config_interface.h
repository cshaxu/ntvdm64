#pragma once
#include "../xp-abi/nt.h"
#include "compat/include/system_root.h"
#include <stdio.h>
enum {MAX_VDM_CFG_LINE=256};
BOOL BaseGetVdmConfigInfo(PCSTR,PCSTR,ULONG,ULONG,PUNICODE_STRING,PULONG);
