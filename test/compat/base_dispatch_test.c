#include <nt.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"

static unsigned checks, selected, calls;
static DWORD caller;
static NTSTATUS transport_failure, get_result;
static HANDLE supplied_wait;
static ULONG release_wait;
static USHORT get_flags, get_length;
static ULONGLONG supplied_direct;
static unsigned activations;
static DWORD activation_error;
static DWORD activate(struct compat_console_activation *context, BOOL active)
{ (void)context; if(active)++activations; return activation_error; }
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x); exit(1); } } while (0)
static NTSTATUS hit(unsigned operation)
{
    CHECK(GetCurrentThreadId() == caller);
    selected = operation; ++calls;
    return STATUS_SUCCESS;
}
static NTSTATUS status(DWORD error)
{
    CHECK(GetCurrentThreadId() == caller);
    return error ? STATUS_UNSUCCESSFUL : transport_failure;
}
static NTSTATUS check(PBASE_CHECKVDM_MSG p) { CHECK(p); return hit(1); }
static NTSTATUS get(PBASE_GET_NEXT_VDM_COMMAND_MSG p,HANDLE *wait,ULONGLONG *direct)
{ CHECK(p && wait && direct); *wait=supplied_wait; *direct=supplied_direct;
  p->VDMState=get_flags; p->CmdLen=get_length; hit(2); return get_result; }
