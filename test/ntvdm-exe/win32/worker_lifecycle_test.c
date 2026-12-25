#include "../../support/worker_lifecycle_fixture.h"
#include <string.h>

static DWORD WINAPI ntvdm_exe_test_synchronous_command(void *request)
{
    command_caller = GetCurrentThreadId();
    return compat_command_start_child(request);
}

static BOOL VDMForWOW;
static ULONG CntrlHandlerState;
#define CNTRL_PUSHEXIT 0x80000
static LONG ntvdm_exe_test_completions;
static void ExitVDM(BOOL wow, ULONG task)
{
    CHECK(!wow && !task && (CntrlHandlerState & CNTRL_PUSHEXIT));
    CHECK(!console_requests && InterlockedIncrement(&ntvdm_exe_test_completions) == 1);
}
#include "console-group-exit.inc"

static BOOL ntvdm_exe_test_push_exit_callback(DWORD *closed, DWORD *status)
{
#define host_applClose() (++*closed)
#define ExitProcess(code) (*status=(code))
#include "console-push-control.inc"
#undef ExitProcess
#undef host_applClose
    return TRUE;
}

static void ntvdm_exe_test_check_push_exit_callback(void)
{
    DWORD closed=0, status=STILL_ACTIVE;
    LONG before=ntvdm_exe_test_completions;
    CHECK(!ntvdm_exe_test_push_exit_callback(&closed,&status));
    CHECK(closed==1 && status==0 && ntvdm_exe_test_completions==before);
}

static DWORD WINAPI ntvdm_exe_test_request_console_group_exit(void *context)
{
    (void)context;
    cmdPushExitInConsoleBuffer();
    return ERROR_INVALID_FUNCTION;
}

static DWORD WINAPI ntvdm_exe_test_natural_wow_exit(void *context)
{
    (void)context;
    return NtvdmAuthorizeExit(131);
}

