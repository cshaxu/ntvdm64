#include "control-client/precomp.h"
#include <stdio.h>

static unsigned failures, calls;
static BOOL reject;
static HANDLE seen_module;
#define INSTANCE ((HANDLE)(ULONG_PTR)0x45671234)
#define CHECK(x) do { if (!(x)) { ++failures; printf("FAIL line=%d\n", __LINE__); } } while (0)

static void exercise_original_macros(void)
{
    CHECK(GETEXPWINVER(INSTANCE) == 0x1234030a);
    CHECK(seen_module == INSTANCE);
    CHECK(GETEXPWINVER(NULL) == 0x1234030a);
    CHECK(seen_module == GetModuleHandle(NULL));
}

/* The consumer above expands the original variable-name bindings. Below,
 * refer to actual table members without those private consumer macros. */
#undef pfnGetExpWinVer
#undef pfn16GlobalAlloc
#undef pfn16GlobalFree
#undef pfnWOWTellWOWThehDlg
static PFNWOWHANDLERSIN callbacks;
static unsigned dialog_calls;
const struct tagAPFNWOWHANDLERSIN *WINAPI wow_user_registered_callbacks(void)
{
    return &callbacks;
}
static DWORD WINAPI module_version(HANDLE module)
{
    ++calls;
    seen_module = module;
    return 0x1234030a;
}
static WORD WINAPI allocate_dialog_ds(UINT flags, DWORD bytes)
{
    ++dialog_calls;
    CHECK(flags == (GHND | GMEM_SHARE) && bytes == 256);
    SetLastError(44731);
    return reject ? 0 : 0x4321;
}
static VOID WINAPI free_dialog_ds(WORD memory)
{
    ++dialog_calls;
    CHECK(memory == 0x4321);
    SetLastError(44732);
}
/* wow_shared_user_abi.h selects WINAPI for the CCPU callback table. */
static VOID WINAPI initialize_dialog(HWND window)
{
    ++dialog_calls;
    CHECK(window == (HWND)(ULONG_PTR)0x1234);
    SetLastError(44733);
}
static void exercise_original_dialog_callbacks(void)
{
    HANDLE memory;
    callbacks.pfn16GlobalAlloc = allocate_dialog_ds;
    callbacks.pfn16GlobalFree = free_dialog_ds;
    callbacks.pfnWOWTellWOWThehDlg = initialize_dialog;
    reject = FALSE;
    memory = GetEditDS();
    CHECK((ULONG_PTR)memory == 0x4321 && GetLastError() == 44731);
    ReleaseEditDS(memory);
    CHECK(GetLastError() == 44732);
    /* Original ReleaseEditDS passes LOWORD, not a native HGLOBAL/pointer. */
    ReleaseEditDS((HANDLE)(ULONG_PTR)0x98764321);
    CHECK(GetLastError() == 44732);
    TellWOWThehDlg((HWND)(ULONG_PTR)0x1234);
    CHECK(GetLastError() == 44733);
    reject = TRUE;
    CHECK(GetEditDS() == NULL && GetLastError() == 44731);
    TellWOWThehDlg((HWND)(ULONG_PTR)0x1234);
    CHECK(GetLastError() == 44733 && dialog_calls == 6);
}
int __cdecl main(void)
{
    callbacks.pfnGetExpWinVer = module_version;
    exercise_original_macros();
    CHECK(calls == 2);
    exercise_original_dialog_callbacks();
    printf("WOW_EDIT_ORIGINAL_MEMORY_MACROS failures=%u calls=%u\n", failures, calls);
    return failures ? 3 : 0;
}
