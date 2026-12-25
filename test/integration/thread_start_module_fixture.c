#include "compat/include/thread_start_compat.h"
struct ntvdm_exe_session;
struct ntvdm_exe_session *__cdecl session_thread_current(void);

/* The loader enters the production redirector DLL entry. The DLL uses
 * the outer fixture's exported compatibility entry and bound host context. */
static int attached;
BOOLEAN VrDllInitialize(PVOID module, ULONG reason, PCONTEXT context)
{
    (void)module;
    (void)context;
    if (reason == DLL_PROCESS_ATTACH) attached = 1;
    return TRUE;
}

static DWORD __cdecl check_owner(LPVOID expected)
{
    return session_thread_current() == expected ? 0 : 1;
}

static DWORD WINAPI check_winapi(LPVOID expected)
{ return check_owner(expected); }

static int check_module(void *expected,int winapi)
{
    DWORD result = 1;
    HANDLE thread;
    if (!attached || session_thread_current() != expected) return 1;
    thread = winapi ? compat_runtime_create_winapi_thread_named(NULL,0,check_winapi,expected,0,NULL,"module-winapi") :
        compat_runtime_create_cdecl_thread_named(NULL, 0, check_owner, expected,
        0, NULL, "module-owner");
    if (!thread) return 2;
    if (WaitForSingleObject(thread, 5000) != WAIT_OBJECT_0 ||
            !GetExitCodeThread(thread, &result)) result = 3;
    CloseHandle(thread);
    return (int)result;
}

int thread_module_run(void *expected)
{
    int result=check_module(expected,0);
    return result ? result : check_module(expected,1);
}
