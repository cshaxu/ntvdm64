#pragma once
#include "../wow/wow_thunk_provider_interface.h"
typedef ULONG (WINAPI *compat_wow_thunk_procedure)(struct _VDMFRAME *);
ULONG WINAPI wow_user_invoke_thunk(compat_wow_thunk_procedure,struct _VDMFRAME *);
