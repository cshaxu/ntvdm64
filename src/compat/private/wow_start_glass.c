#include "compat/include/wow_native_environment.h"
void ShowStartGlass(DWORD duration) {
    DWORD saved = GetLastError();
    HMODULE module = GetModuleHandleW(L"user32.dll");
    FARPROC proc = module ? GetProcAddress(module, "ShowStartGlass") : NULL;
    if (!proc) RaiseFailFastException(NULL, NULL, 0);
    SetLastError(saved);
    ((void (WINAPI *)(DWORD))proc)(duration);
}
