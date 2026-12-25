#include <windows.h>
#include <stdio.h>
#include <string.h>
static DWORD ntcon_exe_test_layout_calls,ntcon_exe_test_layout_error;

static BOOL WINAPI ntcon_exe_test_layout(LPSTR name)
{
    ++ntcon_exe_test_layout_calls;
    if (ntcon_exe_test_layout_error) { SetLastError(ntcon_exe_test_layout_error);return FALSE; }
    memcpy(name,"00000409",KL_NAMELENGTH);return TRUE;
}
static FARPROC WINAPI ntcon_exe_test_proc(HMODULE module,LPCSTR name)
{
    if (!strcmp(name,"GetConsoleKeyboardLayoutNameA")) return (FARPROC)ntcon_exe_test_layout;
    return GetProcAddress(module,name);
}
#define GetProcAddress ntcon_exe_test_proc
#include "session_fixture.h"
#undef GetProcAddress
static DWORD ntcon_exe_test_dispatch_layout(ntcon_exe_frontend_session *s,compat_console_io_request *q,compat_console_io_reply *r)
{
    *r=(compat_console_io_reply){.data=r->data};
    frontend_base_result result={TRUE};
    return ntcon_exe_dispatch(s,NULL,q,r,&result);
}
#define NTCON_EXE_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d\n",__LINE__);return 1; } } while (0)
int main(void)
{
    ntcon_exe_frontend_session owner={0};
    InitializeCriticalSection(&owner.lock);
    compat_console_io_request request={0};
    BYTE reply_data[COMPAT_CONSOLE_IO_TILE_BYTES];
    compat_console_io_reply reply={.data=reply_data};
    const DWORD retired[]={22,26,27,28,29,35,36,37};
    for(unsigned i=0;i<ARRAYSIZE(retired);i++){
        request.operation=retired[i];
        DWORD e=ntcon_exe_test_dispatch_layout(&owner,&request,&reply);
        NTCON_EXE_TEST_CHECK(e==ERROR_INVALID_DATA || (!e && !reply.result && reply.error==ERROR_INVALID_FUNCTION));
    }
    FreeConsole();NTCON_EXE_TEST_CHECK(AllocConsole());ShowWindow(GetConsoleWindow(),SW_HIDE);
    NTCON_EXE_TEST_CHECK(!ntcon_exe_test_session_console(&owner,&owner.input_handle,&owner.original));
    NTCON_EXE_TEST_CHECK(!ntcon_exe_grid_init(&owner,owner.original));
    request.operation=COMPAT_CONSOLE_IO_DOS_SNAPSHOT;
    const compat_console_dos_snapshot *snapshot=(const void *)reply_data;
    NTCON_EXE_TEST_CHECK(!ntcon_exe_test_dispatch_layout(&owner,&request,&reply) && reply.result && !snapshot->layout_error &&
        !memcmp(snapshot->layout,"00000409",KL_NAMELENGTH) && ntcon_exe_test_layout_calls==1);
    ntcon_exe_test_layout_error=ERROR_INVALID_HANDLE;
    NTCON_EXE_TEST_CHECK(!ntcon_exe_test_dispatch_layout(&owner,&request,&reply) && reply.result &&
        snapshot->layout_error==ntcon_exe_test_layout_error && reply.bytes>offsetof(compat_console_dos_snapshot,cells) && ntcon_exe_test_layout_calls==2);
    CloseHandle(owner.original);CloseHandle(owner.input_handle);FreeConsole();
    DeleteCriticalSection(&owner.lock);
    puts("PASS: retired opcodes rejected and production keyboard layout errors propagated");
    return 0;
}
