/* Diagnostic-only TU: real modern provider, real original WSHELL callback,
 * original RET_WINEXEC, and actual adapter unwind. Never a release input. */
#include "precomp.h"
#undef WOWShellExecute
typedef WORD (WINAPI *compat_wow_test_diagnostic_guest_callback)(LPSTR, WORD, LPSTR);
#define compat_wow_shell_execute diagnostic_shell_execute
#include "../../../src/compat/wow/wow_shell_callback.c"
#undef compat_wow_shell_execute
#include <stdio.h>

static __declspec(thread) compat_wow_test_diagnostic_guest_callback compat_wow_test_guest_callback;
static __declspec(thread) BOOL compat_wow_test_exception_injected;

static void compat_wow_test_record_stack(const char *stage)
{
    char path[MAX_PATH], line[192]; DWORD size, written, error=GetLastError();
    PTD task=CURRENTPTD();
    DWORD logical=task->vpStack, cpu=VDMSTACK();
    HANDLE file;
    size=GetEnvironmentVariableA("MVDM_TEST_SHELL_EXCEPTION",path,sizeof(path));
    if(size && size+7<sizeof(path)) {
        strcat_s(path,sizeof(path),".stack");
        file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
            NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file!=INVALID_HANDLE_VALUE) {
            size=(DWORD)sprintf_s(line,sizeof(line),"%lu %lu %u %s logical=%08lX cpu=%08lX\r\n",
                GetCurrentProcessId(),GetCurrentThreadId(),task->htask16,stage,logical,cpu);
            WriteFile(file,line,size,&written,NULL);CloseHandle(file);
        }
    }
    SetLastError(error);
}

static void compat_wow_test_record_boundary(const char *stage, DWORD value)
{
    char path[MAX_PATH], line[160]; DWORD size, written, error=GetLastError();
    HANDLE file;
    size=GetEnvironmentVariableA("MVDM_TEST_SHELL_EXCEPTION",path,sizeof(path));
    if(size && size<sizeof(path)) {
        file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
            NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file!=INVALID_HANDLE_VALUE) {
            size=(DWORD)sprintf_s(line,sizeof(line),"%lu %lu %u %s %lu\r\n",
                GetCurrentProcessId(),GetCurrentThreadId(),CURRENTPTD()->htask16,stage,value);
            WriteFile(file,line,size,&written,NULL);CloseHandle(file);
        }
    }
    SetLastError(error);
}

static WORD WINAPI compat_wow_test_fault_after_original(LPSTR command, WORD show, LPSTR directory)
{
    DWORD result;
    compat_wow_test_record_stack("before-original");
    result=compat_wow_test_guest_callback(command,show,directory);
    compat_wow_test_record_stack("after-original");
    if (!compat_wow_test_exception_injected) {
        compat_wow_test_exception_injected=TRUE;
        compat_wow_test_record_boundary("original-return",result);
        RaiseException(0xe4470004,0,0,NULL);
    }
    return result;
}

HINSTANCE WINAPI compat_wow_shell_execute(HWND window,LPCSTR operation,LPCSTR file,
    LPSTR parameters,LPCSTR directory,INT show,compat_wow_test_diagnostic_guest_callback callback)
{
    compat_wow_test_diagnostic_guest_callback saved=compat_wow_test_guest_callback;
    HINSTANCE result;
    compat_wow_test_guest_callback=callback;
    __try {
        result=diagnostic_shell_execute(window,operation,file,parameters,directory,
            show,callback?compat_wow_test_fault_after_original:NULL);
    } __finally {
        /* The included production adapter must already have unwound its TLS. */
        compat_wow_test_record_boundary("tls-clear",current_callback==NULL);
        compat_wow_test_record_stack("unwind");
        compat_wow_test_guest_callback=saved;
    }
    return result;
}