static NTSTATUS update(PBASE_UPDATE_VDM_ENTRY_MSG p) { CHECK(p); return hit(3); }
static BOOL expected_notify, expected_wow;static ULONG expected_task;
static NTSTATUS exit_vdm(BOOL wow,BOOL notify,ULONG task,ULONG *release)
{ CHECK(wow==expected_wow && notify==expected_notify && task==expected_task && release); *release=release_wait; return hit(4); }
static NTSTATUS code(HANDLE parent,ULONG *value)
{ CHECK(parent==(HANDLE)17 && value); *value=37; return hit(5); }
static NTSTATUS reenter(ULONG value)
{ CHECK(value==INCREMENT_REENTER_COUNT); return hit(6); }
static NTSTATUS register_wow(ULONG window) { CHECK(window==23); return hit(7); }
static NTSTATUS first(ULONG *value) { CHECK(value); *value=1; return hit(8); }
int main(void)
{
    const ntvdm_base_transport transport={status,check,get,update,exit_vdm,code,reenter,register_wow,first};
    BASE_API_MSG m={0};
    const ntvdm_base_transport *t;
    unsigned i;
    caller=GetCurrentThreadId();
    CHECK(!NT_SUCCESS(ntvdm_base_client(&t)));
    ntvdm_base_bind_transport(&transport);

    {
        static const ULONG values[]={0,1,0x7fff,0xffff,0x10000,0x80000000u,0xffffffffu};
        int h; unsigned k;
        for(h=-2;h<=1;h++)for(k=0;k<sizeof(values)/sizeof(values[0]);k++){
            expected_notify=h==-2;
            expected_wow=expected_notify || values[k]!=0;
            expected_task=values[k];
            ZeroMemory(&m,sizeof(m));
            m.u.ExitVDM.ConsoleHandle=(HANDLE)(LONG_PTR)h;
            m.u.ExitVDM.iWowTask=values[k];
            CHECK(ntvdm_base_exit(&m.u.ExitVDM)==STATUS_SUCCESS);
            CHECK(m.u.ExitVDM.iWowTask==values[k] && !m.u.ExitVDM.WaitObjectForVDM);
        }
        expected_notify=expected_wow=0;expected_task=0;
    }
    for(i=0;i<8;++i) {
        ZeroMemory(&m,sizeof(m)); selected=calls=0;
        if(i==4)m.u.GetVDMExitCode.hParent=(HANDLE)17;
        if(i==5)m.u.SetReenterCount.fIncDec=INCREMENT_REENTER_COUNT;
        if(i==6)m.u.RegisterWowExec.hwndWowExec=(HANDLE)23;
        for(int failed=0;failed<2;failed++) {
            transport_failure=failed?STATUS_PORT_DISCONNECTED:STATUS_SUCCESS;
            NTSTATUS rc=ntvdm_base_client(&t);
            if(NT_SUCCESS(rc))switch(i){
            case 0:rc=t->check(&m.u.CheckVDM);break;
            case 1:rc=ntvdm_base_next(&m.u.GetNextVDMCommand);break;
            case 2:rc=t->update(&m.u.UpdateVDMEntry);break;
            case 3:rc=ntvdm_base_exit(&m.u.ExitVDM);break;
            case 4:rc=t->exit_code(m.u.GetVDMExitCode.hParent,&m.u.GetVDMExitCode.ExitCode);break;
            case 5:rc=t->reenter(m.u.SetReenterCount.fIncDec);break;
            case 6:rc=t->register_wow(HandleToUlong(m.u.RegisterWowExec.hwndWowExec));break;
            case 7:rc=t->first(&m.u.IsFirstVDM.FirstVDM);break;
            }
            CHECK(rc==transport_failure && selected==i+1 && calls==1);
            if(i==4)CHECK(m.u.GetVDMExitCode.ExitCode==37);
            if(i==7)CHECK(m.u.IsFirstVDM.FirstVDM==1);
        }
        transport_failure=STATUS_SUCCESS;
    }
    /* Actual C1 projection plus B duplicate/transfer/rollback ownership. */
    {
        HANDLE first_wait=CreateEventW(NULL,TRUE,FALSE,NULL), duplicate=NULL;
        DWORD flags;
        CHECK(first_wait && DuplicateHandle(GetCurrentProcess(),first_wait,GetCurrentProcess(),
            &duplicate,0,FALSE,DUPLICATE_SAME_ACCESS));
        ZeroMemory(&m,sizeof(m)); supplied_wait=first_wait;
        CHECK(ntvdm_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        CHECK(m.u.GetNextVDMCommand.WaitObjectForVDM==first_wait);
        ZeroMemory(&m,sizeof(m)); supplied_wait=duplicate;
        CHECK(ntvdm_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        CHECK(m.u.GetNextVDMCommand.WaitObjectForVDM==first_wait && !GetHandleInformation(duplicate,&flags));
        supplied_wait=NULL; get_length=1; supplied_direct=71;
        ntvdm_base_set_activation(activate,NULL);
        ZeroMemory(&m,sizeof(m)); m.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF;
        CHECK(ntvdm_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        CHECK(!ntvdm_base_observation_direct() && activations==1);
        m.u.GetNextVDMCommand.VDMState=ASKING_FOR_ENVIRONMENT;
        CHECK(ntvdm_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        CHECK(!ntvdm_base_observation_direct() && activations==1);
        ZeroMemory(&m,sizeof(m)); get_length=0; get_flags=RETURN_ON_NO_COMMAND; get_result=STATUS_NO_MEMORY;
        CHECK(ntvdm_base_next(&m.u.GetNextVDMCommand)==STATUS_NO_MEMORY);
        CHECK(ntvdm_base_observation_direct()==71 && activations==1);
        ZeroMemory(&m,sizeof(m)); get_result=STATUS_SUCCESS; get_flags=0; get_length=1; activation_error=ERROR_ACCESS_DENIED;
        CHECK(ntvdm_base_next(&m.u.GetNextVDMCommand)==STATUS_UNSUCCESSFUL);
        CHECK(GetLastError()==ERROR_ACCESS_DENIED && activations==2);
        ZeroMemory(&m,sizeof(m)); release_wait=2;
        CHECK(!NT_SUCCESS(ntvdm_base_exit(&m.u.ExitVDM)));
        CHECK(GetHandleInformation(first_wait,&flags) && !m.u.ExitVDM.WaitObjectForVDM);
        release_wait=1;
        CHECK(ntvdm_base_exit(&m.u.ExitVDM)==STATUS_SUCCESS);
        CHECK(m.u.ExitVDM.WaitObjectForVDM==first_wait && CloseHandle(first_wait));
        CHECK(!NT_SUCCESS(ntvdm_base_exit(&m.u.ExitVDM)));
    }
    ntvdm_base_bind_transport(NULL);
    CHECK(!NT_SUCCESS(ntvdm_base_client(&t)));
    puts("PASS eight same-thread BASE callbacks, typed requests, disconnected transport and unbind; transport mocked");
    printf("PASS %u assertions\n",checks);
    return 0;
}
