#include <windows.h>
#include <commdlg.h>
#include <stdio.h>

/* Exact production wrappers with lower services controlled. This proves the
 * seven typed scope boundaries, not native USER or real guest scheduling. */
#include "../../../src/compat/wow/wow_user_native_call_interface.h"
static compat_wow_user_native_call *compat_wow_test_current;
static unsigned compat_wow_test_errors, compat_wow_test_depth, compat_wow_test_starts, compat_wow_test_ends, compat_wow_test_leaves, compat_wow_test_mode, compat_wow_test_rejected, compat_wow_test_end_failed;
static HWND compat_wow_test_expected_owner = (HWND)0x1234, compat_wow_test_expected_return = (HWND)0x5678;
static void compat_wow_test_check(BOOL condition, const char *name)
{ if (!condition) { ++compat_wow_test_errors; printf("FAIL %s\n", name); } }
BOOL WINAPI compat_wow_user_native_call_begin(compat_wow_user_native_call *call)
{
    ++compat_wow_test_starts;
    if (compat_wow_test_rejected) { SetLastError(9001); return FALSE; }
    call->previous = compat_wow_test_current;
    compat_wow_test_current = call;
    ++compat_wow_test_depth;
    SetLastError(9002);
    return TRUE;
}
BOOL WINAPI compat_wow_user_native_call_end(compat_wow_user_native_call *call)
{
    ++compat_wow_test_ends; compat_wow_test_check(compat_wow_test_depth && compat_wow_test_current == call, "nested LIFO");
    compat_wow_test_current = call->previous;
    --compat_wow_test_depth;
    SetLastError(9003); return !compat_wow_test_end_failed;
}
__declspec(noreturn) void WINAPI compat_wow_user_native_call_failed(const char *where, DWORD error)
{
    if(!lstrcmpA(where,"comdlg-sync") && error==ERROR_PROC_NOT_FOUND)RaiseException(0xE0449703,0,0,NULL);
    compat_wow_test_check(lstrcmpA(where, "common-dialog-return") == 0 && error == 9003,
        "terminal end failure");
    RaiseException(0xE0449702, 0, 0, NULL);
    ExitProcess(99);
}
HWND WINAPI compat_wow_native_replace_text(LPFINDREPLACEA);
static BOOL compat_wow_test_native_leaf(DWORD *size, HWND owner)
{
    ++compat_wow_test_leaves;
    compat_wow_test_check(owner == compat_wow_test_expected_owner, "exact native owner");
    compat_wow_test_check(compat_wow_test_depth != 0 && GetLastError() == 7001, "native input error/execution");
    if (compat_wow_test_mode == 2) { SetLastError(7002); RaiseException(0xE0449701, 0, 0, NULL); }
    if (compat_wow_test_mode == 3) {
        FINDREPLACEA nested = {0};
        unsigned saved_mode = compat_wow_test_mode;
        nested.hwndOwner = compat_wow_test_expected_owner; compat_wow_test_mode = 1;
        compat_wow_test_check(compat_wow_native_replace_text(&nested) == compat_wow_test_expected_return, "nested native result");
        compat_wow_test_check(compat_wow_test_depth == 1 && GetLastError() == 7002, "nested restore");
        compat_wow_test_mode = saved_mode;
    }
    /* Structures are forwarded without copying or substituting output fields. */
    *size = 0x7654;
    SetLastError(7002); return compat_wow_test_mode != 0;
}
static BOOL WINAPI compat_wow_test_leaf_color(LPCHOOSECOLORA p) { return compat_wow_test_native_leaf(&p->lStructSize, p->hwndOwner); }
static BOOL WINAPI compat_wow_test_leaf_font(LPCHOOSEFONTA p) { return compat_wow_test_native_leaf(&p->lStructSize, p->hwndOwner); }
static BOOL WINAPI compat_wow_test_leaf_open(LPOPENFILENAMEA p) { return compat_wow_test_native_leaf(&p->lStructSize, p->hwndOwner); }
static BOOL WINAPI compat_wow_test_leaf_save(LPOPENFILENAMEA p) { return compat_wow_test_native_leaf(&p->lStructSize, p->hwndOwner); }
static BOOL WINAPI compat_wow_test_leaf_print(LPPRINTDLGA p) { return compat_wow_test_native_leaf(&p->lStructSize, p->hwndOwner); }
static HWND WINAPI compat_wow_test_leaf_find(LPFINDREPLACEA p) { return compat_wow_test_native_leaf(&p->lStructSize, p->hwndOwner) ? compat_wow_test_expected_return : NULL; }
static HWND WINAPI compat_wow_test_leaf_replace(LPFINDREPLACEA p) { return compat_wow_test_native_leaf(&p->lStructSize, p->hwndOwner) ? compat_wow_test_expected_return : NULL; }
#define ChooseColorA compat_wow_test_leaf_color
#define ChooseFontA compat_wow_test_leaf_font
#define GetOpenFileNameA compat_wow_test_leaf_open
#define GetSaveFileNameA compat_wow_test_leaf_save
#define PrintDlgA compat_wow_test_leaf_print
#define FindTextA compat_wow_test_leaf_find
#define ReplaceTextA compat_wow_test_leaf_replace
#include "../../../src/compat/wow/native_return_interface.h"
static unsigned compat_wow_test_sync_calls;
static BOOL compat_wow_test_export_missing;
static HMODULE compat_wow_test_module(LPCWSTR name)
{
    compat_wow_test_check(!lstrcmpW(name,L"comdlg32.dll"),"dialog module");
    return (HMODULE)&compat_wow_test_sync_calls;
}
static void WINAPI compat_wow_test_sync(HWND window,BOOL direction,DWORD type)
{
    compat_wow_test_check(window==compat_wow_test_expected_owner && direction && type==7,"sync arguments");
    ++compat_wow_test_sync_calls;
}
static FARPROC compat_wow_test_lookup(HMODULE module,LPCSTR name)
{
    compat_wow_test_check(module==(HMODULE)&compat_wow_test_sync_calls &&
        !lstrcmpA(name,"Ssync_ANSI_UNICODE_Struct_For_WOW"),"sync export");
    if(compat_wow_test_export_missing){
        SetLastError(ERROR_PROC_NOT_FOUND);
        return NULL;
    }
    union {void (WINAPI *sync)(HWND,BOOL,DWORD); FARPROC address;} entry;
    entry.sync=compat_wow_test_sync;
    return entry.address;
}
#define GetModuleHandleW compat_wow_test_module
#define GetProcAddress compat_wow_test_lookup
#include "common_dialog_exact_body.h"

