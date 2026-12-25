#include "mvdm_softpc_observation_interface.h"
#include <windows.h>
#include <stdio.h>
void compat_worker_report_dpmi_mode_state(const char *phase,ULONG mode,ULONG directory,
    USHORT segment,USHORT offset,ULONG base,ULONG limit)
{
    if(!phase)return;
    DWORD saved=GetLastError();
    char name[MAX_PATH];
    DWORD n=GetEnvironmentVariableA("MVDM_S41_DPMI_MODE_REPORT_PATH",name,sizeof name);
    if(n && n<sizeof name){
        HANDLE out=CreateFileA(name,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(out!=INVALID_HANDLE_VALUE){
            char row[112];
            snprintf(row,sizeof row,"%s cr0=%08lx cr3=%08lx csip=%04x:%04x dsbase=%08lx dslimit=%08lx\r\n",
                phase,mode,directory,(unsigned)segment,(unsigned)offset,base,limit);
            WriteFile(out,row,(DWORD)strlen(row),&n,NULL);
            CloseHandle(out);
        }
    }
    SetLastError(saved);
}
