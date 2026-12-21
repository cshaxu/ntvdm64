#include "compat/include/wow_native_environment.h"
void ShowStartGlass(DWORD timeout)
{
    DWORD err=GetLastError();
    HMODULE u=GetModuleHandleW(L"user32.dll");
    typedef void (WINAPI *glass)(DWORD);
    glass show=u?(glass)GetProcAddress(u,"ShowStartGlass"):NULL;
    if(!show)RaiseFailFastException(NULL,NULL,0);
    SetLastError(err);
    show(timeout);
}
