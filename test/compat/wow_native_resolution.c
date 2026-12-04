#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Exercise the real resolvers with one deliberately missing export. System
 * loader, InitOnce and all other symbol resolutions remain native. */
static const char *missing;
static BOOL missing_module;
static unsigned module_queries, symbol_queries;
static BOOL expect_fatal;
static unsigned expected_fatals;
#define MISSING_SERVICE_EXCEPTION ((DWORD)0xe042a012)
static HMODULE WINAPI test_module(LPCWSTR name)
{
    ++module_queries;
    if (missing_module) return NULL;
    return GetModuleHandleW(name);
}
static FARPROC WINAPI test_symbol(HMODULE module, LPCSTR name)
{
    ++symbol_queries;
    if (missing && !strcmp(missing, name)) return NULL;
    return GetProcAddress(module, name);
}
#define GetModuleHandleW test_module
#define GetProcAddress test_symbol
#ifndef CONTROLS_SOURCE
#define CONTROLS_SOURCE "../../src/compat/wow_native_controls.c"
#endif
#ifndef DIALOG_SOURCE
#define DIALOG_SOURCE "../../src/compat/wow_native_dialog.c"
#endif
#include CONTROLS_SOURCE
#include DIALOG_SOURCE
#undef GetModuleHandleW
#undef GetProcAddress
__declspec(noreturn) void WINAPI wow_user_native_call_failed(const char *name, DWORD error)
{
    if (expect_fatal && missing && !strcmp(name, missing) && error==ERROR_PROC_NOT_FOUND) {
        ++expected_fatals; RaiseException(MISSING_SERVICE_EXCEPTION,0,0,NULL);
    }
    fprintf(stderr, "unexpected fatal %s %lu\n", name, error);
    ExitProcess(2);
}
static BOOL WINAPI dialog_create_ready(void)
{
    return wow_dialog_native_ready(WOW_DIALOG_CREATE_WINDOW);
}
static unsigned verify_dialog_isolation(void)
{
    static const char *names[] = {"NtUserCreateWindowEx", "NtUserZapActiveAndFocus",
        "NtUserSetThreadState", "NtUserSetDialogSystemMenu", "NtUserQueryWindow",
        "NtUserGetThreadState"};
    unsigned i, errors=0;
    for(i=0;i<ARRAYSIZE(names);i++) {
        BOOL expected=!missing || strcmp(missing,names[i])!=0;
        SetLastError(1234);
        if(wow_dialog_native_ready((wow_dialog_native_service)i)!=expected ||
           GetLastError()!=(expected ? 1234 : ERROR_PROC_NOT_FOUND)) ++errors;
    }
    if(wow_dialog_native_ready((wow_dialog_native_service)-1) ||
       GetLastError()!=ERROR_INVALID_PARAMETER) ++errors;
    if(wow_dialog_native_ready((wow_dialog_native_service)6) ||
       GetLastError()!=ERROR_INVALID_PARAMETER) ++errors;
    /* A real independent operation remains callable when another export is
     * absent. Compare against the installed service with its inspected ABI. */
    if(!missing || strcmp(missing,"NtUserGetThreadState")) {
        typedef ULONG_PTR (WINAPI *get_thread_state_fn)(DWORD);
        get_thread_state_fn get=(get_thread_state_fn)GetProcAddress(
            GetModuleHandleW(L"win32u.dll"),"NtUserGetThreadState");
        if(wow_dialog_current_foreground()!=(BOOL)get(10)) ++errors;
    }
    return errors;
}
static BOOL WINAPI control_dimensions_ready(void)
{
    return wow_control_native_ready(WOW_CONTROL_CHAR_DIMENSIONS);
}
static unsigned verify_control_isolation(void)
{
    static const char *names[] = {"EnterReaderModeHelper", "NtUserHideCursorNoCapture", "GdiGetCharDimensions", "QueryFontAssocStatus", "GdiGetCodePage", "GdiValidateHandle", "GetTextFaceAliasW", "GetCharWidthInfo", "SetLayoutWidth", "PolyPatBlt", "NtUserSetSystemTimer", "NtUserKillSystemTimer", "NtUserGetCPD", "NtUserSetWindowState", "NtUserClearWindowState", "NtUserAlterWindowStyle", "NtUserFillWindow", "NtUserGetControlColor", "NtUserDefSetText"};
    unsigned i, errors=0;
    BOOL caught=FALSE;
    for(i=0;i<ARRAYSIZE(names);i++) {
        BOOL expected=!missing || strcmp(missing,names[i])!=0;
        SetLastError(1234);
        if(wow_control_native_ready((wow_control_native_service)i)!=expected ||
           GetLastError()!=(expected ? 1234 : ERROR_PROC_NOT_FOUND)) ++errors;
    }
    if(wow_control_native_ready((wow_control_native_service)-1) ||
       GetLastError()!=ERROR_INVALID_PARAMETER) ++errors;
    if(wow_control_native_ready((wow_control_native_service)19) ||
       GetLastError()!=ERROR_INVALID_PARAMETER) ++errors;
    if(!missing || strcmp(missing,"QueryFontAssocStatus")) {
        typedef UINT (WINAPI *font_fn)(void);
        font_fn get=(font_fn)GetProcAddress(GetModuleHandleW(L"gdi32.dll"),"QueryFontAssocStatus");
        if(wow_edit_native_QueryFontAssocStatus()!=get()) ++errors;
    }
    /* A VOID operation cannot report an absent service as ordinary success.
     * The real product failure boundary is replaced only to observe dispatch. */
    expect_fatal=missing && (!strcmp(missing,"NtUserHideCursorNoCapture") ||
        !strcmp(missing,"NtUserSetWindowState") || !strcmp(missing,"NtUserClearWindowState") ||
        !strcmp(missing,"NtUserAlterWindowStyle"));
    if(expect_fatal) {
        __try {
            if(!strcmp(missing,"NtUserHideCursorNoCapture")) wow_edit_native_HideCursorNoCapture();
            else if(!strcmp(missing,"NtUserSetWindowState")) wow_edit_native_NtUserSetWindowState(NULL,0);
            else if(!strcmp(missing,"NtUserClearWindowState")) wow_edit_native_NtUserClearWindowState(NULL,0);
            else wow_edit_native_NtUserAlterWindowStyle(NULL,0,0);
        } __except(GetExceptionCode()==MISSING_SERVICE_EXCEPTION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { caught=TRUE; }
        if(!caught || expected_fatals!=1) ++errors;
    }
    return errors;
}
int main(int argc, char **argv)
{
    BOOL (WINAPI *ready)(void);
    unsigned i, sample, errors=0, calls=10000;
    LARGE_INTEGER frequency, start, end;
    unsigned expected;
    BOOL expected_result;
    if (argc!=3) return 2;
    /* Product imports USER/GDI. This standalone resolver fixture otherwise
     * has no GDI import; establish the same loaded system dependency set. */
    if (!LoadLibraryExW(L"gdi32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) ||
        !LoadLibraryExW(L"user32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) ||
        !LoadLibraryExW(L"win32u.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32)) return 3;
    ready=strcmp(argv[1],"controls") ? dialog_create_ready : control_dimensions_ready;
    expected=strcmp(argv[1],"controls") ? 6 : 19;
    missing=strcmp(argv[2],"present") ? argv[2] : NULL;
    if (missing && !strcmp(missing,"module")) { missing=NULL; missing_module=TRUE; }
    if (missing_module) {
        SetLastError(1234);
        if (ready() || GetLastError()!=ERROR_MOD_NOT_FOUND || symbol_queries) ++errors;
        missing_module=FALSE;
    }
    expected_result=!missing || strcmp(missing,expected==6 ? "NtUserCreateWindowEx" : "GdiGetCharDimensions")!=0;
    QueryPerformanceFrequency(&frequency);
    for(sample=0;sample<9;sample++) {
        unsigned before=symbol_queries;
        QueryPerformanceCounter(&start);
        for(i=0;i<calls;i++) {
            BOOL result;
            SetLastError(1234); result=ready();
            if (result!=expected_result || GetLastError()!=(expected_result ? 1234 : ERROR_PROC_NOT_FOUND)) ++errors;
        }
        QueryPerformanceCounter(&end);
        printf("resolver family=%s missing=%s sample=%u calls=%u symbols=%u us=%.3f errors=%u\n",argv[1],argv[2],sample,calls,symbol_queries-before,1e6*(end.QuadPart-start.QuadPart)/frequency.QuadPart,errors);
    }
#ifdef EXPECT_RETRY
    if(symbol_queries!=expected*(missing ? 9*calls : 1)) ++errors;
#else
    if(symbol_queries!=expected) ++errors;
#endif
    if(expected==6) errors+=verify_dialog_isolation();
    else errors+=verify_control_isolation();
    printf("resolver_done symbols=%u modules=%u errors=%u\n",symbol_queries,module_queries,errors);
    return errors ? 1 : 0;
}
