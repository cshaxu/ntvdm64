#pragma once
#include <windows.h>
#define setAX sdk_cdecl_setAX
#include <vddsvc.h>
#undef setAX
void WINAPI setAX(USHORT);
