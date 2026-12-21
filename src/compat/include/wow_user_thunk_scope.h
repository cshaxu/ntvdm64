#pragma once
#include "wow_thunk_provider.h"
typedef ULONG (WINAPI *wow_thunk_procedure)(struct _VDMFRAME *);
ULONG WINAPI wow_user_invoke_thunk(wow_thunk_procedure,struct _VDMFRAME *);
