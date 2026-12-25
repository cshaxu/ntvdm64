#pragma once
#include <windows.h>
struct _VDMFRAME;
typedef struct { BOOL who_called,thunk_dde; } wow_thunk_mode;
typedef struct { DWORD call,task,ax,args,return_ip; } wow_thunk_frame;
typedef struct {
    VOID (WINAPI *capture)(wow_thunk_mode *);
    VOID (WINAPI *restore)(const wow_thunk_mode *);
    VOID (WINAPI *frame)(struct _VDMFRAME *,wow_thunk_frame *);
} compat_wow_thunk_provider;
BOOL WINAPI compat_wow_thunk_bind(const compat_wow_thunk_provider *);
