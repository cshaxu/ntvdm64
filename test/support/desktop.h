#pragma once
#include <windows.h>
#include <wchar.h>

// Keep the user's keyboard layouts and GDI capabilities without using the
// user's desktop. Narrow environment blocks need no special variables.
static BOOL private_desktop(HDESK desktop)
{
    DWORD bytes;
    BOOL input = TRUE;
    WCHAR name[128];
    return desktop && GetUserObjectInformationW(desktop, UOI_NAME, name, sizeof(name), &bytes)
        && _wcsicmp(name, L"Default") && _wcsicmp(name, L"Winlogon")
        && GetUserObjectInformationW(desktop, UOI_IO, &input, sizeof(input), &bytes) && !input;
}
