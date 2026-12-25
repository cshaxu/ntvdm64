#include "child_interface.h"
DWORD lib_win32_process_launch_commit(PROCESS_INFORMATION *child,DWORD error,BOOL resume)
{
    if(!error && resume && ResumeThread(child->hThread)==(DWORD)-1)error=GetLastError();
    if(error) {
        if(child->hProcess) {
            BOOL terminated=TerminateProcess(child->hProcess,error);
            if(WaitForSingleObject(child->hProcess,terminated ? 5000 : 0)!=WAIT_OBJECT_0)
                OutputDebugStringW(L"Native child termination unconfirmed\n");
            CloseHandle(child->hProcess);
        }
        if(child->hThread)CloseHandle(child->hThread);
        ZeroMemory(child,sizeof(*child));
        SetLastError(error);
    }
    return error;
}
