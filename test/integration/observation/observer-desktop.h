#pragma once
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "../../support/desktop.h"

static BOOL observer_desktop_path_w(HDESK desktop, WCHAR path[MAX_PATH])
{
    HWINSTA station = GetProcessWindowStation();
    DWORD bytes;
    WCHAR actual[128], name[128];
    if (!private_desktop(desktop) ||
        !GetUserObjectInformationW(station, UOI_NAME, actual, sizeof(actual), &bytes) ||
        !GetUserObjectInformationW(desktop, UOI_NAME, name, sizeof(name), &bytes)) {
        fputs("Observer requires an isolated suite desktop\n", stderr);
        return FALSE;
    }
    return swprintf_s(path, MAX_PATH, L"%ls\\%ls", actual, name) > 0;
}

static __inline BOOL observer_desktop_path(HDESK desktop, char path[MAX_PATH])
{
    WCHAR full[MAX_PATH];
    return observer_desktop_path_w(desktop, full) &&
        WideCharToMultiByte(CP_ACP, 0, full, -1, path, MAX_PATH, NULL, NULL) > 0;
}

/* AllocConsole uses this process's launch settings. Hiding the HWND after
 * allocation is too late to prevent delegation to a different terminal. */
static __inline BOOL observer_hidden_start(void)
{
    STARTUPINFOW start;
    GetStartupInfoW(&start);
    return (start.dwFlags & STARTF_USESHOWWINDOW) && start.wShowWindow == SW_HIDE;
}
