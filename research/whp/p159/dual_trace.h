#include <windows.h>
#pragma once
#include <stdio.h>
static void dual_trace(const char *event)
{
    WCHAR path[MAX_PATH];
    DWORD n=GetEnvironmentVariableW(L"NTVDM_WHP_TRACE",path,MAX_PATH);
    if (!n || n>=MAX_PATH) return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
                            NULL,OPEN_ALWAYS,0,NULL);
    if (file==INVALID_HANDLE_VALUE) return;
    DWORD written;
    WriteFile(file,event,(DWORD)strlen(event),&written,NULL);
    CloseHandle(file);
}

#define NTVDM_EXE_CPU_TRACE dual_trace
#define NTVDM_EXE_CPU_EXIT(event,pe) dual_observe_exit((event).ExitReason,pe)
static void dual_observe_exit(unsigned reason,int protected_mode)
{
    static BOOL first=TRUE, protected_seen;
    static ULONGLONG sample;
    if (first) {
        char message[64];
        sprintf_s(message,sizeof message,"1 exit %x\n",reason);
        NTVDM_EXE_CPU_TRACE(message);
        first=FALSE;
    }
    if (protected_mode && !protected_seen) {
        NTVDM_EXE_CPU_TRACE("protected mode\n");
        protected_seen=TRUE;
    }
    if (GetTickCount64()-sample>=2000) {
        sample=GetTickCount64();
        NTVDM_EXE_CPU_TRACE("vp exit\n");
    }
}
