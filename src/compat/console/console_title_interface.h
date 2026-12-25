#pragma once
#include <windows.h>
DWORD WINAPI MvdmGetConsoleTitleA(LPSTR,DWORD);
BOOL WINAPI MvdmSetConsoleTitleA(LPCSTR);
#define GetConsoleTitleA MvdmGetConsoleTitleA
#define SetConsoleTitleA MvdmSetConsoleTitleA
