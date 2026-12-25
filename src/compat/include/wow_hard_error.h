#pragma once
#include <windows.h>
typedef LONG (WINAPI compat_wow_hard_error_fn)(LONG,ULONG,ULONG,PULONG_PTR,ULONG,PULONG);
BOOL compat_wow_hard_error_bind(compat_wow_hard_error_fn *);
compat_wow_hard_error_fn wow_raise_hard_error;
#ifndef MAXIMUM_HARDERROR_PARAMETERS
#define MAXIMUM_HARDERROR_PARAMETERS 5
#endif
#ifndef HARDERROR_PARAMETERS_FLAGSPOS
#define HARDERROR_PARAMETERS_FLAGSPOS 4
#define HARDERROR_FLAGS_DEFDESKTOPONLY 0x20000
#endif
