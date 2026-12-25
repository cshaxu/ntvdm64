#include "compat/wow/wow_native_environment_interface.h"
#include <stdio.h>

int main(void)
{
    WCHAR name[64];
    HDESK original=GetThreadDesktop(GetCurrentThreadId());
    swprintf_s(name, ARRAYSIZE(name), L"ntvdm-start-glass-%lu", GetCurrentProcessId());
    HDESK desktop=CreateDesktopW(name, NULL, NULL, 0, GENERIC_ALL, NULL);
    if (!desktop) return 1;
    BOOL bound=original && SetThreadDesktop(desktop);
    if (bound) {
        ShowStartGlass(1);
        ShowStartGlass(0);
    }
    BOOL restored=bound && SetThreadDesktop(original);
    BOOL closed=CloseDesktop(desktop);
    if (!restored || !closed) return 1;
    puts("PASS WOW StartGlass private desktop");
    return 0;
}
