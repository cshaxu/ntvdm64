#include <windows.h>
#include <stdio.h>

BOOL WINAPI mvdm_vdmredir_dll_entry(HINSTANCE, DWORD, LPVOID);
static HINSTANCE expected_module;
static PCONTEXT expected_context;
static DWORD expected_reason;
static BOOLEAN provider_result;
static unsigned calls, mismatches;

BOOLEAN VrDllInitialize(PVOID module, ULONG reason, PCONTEXT context)
{
    ++calls;
    if (module != expected_module || reason != expected_reason || context != expected_context)
        ++mismatches;
    return provider_result;
}

int main(void)
{
    CONTEXT context = {0};
    expected_module = GetModuleHandleW(NULL);
    expected_reason = DLL_PROCESS_ATTACH;
    expected_context = &context;
    provider_result = 0x80;
    if (mvdm_vdmredir_dll_entry(expected_module, expected_reason, &context) != TRUE)
        return 1;
    expected_reason = DLL_PROCESS_DETACH;
    expected_context = NULL;
    provider_result = FALSE;
    if (mvdm_vdmredir_dll_entry(expected_module, expected_reason, NULL) != FALSE)
        return 2;
    if (calls != 2 || mismatches) return 3;
    puts("VDMREDIR_DLL_ENTRY_PASS");
    return 0;
}
