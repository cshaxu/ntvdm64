/* Test-only BOP58 registration negatives. Never a release input. */
#include <windows.h>
#ifndef LFN_TEST_MISSING_INIT
void WINAPI LfnInit(void)
{
    void (__cdecl *set_cf)(ULONG);
    set_cf = (void (__cdecl *)(ULONG))GetProcAddress(GetModuleHandleW(NULL), "setCF");
    if (!set_cf) ExitProcess(98); /* Broken fixture environment. */
    set_cf(1); /* Original registration must reject initialization failure. */
}
#endif
void WINAPI LfnDispatch(void)
{
    ExitProcess(97); /* Dispatch after rejected registration is a test failure. */
}
