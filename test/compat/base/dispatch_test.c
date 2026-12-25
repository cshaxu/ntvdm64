#include <nt.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <ntlpcapi.h>
#include <ntcsrmsg.h>
#include <basemsg.h>
#include <basevdm.h>
#include <vdmapi.h>
#include "compat/base/base_client_interface.h"
#include "compat/base/base_transport_interface.h"

static unsigned compat_base_test_checks, compat_base_test_selected, compat_base_test_calls;
static DWORD compat_base_test_caller;
static NTSTATUS compat_base_test_transport_failure, compat_base_test_get_result;
static HANDLE compat_base_test_supplied_wait;
static ULONG compat_base_test_release_wait;
static USHORT compat_base_test_get_flags, compat_base_test_get_length;
static ULONGLONG compat_base_test_supplied_direct;
static unsigned compat_base_test_activations;
static DWORD compat_base_test_activation_error;
static DWORD compat_base_test_activate(struct compat_console_activation *context, BOOL active)
{ (void)context; if(active)++compat_base_test_activations; return compat_base_test_activation_error; }
#define COMPAT_BASE_TEST_CHECK(x) do { ++compat_base_test_checks; if (!(x)) { fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x); exit(1); } } while (0)
static NTSTATUS compat_base_test_hit(unsigned operation)
{
    COMPAT_BASE_TEST_CHECK(GetCurrentThreadId() == compat_base_test_caller);
    compat_base_test_selected = operation; ++compat_base_test_calls;
    return STATUS_SUCCESS;
}
static NTSTATUS compat_base_test_status(DWORD error)
{
    COMPAT_BASE_TEST_CHECK(GetCurrentThreadId() == compat_base_test_caller);
    return error ? STATUS_UNSUCCESSFUL : compat_base_test_transport_failure;
}
static NTSTATUS compat_base_test_check(PBASE_CHECKVDM_MSG p) { COMPAT_BASE_TEST_CHECK(p); return compat_base_test_hit(1); }
static NTSTATUS compat_base_test_get(PBASE_GET_NEXT_VDM_COMMAND_MSG p,ULONGLONG *direct)
{ COMPAT_BASE_TEST_CHECK(p && direct); p->WaitObjectForVDM=compat_base_test_supplied_wait; *direct=compat_base_test_supplied_direct;
  p->VDMState=compat_base_test_get_flags; p->CmdLen=compat_base_test_get_length; compat_base_test_hit(2); return compat_base_test_get_result; }