#define COMPAT_WOW_TEST_VERIFY(name, request_type, modeless) do { \
    unsigned scenario; \
    for (scenario = 0; scenario != 6; ++scenario) { \
        request_type request; \
        ULONG_PTR result = 0; \
        DWORD exception = 0; \
        ZeroMemory(&request, sizeof(request)); request.hwndOwner = compat_wow_test_expected_owner; \
        compat_wow_test_starts = compat_wow_test_ends = compat_wow_test_leaves = compat_wow_test_depth = 0; \
        compat_wow_test_mode = scenario == 5 ? 1 : scenario; \
        compat_wow_test_rejected = scenario == 4; compat_wow_test_end_failed = scenario == 5; \
        SetLastError(7001); \
        __try { result = (ULONG_PTR)name(&request); } \
        __except(EXCEPTION_EXECUTE_HANDLER) { exception = GetExceptionCode(); } \
        compat_wow_test_check(compat_wow_test_depth == 0 && compat_wow_test_starts == (scenario == 3 ? 2U : 1U), "balanced entry"); \
        compat_wow_test_check(compat_wow_test_ends == (compat_wow_test_rejected ? 0U : compat_wow_test_starts), "exactly once finalization"); \
        compat_wow_test_check(compat_wow_test_leaves == (compat_wow_test_rejected ? 0U : compat_wow_test_starts), "native exactly once/no replay"); \
        compat_wow_test_check(exception == (scenario == 2 ? 0xE0449701U : scenario == 5 ? 0xE0449702U : 0U), "SEH propagation"); \
        if (scenario != 2 && scenario != 5) { \
            compat_wow_test_check(GetLastError() == (compat_wow_test_rejected ? 9001U : 7002U), "native/rejection LastError"); \
            compat_wow_test_check(result == ((scenario == 0 || compat_wow_test_rejected) ? 0 : modeless ? (ULONG_PTR)compat_wow_test_expected_return : 1), "typed native result"); \
        } \
        if (!compat_wow_test_rejected && scenario != 2) compat_wow_test_check(request.lStructSize == 0x7654, "native output forwarded"); \
    } \
    printf("COMMON_DIALOG_LEAF %s scenarios=6\n", #name); \
} while (0)
int main(void)
{
    Ssync_ANSI_UNICODE_Struct_For_WOW(compat_wow_test_expected_owner,TRUE,7);
    compat_wow_test_export_missing=TRUE;
    __try {
        Ssync_ANSI_UNICODE_Struct_For_WOW(compat_wow_test_expected_owner,TRUE,7);
        return 2;
    } __except(GetExceptionCode()==0xE0449703 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        compat_wow_test_check(compat_wow_test_sync_calls==1,"no call through missing export");
    }
    COMPAT_WOW_TEST_VERIFY(compat_wow_native_choose_color, CHOOSECOLORA, 0);
    COMPAT_WOW_TEST_VERIFY(compat_wow_native_choose_font, CHOOSEFONTA, 0);
    COMPAT_WOW_TEST_VERIFY(compat_wow_native_open_file, OPENFILENAMEA, 0);
    COMPAT_WOW_TEST_VERIFY(compat_wow_native_save_file, OPENFILENAMEA, 0);
    COMPAT_WOW_TEST_VERIFY(compat_wow_native_find_text, FINDREPLACEA, 1);
    COMPAT_WOW_TEST_VERIFY(compat_wow_native_replace_text, FINDREPLACEA, 1);
    COMPAT_WOW_TEST_VERIFY(compat_wow_native_print_dialog, PRINTDLGA, 0);
    printf("COMMON_DIALOG_BOUNDARIES errors=%u leaves=7 scenarios=42 guest_proof=0\n", compat_wow_test_errors);
    return compat_wow_test_errors ? 1 : 0;
}
