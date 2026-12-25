#pragma once
#include <windows.h>
#include <wincon.h>
typedef struct {
    DWORD dwBitMapInfoLength;
    BITMAPINFO *lpBitMapInfo;
    DWORD dwUsage;
    HANDLE hMutex;
    void *lpBitMap;
} CONSOLE_GRAPHICS_BUFFER_INFO, *PCONSOLE_GRAPHICS_BUFFER_INFO;
BOOL WINAPI InvalidateConsoleDIBits(HANDLE,PSMALL_RECT);
VOID WINAPI SetLastConsoleEventActive(VOID);
enum { CONSOLE_UNREGISTER_VDM, CONSOLE_REGISTER_VDM, CONSOLE_REGISTER_WOW };
BOOL WINAPI RegisterConsoleVDM(DWORD,HANDLE,HANDLE,HANDLE,DWORD,LPDWORD,PVOID*,LPWSTR,DWORD,COORD,PVOID*);
enum { CONSOLE_GRAPHICS_BUFFER=2,SYSTEM_ROOT_CONSOLE_EVENT=3,VDM_CLIENT_RECT=3,VDM_CLIENT_TO_SCREEN=4 };
typedef struct {WORD Modifier,ScanCode;} APPKEY;
BOOL WINAPI SetConsoleKeyShortcuts(BOOL,BYTE,APPKEY *,DWORD);
BOOL WINAPI VDMConsoleOperation(DWORD,LPVOID);
HMENU WINAPI ConsoleMenuControl(HANDLE,UINT,UINT);
int WINAPI ShowConsoleCursor(HANDLE,BOOL);
INT_PTR MvdmDosFaultDialog(INT_PTR,HINSTANCE,LPCSTR,HWND,DLGPROC,LPARAM);
BOOL SetConsolePalette(HANDLE,HPALETTE,UINT);
#if defined(NTVDM)
#include "compat/console/console_win32_interface.h"
#include "compat/console/console_title_interface.h"
#ifdef MVDM_OPEN_CONSOLE
#include "compat/console/console_file_interface.h"
#define CreateFileA MvdmCreateFileA
#define CreateFileW MvdmCreateFileW
#endif
#ifdef MVDM_GRAPHICS_CONSOLE
#include "compat/include/console_graphics.h"
#define CreateConsoleScreenBuffer MvdmCreateConsoleScreenBuffer
#define SetConsoleActiveScreenBuffer MvdmSetConsoleActiveScreenBuffer
#define CloseHandle MvdmCloseConsoleHandle
#endif
#endif
