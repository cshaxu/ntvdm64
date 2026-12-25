#include <windows.h>
#include <stdio.h>

BOOL WINAPI mvdm_vdmredir_dll_entry(HINSTANCE, DWORD, LPVOID);
static HINSTANCE vdmredir_dll_test_expected_module;
static PCONTEXT vdmredir_dll_test_expected_context;
static DWORD vdmredir_dll_test_expected_reason;
static BOOLEAN vdmredir_dll_test_provider_result;
static unsigned vdmredir_dll_test_calls, vdmredir_dll_test_mismatches;

BOOLEAN VrDllInitialize(PVOID module, ULONG reason, PCONTEXT context)
{
    ++vdmredir_dll_test_calls;
    if (module != vdmredir_dll_test_expected_module || reason != vdmredir_dll_test_expected_reason || context != vdmredir_dll_test_expected_context)
        ++vdmredir_dll_test_mismatches;
    return vdmredir_dll_test_provider_result;
}

int main(void)
{
    CONTEXT context = {0};
    vdmredir_dll_test_expected_module = GetModuleHandleW(NULL);
    vdmredir_dll_test_expected_reason = DLL_PROCESS_ATTACH;
    vdmredir_dll_test_expected_context = &context;
    vdmredir_dll_test_provider_result = 0x80;
    if (mvdm_vdmredir_dll_entry(vdmredir_dll_test_expected_module, vdmredir_dll_test_expected_reason, &context) != TRUE)
        return 1;
    vdmredir_dll_test_expected_reason = DLL_PROCESS_DETACH;
    vdmredir_dll_test_expected_context = NULL;
    vdmredir_dll_test_provider_result = FALSE;
    if (mvdm_vdmredir_dll_entry(vdmredir_dll_test_expected_module, vdmredir_dll_test_expected_reason, NULL) != FALSE)
        return 2;
    if (vdmredir_dll_test_calls != 2 || vdmredir_dll_test_mismatches) return 3;
    puts("VDMREDIR_DLL_ENTRY_PASS");
    return 0;
}
