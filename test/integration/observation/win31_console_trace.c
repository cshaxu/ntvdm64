// Test-only Console text interception. Original calls/results remain unchanged.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "../../../src/lib-win32/process-hook/startup_hooks_interface.h"
#ifdef WIN31_CONSOLE_FIXTURE
BOOL WINAPI FixtureWriteConsoleA(HANDLE,const VOID*,DWORD,LPDWORD,LPVOID);
#define WriteConsoleA FixtureWriteConsoleA
#endif
typedef BOOL (WINAPI *WriteFn)(HANDLE,const VOID*,DWORD,LPDWORD,LPVOID);
static WriteFn original_write;
static HANDLE log_handle=INVALID_HANDLE_VALUE;
static CRITICAL_SECTION log_lock;
static BOOL WINAPI observed_write(HANDLE output,const VOID *buffer,DWORD length,LPDWORD written,LPVOID reserved) {
    DWORD previous=GetLastError(),bytes;char header[96];
    EnterCriticalSection(&log_lock);
    int count=_snprintf_s(header,sizeof(header),_TRUNCATE,"\r\n[console-write tick=%llu length=%lu]\r\n",GetTickCount64(),length);
    if(count>0)WriteFile(log_handle,header,(DWORD)count,&bytes,NULL);
    if(buffer&&length)WriteFile(log_handle,buffer,length,&bytes,NULL);
    LeaveCriticalSection(&log_lock);
    SetLastError(previous);
    return original_write(output,buffer,length,written,reserved);
}
static void __cdecl initialize_trace(void) {
    wchar_t path[32768];DWORD count=GetEnvironmentVariableW(L"WIN31_CONSOLE_TRACE",path,32768);
    if(!count)return;
    if(count>=32768 || _wcsnicmp(path,L"Z:\\ntvdm64\\current\\",sizeof(L"Z:\\ntvdm64\\current\\")/sizeof(WCHAR)-1) || wcsstr(path,L"\\..\\"))ExitProcess(127);
    log_handle=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,0,NULL);
    if(log_handle==INVALID_HANDLE_VALUE)ExitProcess(127);
    InitializeCriticalSection(&log_lock);
    original_write=WriteConsoleA;
    DWORD error=lib_win32_process_hook_startup_begin();
    if(!error)error=lib_win32_process_hook_startup_attach(&original_write,(void *)observed_write);
    if(error){lib_win32_process_hook_startup_abort();ExitProcess(127);}
    if(lib_win32_process_hook_startup_commit())ExitProcess(127);
}
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *win31_console_trace_entry)(void)=initialize_trace;