static BOOL compat_base_test_expected_notify, compat_base_test_expected_wow;static ULONG compat_base_test_expected_task;
static NTSTATUS compat_base_test_exit_vdm(BOOL wow,BOOL notify,ULONG task,ULONG *release)
{ COMPAT_BASE_TEST_CHECK(wow==compat_base_test_expected_wow && notify==compat_base_test_expected_notify && task==compat_base_test_expected_task && release); *release=compat_base_test_release_wait; return compat_base_test_hit(3); }
static NTSTATUS compat_base_test_code(HANDLE parent,ULONG *value)
{ COMPAT_BASE_TEST_CHECK(parent==(HANDLE)17 && value); *value=37; return compat_base_test_hit(4); }
static NTSTATUS compat_base_test_reenter(ULONG value)
{ COMPAT_BASE_TEST_CHECK(value==INCREMENT_REENTER_COUNT); return compat_base_test_hit(5); }
static NTSTATUS compat_base_test_register_wow(ULONG window) { COMPAT_BASE_TEST_CHECK(window==23); return compat_base_test_hit(6); }
static NTSTATUS compat_base_test_first(ULONG *value) { COMPAT_BASE_TEST_CHECK(value); *value=1; return compat_base_test_hit(7); }
int main(void)
{
    const compat_base_transport transport={compat_base_test_status,compat_base_test_check,compat_base_test_get,compat_base_test_exit_vdm,compat_base_test_code,compat_base_test_reenter,compat_base_test_register_wow,compat_base_test_first};
    BASE_API_MSG m={0};
    const compat_base_transport *t;
    unsigned i;
    compat_base_test_caller=GetCurrentThreadId();
    COMPAT_BASE_TEST_CHECK(!NT_SUCCESS(compat_base_client(&t)));
    compat_base_bind_transport(&transport);

    {
        static const ULONG values[]={0,1,0x7fff,0xffff,0x10000,0x80000000u,0xffffffffu};
        int h; unsigned k;
        for(h=-2;h<=1;h++)for(k=0;k<sizeof(values)/sizeof(values[0]);k++){
            compat_base_test_expected_notify=h==-2;
            compat_base_test_expected_wow=compat_base_test_expected_notify || values[k]!=0;
            compat_base_test_expected_task=values[k];
            ZeroMemory(&m,sizeof(m));
            m.u.ExitVDM.ConsoleHandle=(HANDLE)(LONG_PTR)h;
            m.u.ExitVDM.iWowTask=values[k];
            COMPAT_BASE_TEST_CHECK(compat_base_exit(&m.u.ExitVDM)==STATUS_SUCCESS);
            COMPAT_BASE_TEST_CHECK(m.u.ExitVDM.iWowTask==values[k] && !m.u.ExitVDM.WaitObjectForVDM);
        }
        compat_base_test_expected_notify=compat_base_test_expected_wow=0;compat_base_test_expected_task=0;
    }
    for(i=0;i<7;++i) {
        ZeroMemory(&m,sizeof(m)); compat_base_test_selected=compat_base_test_calls=0;
        if(i==3)m.u.GetVDMExitCode.hParent=(HANDLE)17;
        if(i==4)m.u.SetReenterCount.fIncDec=INCREMENT_REENTER_COUNT;
        if(i==5)m.u.RegisterWowExec.hwndWowExec=(HANDLE)23;
        for(int failed=0;failed<2;failed++) {
            compat_base_test_transport_failure=failed?STATUS_PORT_DISCONNECTED:STATUS_SUCCESS;
            NTSTATUS rc=compat_base_client(&t);
            if(NT_SUCCESS(rc))switch(i){
            case 0:rc=t->check(&m.u.CheckVDM);break;
            case 1:rc=compat_base_next(&m.u.GetNextVDMCommand);break;
            case 2:rc=compat_base_exit(&m.u.ExitVDM);break;
            case 3:rc=t->exit_code(m.u.GetVDMExitCode.hParent,&m.u.GetVDMExitCode.ExitCode);break;
            case 4:rc=t->reenter(m.u.SetReenterCount.fIncDec);break;
            case 5:rc=t->register_wow(HandleToUlong(m.u.RegisterWowExec.hwndWowExec));break;
            case 6:rc=t->first(&m.u.IsFirstVDM.FirstVDM);break;
            }
            COMPAT_BASE_TEST_CHECK(rc==compat_base_test_transport_failure && compat_base_test_selected==i+1 && compat_base_test_calls==1);
            if(i==3)COMPAT_BASE_TEST_CHECK(m.u.GetVDMExitCode.ExitCode==37);
            if(i==6)COMPAT_BASE_TEST_CHECK(m.u.IsFirstVDM.FirstVDM==1);
        }
        compat_base_test_transport_failure=STATUS_SUCCESS;
    }
    /* Actual C1 projection plus B duplicate/transfer/rollback ownership. */
    {
        HANDLE first_wait=CreateEventW(NULL,TRUE,FALSE,NULL), duplicate=NULL;
        DWORD flags;
        COMPAT_BASE_TEST_CHECK(first_wait && DuplicateHandle(GetCurrentProcess(),first_wait,GetCurrentProcess(),
            &duplicate,0,FALSE,DUPLICATE_SAME_ACCESS));
        ZeroMemory(&m,sizeof(m)); compat_base_test_supplied_wait=first_wait;
        COMPAT_BASE_TEST_CHECK(compat_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        COMPAT_BASE_TEST_CHECK(m.u.GetNextVDMCommand.WaitObjectForVDM==first_wait);
        ZeroMemory(&m,sizeof(m)); compat_base_test_supplied_wait=duplicate;
        COMPAT_BASE_TEST_CHECK(compat_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        COMPAT_BASE_TEST_CHECK(m.u.GetNextVDMCommand.WaitObjectForVDM==first_wait && !GetHandleInformation(duplicate,&flags));
        compat_base_test_supplied_wait=NULL; compat_base_test_get_length=1; compat_base_test_supplied_direct=71;
        compat_base_set_activation(compat_base_test_activate,NULL);
        ZeroMemory(&m,sizeof(m)); m.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF;
        COMPAT_BASE_TEST_CHECK(compat_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        COMPAT_BASE_TEST_CHECK(!compat_worker_base_observation_direct() && compat_base_test_activations==1);
        m.u.GetNextVDMCommand.VDMState=ASKING_FOR_ENVIRONMENT;
        COMPAT_BASE_TEST_CHECK(compat_base_next(&m.u.GetNextVDMCommand)==STATUS_SUCCESS);
        COMPAT_BASE_TEST_CHECK(!compat_worker_base_observation_direct() && compat_base_test_activations==1);
        ZeroMemory(&m,sizeof(m)); compat_base_test_get_length=0; compat_base_test_get_flags=RETURN_ON_NO_COMMAND; compat_base_test_get_result=STATUS_NO_MEMORY;
        COMPAT_BASE_TEST_CHECK(compat_base_next(&m.u.GetNextVDMCommand)==STATUS_NO_MEMORY);
        COMPAT_BASE_TEST_CHECK(compat_worker_base_observation_direct()==71 && compat_base_test_activations==1);
        ZeroMemory(&m,sizeof(m)); compat_base_test_get_result=STATUS_SUCCESS; compat_base_test_get_flags=0; compat_base_test_get_length=1; compat_base_test_activation_error=ERROR_ACCESS_DENIED;
        COMPAT_BASE_TEST_CHECK(compat_base_next(&m.u.GetNextVDMCommand)==STATUS_UNSUCCESSFUL);
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ACCESS_DENIED && compat_base_test_activations==2);
        ZeroMemory(&m,sizeof(m)); compat_base_test_release_wait=2;
        COMPAT_BASE_TEST_CHECK(!NT_SUCCESS(compat_base_exit(&m.u.ExitVDM)));
        COMPAT_BASE_TEST_CHECK(GetHandleInformation(first_wait,&flags) && !m.u.ExitVDM.WaitObjectForVDM);
        compat_base_test_release_wait=1;
        COMPAT_BASE_TEST_CHECK(compat_base_exit(&m.u.ExitVDM)==STATUS_SUCCESS);
        COMPAT_BASE_TEST_CHECK(m.u.ExitVDM.WaitObjectForVDM==first_wait && CloseHandle(first_wait));
        COMPAT_BASE_TEST_CHECK(!NT_SUCCESS(compat_base_exit(&m.u.ExitVDM)));
    }
    compat_base_bind_transport(NULL);
    COMPAT_BASE_TEST_CHECK(!NT_SUCCESS(compat_base_client(&t)));
    puts("PASS seven same-thread BASE callbacks, typed requests, disconnected transport and unbind; transport mocked");
    printf("PASS %u assertions\n",compat_base_test_checks);
    return 0;
}