static DWORD WINAPI ntvdm_exe_test_natural_exit(void *context)
{
    (void)context;
    cleanup_thread=GetCurrentThreadId();
    ntvdm_worker_lifecycle_authorize_exit();
    ntvdm_worker_lifecycle_authorize_exit(); /* Original terminate -> host close. */
    return ntvdm_exe_worker_lifecycle_exit_result(131);
}
int main(int argc,char **argv)
{
    if(argc==2 && !strcmp(argv[1],"--input-terminal")) {
        SetLastError(ERROR_PIPE_NOT_CONNECTED);
        CHECK(!ntvdm_worker_lifecycle_input_terminal());
        CHECK(GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,TRUE));
        SetLastError(ERROR_PIPE_NOT_CONNECTED);
        CHECK(!ntvdm_worker_lifecycle_input_terminal());
        CHECK(GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        CHECK(SetEvent(broker_lifetime));
        SetLastError(ERROR_PIPE_NOT_CONNECTED);
        CHECK(ntvdm_worker_lifecycle_input_terminal());
        CHECK(GetLastError()==ERROR_PIPE_NOT_CONNECTED);
        ntvdm_exe_worker_lifecycle_end();
        CHECK(!ntvdm_worker_lifecycle_input_terminal());
        puts("PASS input failure remains ordinary until authenticated service death");
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--console-exit-request")) {
        HANDLE thread;
        DWORD result;
        CHECK(mvdm_softpc_request_console_exit()==ERROR_INVALID_STATE);
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,TRUE));
        CHECK(mvdm_softpc_request_console_exit()==ERROR_INVALID_STATE);
        console_intent=CreateEventW(NULL,TRUE,FALSE,NULL);
        console_reply=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(console_intent && console_reply && !ntvdm_exe_worker_lifecycle_activate());
        VDMForWOW=TRUE;
        cmdPushExitInConsoleBuffer();
        CHECK(!CntrlHandlerState && !ntvdm_exe_test_completions && !console_requests);
        VDMForWOW=FALSE;
        CntrlHandlerState=CNTRL_PUSHEXIT;
        ntvdm_exe_test_check_push_exit_callback(); /* Console close before DOS completion. */
        CntrlHandlerState=0;
        thread=CreateThread(NULL,0,ntvdm_exe_test_request_console_group_exit,NULL,0,NULL);
        CHECK(thread && WaitForSingleObject(console_intent,5000)==WAIT_OBJECT_0);
        CHECK(ntvdm_exe_test_completions==1 && WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        CHECK(!ntvdm_worker_lifecycle_input_terminal() && !vm_frontend_closes);
        CHECK(SetEvent(console_reply) && WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&result) && result==ERROR_NOT_READY);
        ntvdm_exe_test_check_push_exit_callback(); /* DOS completion already ran. */
        CHECK(mvdm_softpc_request_console_exit()==ERROR_NOT_READY && console_requests==1);
        CloseHandle(thread);
        ntvdm_exe_worker_lifecycle_end();
        CHECK(mvdm_softpc_request_console_exit()==ERROR_INVALID_STATE);
        CloseHandle(console_intent);
        CloseHandle(console_reply);
        puts("PASS Console-group request is synchronous, preserves the broker result and never grants local cleanup");
        return 0;
    }
    fault_reported=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(fault_reported);
    if (argc == 2 && !strcmp(argv[1], "--command-start-control")) {
        compat_command_child_request first = {0}, second = {0};
        first.host = second.host = &owner.host_context;
        first.flags = CREATE_SUSPENDED;
        HANDLE first_thread;
        DWORD result;
        command_entered = CreateEventW(NULL, FALSE, FALSE, NULL);
        command_release = CreateEventW(NULL, FALSE, FALSE, NULL);
        CHECK(command_entered && command_release);
        CHECK(compat_command_start_child(&first) == ERROR_INVALID_STATE);
        lifecycle_wow = TRUE;
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner, FALSE));
        first_thread = CreateThread(NULL, 0, ntvdm_exe_test_synchronous_command, &first, 0, NULL);
        CHECK(first_thread && WaitForSingleObject(command_entered, 5000) == WAIT_OBJECT_0);
        command_caller = GetCurrentThreadId();
        CHECK(!compat_command_start_child(&second));
        CHECK(second.created && !second.error);
        CHECK(WaitForSingleObject(first_thread, 0) == WAIT_TIMEOUT);
        CHECK(SetEvent(command_release));
        CHECK(WaitForSingleObject(first_thread, 5000) == WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(first_thread, &result) && !result);
        CHECK(first.created && !first.error);
        ntvdm_exe_worker_lifecycle_end();
        CHECK(compat_command_start_child(&second) == ERROR_INVALID_STATE);
        CloseHandle(first_thread);
        CloseHandle(command_release);
        CloseHandle(command_entered);
        CloseHandle(fault_reported);
        puts("PASS synchronous COMMAND callbacks stay on each caller thread; concurrent caller is not serialized; unbind rejects");
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--wow-start-control")) {
        CHECK(NtvdmReportWowStartup(0x4321,0,FALSE)==ERROR_INVALID_STATE);
        lifecycle_wow=TRUE;
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,FALSE));
        startup_caller=GetCurrentThreadId();
        CHECK(NtvdmReportWowStartup(0x4321,0,FALSE)==ERROR_RETRY && !binds);
        CHECK(!NtvdmReportWowStartup(0x4321,0,FALSE) && !binds);
        CHECK(!NtvdmReportWowStartup(0x4321,0x1234,TRUE) && binds==1);
        CHECK(NtvdmReportWowStartup(0x4321,0x1235,TRUE)==ERROR_NOT_FOUND && binds==1 && starts==2);
        ntvdm_exe_worker_lifecycle_end();
        CHECK(NtvdmReportWowStartup(0x4321,0x1234,TRUE)==ERROR_INVALID_STATE);
        puts("PASS same-thread WOW callbacks carry start/retry and explicit ticket bind");
        return 0;
    }
    if(argc==2 && (!strcmp(argv[1],"--natural-wow") || !strcmp(argv[1],"--natural-wow-loss"))) {
        BOOL lost=!strcmp(argv[1],"--natural-wow-loss");
        HANDLE thread;
        DWORD result;
        lifecycle_wow=TRUE;
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,FALSE));
        thread=CreateThread(NULL,0,ntvdm_exe_test_natural_wow_exit,NULL,0,NULL);
        CHECK(thread && WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
        CHECK(WaitForSingleObject(thread,0)==WAIT_TIMEOUT && !vm_frontend_closes);
        CHECK(SetEvent(lost ? broker_lifetime : broker_shutdown));
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&result) && result==(lost ? ERROR_INVALID_HANDLE : 131));
        CHECK(fault_reports==1 && !vm_frontend_closes);
        CHECK(!lost || VdmExitCode==ERROR_INVALID_HANDLE);
        CloseHandle(thread);ntvdm_exe_worker_lifecycle_end();
        puts("PASS whole-WOW authorization preserves exit status and uses no character frontend");
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--natural-console-ready")) {
        HANDLE thread;
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,TRUE));
        compat_worker_exit_rundown=&rundown;
        CHECK(!ntvdm_exe_worker_lifecycle_activate());
        thread=CreateThread(NULL,0,ntvdm_exe_test_natural_exit,NULL,0,NULL);
        CHECK(thread && WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
        CHECK(!vm_frontend_closes && WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        CHECK(SetEvent(broker_console_close));
        CHECK(WaitForSingleObject(thread,10000)==WAIT_TIMEOUT);
        CHECK(!"Console control did not run original cleanup");
    }
    if(argc==2 && (!strcmp(argv[1],"--natural-exit") || !strcmp(argv[1],"--natural-loss") || !strcmp(argv[1],"--natural-console"))) {
        HANDLE thread;DWORD result;
        BOOL loss=!strcmp(argv[1],"--natural-loss");
        BOOL text=!strcmp(argv[1],"--natural-console");
        lifecycle_wow=!text;
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,text));
        if(text)compat_worker_exit_rundown=&rundown;
        thread=CreateThread(NULL,0,ntvdm_exe_test_natural_exit,NULL,0,NULL);CHECK(thread);
        CHECK(WaitForSingleObject(fault_reported,5000)==WAIT_OBJECT_0);
        CHECK(fault_reports==1 && WaitForSingleObject(thread,0)==WAIT_TIMEOUT);
        CHECK(vm_frontend_closes==0);
        CHECK(!ntvdm_worker_lifecycle_input_terminal()); /* Request is not permission. */
        CHECK(SetEvent(loss ? broker_lifetime : text ? broker_console_close : broker_shutdown));
        CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeThread(thread,&result) && result==(loss ? ERROR_INVALID_HANDLE : 131) && fault_reports==1);
        CHECK(!loss || VdmExitCode==ERROR_INVALID_HANDLE);
        CHECK(vm_frontend_closes==(text ? 3 : 0));
        CHECK(ntvdm_worker_lifecycle_input_terminal());
        CloseHandle(thread);ntvdm_exe_worker_lifecycle_end();
        puts("PASS natural pre-cleanup permission waits for instruction/loss; same-thread recursion reports once");
        return 0;
    }
    if(argc==2 && (!strcmp(argv[1],"--lifecycle-console") || !strcmp(argv[1],"--lifecycle-wow") || !strcmp(argv[1],"--lifecycle-loss") || !strcmp(argv[1],"--lifecycle-pending"))) {
        BOOL pending=!strcmp(argv[1],"--lifecycle-pending");
        BOOL text=pending || !strcmp(argv[1],"--lifecycle-console");
        lifecycle_wow=!text;
        CHECK(!ntvdm_exe_worker_lifecycle_begin(&owner,text));
        if(text)compat_worker_exit_rundown=&rundown;
        CHECK(!owner.console_client && !owner.host_context.console_endpoint);
        CHECK(text || !broker_console_close);
        CHECK(!loss_callback); /* No original cleanup receiver before ready. */
        if(pending)CHECK(SetEvent(broker_console_close));
        puts("PASS independent lifecycle reception without character resources");fflush(stdout);
        CHECK(!ntvdm_exe_worker_lifecycle_activate());
        if(!strcmp(argv[1],"--lifecycle-loss")) {
            expect_loss=TRUE;CHECK(loss_callback);loss_callback(loss_context);
            CHECK(!"loss callback returned without cleanup");
        }
        CHECK(SetEvent(text ? broker_console_close : broker_shutdown));
        Sleep(10000);CHECK(!"lifecycle callback did not exit");
    }
    return 2;
}
