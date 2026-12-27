#include "../xp-abi/nt.h"
#include "../xp-abi/basemsg.h"
#include "../xp-abi/basevdm.h"
#include "../xp-abi/vdmapi.h"
#include "compat/base/base_transport_interface.h"
#include "compat/include/mvdm_softpc_worker_exit.h"

static const UINT *compat_base_dos_exit_status;
void compat_base_bind_dos_exit_status(const UINT *status){compat_base_dos_exit_status=status;}

static BOOL compat_base_worker_result(LONG status)
{
    if(status==STATUS_UNSUCCESSFUL && GetLastError())return FALSE;
    if(!NT_SUCCESS(status))SetLastError(RtlNtStatusToDosError(status));
    return NT_SUCCESS(status);
}
BOOL WINAPI GetNextVDMCommand(PVDMINFO info)
{
    USHORT mode=info?info->VDMState:0;
    if(!info || (mode&(INCREMENT_REENTER_COUNT|DECREMENT_REENTER_COUNT))){
        const compat_base_transport *ops;
        if(!compat_base_worker_result(compat_base_client(&ops)))return FALSE;
        if(info)return compat_base_worker_result(ops->reenter(mode));
        ULONG first=0;
        return compat_base_worker_result(ops->first(&first)) && first!=0;
    }
    ULONG exitCode=(mode&(NO_PARENT_TO_WAKE|ASKING_FOR_WOW_BINARY|ASKING_FOR_PIF))?0:info->ErrorCode;
    BASE_GET_NEXT_VDM_COMMAND_MSG cmd;
    LONG status;
    for(;;){
        cmd=(BASE_GET_NEXT_VDM_COMMAND_MSG){.VDMState=mode,.StartupInfo=&info->StartupInfo,
            .ExitCode=exitCode,.iTask=mode&ASKING_FOR_PIF?info->iTask:0};
#define COMPAT_BASE_BUFFER(field,len,src,size) if(info->size){cmd.len=info->size;cmd.field=info->src;}
        COMPAT_BASE_BUFFER(CmdLine,CmdLen,CmdLine,CmdSize)
        COMPAT_BASE_BUFFER(AppName,AppLen,AppName,AppLen)
        COMPAT_BASE_BUFFER(PifFile,PifLen,PifFile,PifLen)
        COMPAT_BASE_BUFFER(CurDirectory,CurDirectoryLen,CurDirectory,CurDirectoryLen)
        COMPAT_BASE_BUFFER(Env,EnvLen,Enviornment,EnviornmentSize)
        COMPAT_BASE_BUFFER(Title,TitleLen,Title,TitleLen)
        COMPAT_BASE_BUFFER(Desktop,DesktopLen,Desktop,DesktopLen)
        COMPAT_BASE_BUFFER(Reserved,ReservedLen,Reserved,ReservedLen)
#undef COMPAT_BASE_BUFFER
        status=compat_base_next(&cmd);
        if(!NT_SUCCESS(status) || !cmd.WaitObjectForVDM)break;
        HANDLE process=GetCurrentProcess(),copy;
        if(!DuplicateHandle(process,cmd.WaitObjectForVDM,process,&copy,SYNCHRONIZE,FALSE,0))return FALSE;
        DWORD wake=WaitForSingleObject(copy,INFINITE),err=GetLastError();
        CloseHandle(copy);
        if(wake!=WAIT_OBJECT_0){SetLastError(err);return FALSE;}
        mode|=ASKING_FOR_SECOND_TIME;exitCode=0;
    }
    info->CmdSize=NT_SUCCESS(status) || status==STATUS_INVALID_PARAMETER?cmd.CmdLen:0;
    info->AppLen=cmd.AppLen;info->PifLen=cmd.PifLen;info->CurDirectoryLen=cmd.CurDirectoryLen;
    info->EnviornmentSize=cmd.EnvLen;info->TitleLen=cmd.TitleLen;
    info->DesktopLen=cmd.DesktopLen;info->ReservedLen=cmd.ReservedLen;
    if(!compat_base_worker_result(status))return FALSE;
    info->CodePage=cmd.CodePage;info->iTask=cmd.iTask;info->CurDrive=cmd.CurrentDrive;
    info->fComingFromBat=cmd.fComingFromBat;info->dwCreationFlags=cmd.dwCreationFlags;
    info->StdIn=cmd.StdIn;info->StdOut=cmd.StdOut;info->StdErr=cmd.StdErr;
    return TRUE;
}
VOID WINAPI ExitVDM(BOOL wow,ULONG task)
{
    /* A DOS exit code fits in AL. On a host fault, let process rundown
       fail unfinished requests instead of acknowledging a normal shell exit. */
    if(!wow && compat_base_dos_exit_status && *compat_base_dos_exit_status>MAXBYTE)return;
    BASE_EXIT_VDM_MSG msg={.iWowTask=wow?task:0};
    if(wow==OPENNT_WOW_STARTUP_NOOP_EXIT)msg.ConsoleHandle=(HANDLE)(LONG_PTR)-2;
    if(compat_base_worker_result(compat_base_exit(&msg)) && msg.WaitObjectForVDM)CloseHandle(msg.WaitObjectForVDM);
}
LONG NTAPI RegisterWowExec(HWND hwnd)
{
    const compat_base_transport *ops;
    LONG status=compat_base_client(&ops);
    if(!NT_SUCCESS(status))return status;
    return ops->register_wow(HandleToULong(hwnd));
}
