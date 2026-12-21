#include <nt.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_transport.h"

#define CALL(name) NtvdmBaseClientCallServer(&m,NULL,CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,Basep##name),sizeof(m.u.name))
static BOOL success(NTSTATUS rc)
{
    if(NT_SUCCESS(rc))return TRUE;
    if(rc!=STATUS_UNSUCCESSFUL || !GetLastError())SetLastError(RtlNtStatusToDosError(rc));
    return FALSE;
}
BOOL WINAPI GetNextVDMCommand(PVDMINFO v)
{
    BASE_API_MSG m={0};
    if(!v)return success(CALL(IsFirstVDM)) && m.u.IsFirstVDM.FirstVDM;
    USHORT flags=v->VDMState;
    if(flags&(INCREMENT_REENTER_COUNT|DECREMENT_REENTER_COUNT)){
        m.u.SetReenterCount.fIncDec=flags;
        return success(CALL(SetReenterCount));
    }
    BASE_GET_NEXT_VDM_COMMAND_MSG *g=&m.u.GetNextVDMCommand;
    ULONG code=(flags&(ASKING_FOR_PIF|ASKING_FOR_WOW_BINARY|NO_PARENT_TO_WAKE))?0:v->ErrorCode;
    for(;;){
        *g=(BASE_GET_NEXT_VDM_COMMAND_MSG){.VDMState=flags,.ExitCode=code,.StartupInfo=&v->StartupInfo};
        if(flags&ASKING_FOR_PIF)g->iTask=v->iTask;
#define TRANSFER(F) F(CmdLine,CmdLen,CmdLine,CmdSize) F(AppName,AppLen,AppName,AppLen) \
 F(PifFile,PifLen,PifFile,PifLen) F(CurDirectory,CurDirectoryLen,CurDirectory,CurDirectoryLen) \
 F(Env,EnvLen,Enviornment,EnviornmentSize) F(Desktop,DesktopLen,Desktop,DesktopLen) \
 F(Title,TitleLen,Title,TitleLen) F(Reserved,ReservedLen,Reserved,ReservedLen)
#define INPUT(p,n,a,l) if(v->l){g->p=v->a;g->n=v->l;}
        TRANSFER(INPUT)
        NTSTATUS rc=CALL(GetNextVDMCommand);
        if(NT_SUCCESS(rc) && g->WaitObjectForVDM){
            HANDLE wait;
            if(!DuplicateHandle(GetCurrentProcess(),g->WaitObjectForVDM,GetCurrentProcess(),&wait,SYNCHRONIZE,FALSE,0))return FALSE;
            DWORD result=WaitForSingleObject(wait,INFINITE),error=GetLastError();
            CloseHandle(wait);
            if(result!=WAIT_OBJECT_0){SetLastError(error);return FALSE;}
            code=0;flags|=ASKING_FOR_SECOND_TIME;
            continue;
        }
#define OUTPUT(p,n,a,l) v->l=g->n;
        TRANSFER(OUTPUT)
        if(!NT_SUCCESS(rc)){
            if(rc!=STATUS_INVALID_PARAMETER)v->CmdSize=0;
            return success(rc);
        }
        v->iTask=g->iTask;v->CurDrive=g->CurrentDrive;v->CodePage=g->CodePage;
        v->dwCreationFlags=g->dwCreationFlags;v->fComingFromBat=g->fComingFromBat;
        v->StdIn=g->StdIn;v->StdOut=g->StdOut;v->StdErr=g->StdErr;
        return TRUE;
    }
}
VOID WINAPI ExitVDM(BOOL wow,ULONG task)
{
    BASE_API_MSG m={0};
    m.u.ExitVDM.ConsoleHandle=wow==OPENNT_WOW_STARTUP_NOOP_EXIT?(HANDLE)(LONG_PTR)-2:NULL;
    m.u.ExitVDM.iWowTask=wow?task:0;
    if(success(CALL(ExitVDM)) && m.u.ExitVDM.WaitObjectForVDM)CloseHandle(m.u.ExitVDM.WaitObjectForVDM);
}
LONG NTAPI RegisterWowExec(HWND window)
{
    BASE_API_MSG m={0};
    m.u.RegisterWowExec.hwndWowExec=window;
    return CALL(RegisterWowExec);
}
