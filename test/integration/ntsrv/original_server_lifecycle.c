/* The actual service and client use D's copied payload and scoped receipts.
 * Supply the in-process transport only. Never treat receipt IDs as handles. */
#include "../../../src/compat/xp-abi/server.h"
#include "compat/base/base_client_interface.h"
#include "compat/base/base_transport_interface.h"
#include "../../../src/compat/base/base_config_interface.h"
#include <base_server.h>
#include <base_dispatch.h>
#include "common/base-srv/base_command_interface.h"
#include "compat/server/base_resource_scope_interface.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>

static CSR_PROCESS compat_base_test_caller;
static CSR_THREAD compat_base_test_thread;
static compat_base_process_registry compat_base_test_process_registry;
static HANDLE compat_base_test_denied_wait;
static DWORD compat_base_test_wait_for_worker(HANDLE handle,DWORD timeout)
{
    if(compat_base_test_denied_wait && handle!=compat_base_test_denied_wait && CompareObjectHandles(handle,compat_base_test_denied_wait)){
        SetLastError(ERROR_ACCESS_DENIED);
        return WAIT_FAILED;
    }
    return WaitForSingleObject(handle,timeout);
}
#define WaitForSingleObject compat_base_test_wait_for_worker
#include "compat/base/launch_worker.c"
#undef WaitForSingleObject
static compat_server_base_resource_scope compat_base_test_parent_scope, compat_base_test_worker_scope;
static compat_base_broker_vdm_receipts compat_base_test_streams, compat_base_test_incoming;
static CRITICAL_SECTION compat_base_test_stream_lock;
static DWORD compat_base_test_next_wait;
static HANDLE compat_base_test_local_console=(HANDLE)1;
extern PCONSOLERECORD DOSHead;

static ULONG compat_base_test_launch_calls;
static HANDLE compat_base_test_enqueue_gate, compat_base_test_queued_parent;
static ULONG compat_base_test_retry_calls, compat_base_test_retry_exit;
static ULONG compat_base_test_enqueue_status;
static ULONG compat_base_test_exit_calls;
static NTSTATUS compat_base_test_fixture_request(PBASE_API_MSG message,PCSR_API_ROUTINE operation)
{
    NTSTATUS result;
    STARTUPINFOA decoded;
    BASE_CHECKVDM_MSG savedCheck={0};
    BASE_GET_NEXT_VDM_COMMAND_MSG savedGet={0};
    VDM_CHECK check;
    VDM_GET getRequest;
    VDM_GET_RESULT getCommand={0};
    if (compat_base_test_denied_wait && operation==BaseSrvGetNextVDMCommand) {
        ((PBASE_API_MSG)message)->u.GetNextVDMCommand.WaitObjectForVDM=compat_base_test_denied_wait;
        return STATUS_SUCCESS;
    }
    if(operation==BaseSrvGetNextVDMCommand)message->u.GetNextVDMCommand.ConsoleHandle=compat_base_test_local_console;
    if(operation==BaseSrvRegisterWowExec)message->u.RegisterWowExec.ConsoleHandle=compat_base_test_local_console;
    if(operation==BaseSrvSetReenterCount)message->u.SetReenterCount.ConsoleHandle=compat_base_test_local_console;
    if (operation==BaseSrvCheckVDM) ++compat_base_test_launch_calls;
    if (operation==BaseSrvExitVDM) ++compat_base_test_exit_calls;
    if (compat_base_test_enqueue_gate && operation==BaseSrvGetNextVDMCommand) {
        PBASE_GET_NEXT_VDM_COMMAND_MSG packet = &((PBASE_API_MSG)message)->u.GetNextVDMCommand;
        ++compat_base_test_retry_calls;
        if (compat_base_test_retry_calls == 2) compat_base_test_retry_exit = packet->ExitCode;
    }
    if (operation==BaseSrvCheckVDM) {
        savedCheck=message->u.CheckVDM;
        common_base_srv_encode_check_command(&message->u.CheckVDM,&check);
        if (!common_base_srv_decode_check_command(&check,message,&decoded))return STATUS_INVALID_PARAMETER;
    }
    if (operation==BaseSrvGetNextVDMCommand) {
        savedGet=message->u.GetNextVDMCommand;
        if (!common_base_srv_encode_get_command(message,&getRequest))return STATUS_INVALID_PARAMETER;
        if (common_base_srv_prepare_get_command(&getRequest,message,&decoded,&getCommand))return STATUS_NO_MEMORY;
    }
    compat_server_base_resource_scope *previous=compat_server_base_bind_resources(
        operation==BaseSrvGetNextVDMCommand?&compat_base_test_worker_scope:&compat_base_test_parent_scope);
    result = ntsrv_exe_base_dispatch_operation(message,operation);
    compat_server_base_bind_resources(previous);
    if (operation==BaseSrvGetNextVDMCommand) {
        PBASE_GET_NEXT_VDM_COMMAND_MSG response=&((PBASE_API_MSG)message)->u.GetNextVDMCommand;
        uint64_t direct;
        common_base_srv_finish_get_command(message,&getCommand);
        savedGet.WaitObjectForVDM=response->WaitObjectForVDM;
        *response=savedGet;
        if (!common_base_srv_apply_get_command(&getCommand,message,&direct))result=STATUS_INVALID_PARAMETER;
        common_base_srv_release_get_command(&getCommand);
    }
    if (operation==BaseSrvCheckVDM) {
        VDM_CHECK_RESULT reply;
        BASE_API_MSG original=*message;
        original.u.CheckVDM.StartupInfo=savedCheck.StartupInfo;
        common_base_srv_check_result(&original,&reply);
        *message=original;
        if (NT_SUCCESS((NTSTATUS)original.ReturnValue)) {
            message->u.CheckVDM.iTask=0xdeadbeef;
            message->u.CheckVDM.VDMState=0xffff;
        }
        if (!common_base_srv_apply_check_reply(&reply,&message->u.CheckVDM) ||
            reply.status!=original.ReturnValue || memcmp(message,&original,sizeof(original)))
            result=STATUS_INVALID_PARAMETER;
    }
    if (compat_base_test_enqueue_gate && operation==BaseSrvGetNextVDMCommand &&
        ((PBASE_API_MSG)message)->u.GetNextVDMCommand.WaitObjectForVDM) SetEvent(compat_base_test_enqueue_gate);
    if(operation==BaseSrvGetNextVDMCommand && NT_SUCCESS(result) && message->u.GetNextVDMCommand.WaitObjectForVDM){
        HANDLE *token=&message->u.GetNextVDMCommand.WaitObjectForVDM;
        if(compat_base_broker_vdm_receipt_resolve(&compat_base_test_streams,1,HandleToULong(*token),COMPAT_BASE_BROKER_VDM_WORKER_WAIT,token))
            return STATUS_INVALID_HANDLE;
    }
    return result;
}
#define COMPAT_BASE_TEST_FIXTURE(name,type,member,op) \
LONG name(type *p) \
{ \
    BASE_API_MSG m={0};m.u.member=*p; \
    LONG status=compat_base_test_fixture_request(&m,op); \
    *p=m.u.member;return status; \
}
COMPAT_BASE_TEST_FIXTURE(fixture_check,BASE_CHECKVDM_MSG,CheckVDM,BaseSrvCheckVDM)
COMPAT_BASE_TEST_FIXTURE(compat_base_next,BASE_GET_NEXT_VDM_COMMAND_MSG,GetNextVDMCommand,BaseSrvGetNextVDMCommand)
COMPAT_BASE_TEST_FIXTURE(compat_base_exit,BASE_EXIT_VDM_MSG,ExitVDM,BaseSrvExitVDM)
#undef COMPAT_BASE_TEST_FIXTURE
static LONG compat_base_test_fixture_reenter(ULONG flags)
{
    BASE_API_MSG m={0};m.u.SetReenterCount.fIncDec=flags;
    return compat_base_test_fixture_request(&m,BaseSrvSetReenterCount);
}
static LONG compat_base_test_fixture_register(ULONG window)
{
    BASE_API_MSG m={0};m.u.RegisterWowExec.hwndWowExec=ULongToHandle(window);
    return compat_base_test_fixture_request(&m,BaseSrvRegisterWowExec);
}
static LONG compat_base_test_fixture_first(ULONG *first)
{
    BASE_API_MSG m={0};
    LONG rc=compat_base_test_fixture_request(&m,BaseSrvIsFirstVDM);
    *first=m.u.IsFirstVDM.FirstVDM;return rc;
}
LONG compat_base_client(const compat_base_transport **t)
{
    static const compat_base_transport transport={.check=fixture_check,.first=compat_base_test_fixture_first,
        .register_wow=compat_base_test_fixture_register,.reenter=compat_base_test_fixture_reenter};
    *t=&transport;return STATUS_SUCCESS;
}
static DWORD WINAPI compat_base_test_enqueue_after_wait(LPVOID unused)
{
    BASE_API_MSG message = {0};
    STARTUPINFOA startup = {sizeof(startup)};
    char command[] = "NEXT.COM\r\n";
    (void)unused;
    CSR_THREAD localThread = compat_base_test_thread;
    if (compat_server_base_server_request_thread()!=NULL) return 3;
    if (WaitForSingleObject(compat_base_test_enqueue_gate,5000) != WAIT_OBJECT_0) return 2;
    if(compat_server_base_bind_resources(&compat_base_test_parent_scope))return 8;
    localThread.ClientId.UniqueThread=(HANDLE)GetCurrentThreadId();
    if (compat_server_base_bind_server_request_thread(&localThread)!=NULL) return 4;
    if (compat_base_bind_process_registry(&compat_base_test_process_registry)!=NULL) return 6;
    message.u.CheckVDM.ConsoleHandle = (HANDLE)1;
    message.u.CheckVDM.BinaryType = BINARY_TYPE_DOS;
    message.u.CheckVDM.CmdLine = command;
    message.u.CheckVDM.CmdLen = sizeof(command);
    message.u.CheckVDM.StartupInfo = &startup;
    compat_base_test_enqueue_status = ntsrv_exe_base_dispatch_operation((PCSR_API_MSG)&message,BaseSrvCheckVDM);
    compat_base_test_queued_parent = message.u.CheckVDM.WaitObjectForParent;
    if (compat_base_bind_process_registry(NULL)!=&compat_base_test_process_registry) return 7;
    if (compat_server_base_server_request_thread()!=&localThread ||
        compat_server_base_bind_server_request_thread(NULL)!=&localThread ||
        compat_server_base_server_request_thread()!=NULL) return 5;
    return 0;
}

#define COMPAT_BASE_TEST_CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d error %lu: %s\n",__LINE__,GetLastError(),#x); return 1; } } while(0)

static int compat_base_test_registry_setup(void)
{
    COMPAT_BASE_TEST_CHECK(compat_base_initialize_process_registry(&compat_base_test_process_registry));
    COMPAT_BASE_TEST_CHECK(compat_base_bind_process_registry(&compat_base_test_process_registry)==NULL);
    COMPAT_BASE_TEST_CHECK(compat_base_register_process(&compat_base_test_process_registry,&compat_base_test_caller,GetCurrentProcess()));
    COMPAT_BASE_TEST_CHECK(compat_base_test_caller.SequenceNumber==1);
    {
        HANDLE retained=NULL;
        COMPAT_BASE_TEST_CHECK(!compat_base_retain_registered_process(&compat_base_test_process_registry,GetCurrentProcessId(),2,&retained));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ACCESS_DENIED && retained==NULL);
        COMPAT_BASE_TEST_CHECK(compat_base_retain_registered_process(&compat_base_test_process_registry,GetCurrentProcessId(),1,&retained));
        COMPAT_BASE_TEST_CHECK(GetProcessId(retained)==GetCurrentProcessId());
        COMPAT_BASE_TEST_CHECK(CloseHandle(retained));
    }
    {
        CSR_PROCESS duplicate={0};
        COMPAT_BASE_TEST_CHECK(!compat_base_register_process(&compat_base_test_process_registry,&duplicate,GetCurrentProcess()));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ALREADY_EXISTS);
        COMPAT_BASE_TEST_CHECK(!compat_base_destroy_process_registry(&compat_base_test_process_registry));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_BUSY);

    }
    COMPAT_BASE_TEST_CHECK(compat_server_process(NULL)==NULL && compat_server_process(compat_base_test_caller.ClientId.UniqueProcess)==&compat_base_test_caller);
    return 0;
}

static int compat_base_test_registry_finish(void)
{
    COMPAT_BASE_TEST_CHECK(compat_base_remove_process(&compat_base_test_process_registry,&compat_base_test_caller));
    COMPAT_BASE_TEST_CHECK(!compat_base_remove_process(&compat_base_test_process_registry,&compat_base_test_caller) && GetLastError()==ERROR_NOT_FOUND);
    COMPAT_BASE_TEST_CHECK(!compat_base_register_process(&compat_base_test_process_registry,&compat_base_test_caller,NULL));
    COMPAT_BASE_TEST_CHECK(compat_base_register_process(&compat_base_test_process_registry,&compat_base_test_caller,GetCurrentProcess()));
    COMPAT_BASE_TEST_CHECK(compat_base_test_caller.SequenceNumber==2);
    {
        HANDLE retained=NULL,stale=NULL;
        COMPAT_BASE_TEST_CHECK(!compat_base_retain_registered_process(&compat_base_test_process_registry,GetCurrentProcessId(),1,&stale));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ACCESS_DENIED && stale==NULL);
        COMPAT_BASE_TEST_CHECK(compat_base_retain_registered_process(&compat_base_test_process_registry,GetCurrentProcessId(),2,&retained));
        COMPAT_BASE_TEST_CHECK(compat_base_remove_process(&compat_base_test_process_registry,&compat_base_test_caller));
        COMPAT_BASE_TEST_CHECK(WaitForSingleObject(retained,0)==WAIT_TIMEOUT);
        COMPAT_BASE_TEST_CHECK(!compat_base_retain_registered_process(&compat_base_test_process_registry,GetCurrentProcessId(),2,&stale));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_NOT_FOUND && stale==NULL);
        COMPAT_BASE_TEST_CHECK(CloseHandle(retained));
        COMPAT_BASE_TEST_CHECK(compat_base_register_process(&compat_base_test_process_registry,&compat_base_test_caller,GetCurrentProcess()));
    }
    COMPAT_BASE_TEST_CHECK(compat_base_remove_process(&compat_base_test_process_registry,&compat_base_test_caller));

    {
        WCHAR image[MAX_PATH], command[MAX_PATH+32];
        STARTUPINFOW startupInfo={sizeof(startupInfo)};
        PROCESS_INFORMATION child={0};
        CSR_PROCESS childRecord={0};
        HANDLE retained=NULL;
        BOOL registered;
        DWORD size=GetModuleFileNameW(NULL,image,MAX_PATH), code;
        COMPAT_BASE_TEST_CHECK(size>0 && size<MAX_PATH);
        COMPAT_BASE_TEST_CHECK(_snwprintf(command,MAX_PATH+32,L"\"%ls\" --registry-child",image)>0);
        COMPAT_BASE_TEST_CHECK(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startupInfo,&child));
        registered=compat_base_register_process(&compat_base_test_process_registry,&childRecord,child.hProcess);
        COMPAT_BASE_TEST_CHECK(ResumeThread(child.hThread)!=MAXDWORD);
        COMPAT_BASE_TEST_CHECK(CloseHandle(child.hThread));
        COMPAT_BASE_TEST_CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        COMPAT_BASE_TEST_CHECK(GetExitCodeProcess(child.hProcess,&code) && code==0);
        COMPAT_BASE_TEST_CHECK(CloseHandle(child.hProcess));
        COMPAT_BASE_TEST_CHECK(registered);
        COMPAT_BASE_TEST_CHECK(!compat_base_retain_registered_process(&compat_base_test_process_registry,child.dwProcessId,childRecord.SequenceNumber,&retained));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_PROCESS_ABORTED && !retained);
        COMPAT_BASE_TEST_CHECK(compat_base_remove_process(&compat_base_test_process_registry,&childRecord));
    }
    compat_base_test_process_registry.next=MAXDWORD;
    COMPAT_BASE_TEST_CHECK(!compat_base_register_process(&compat_base_test_process_registry,&compat_base_test_caller,GetCurrentProcess()));
    COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ARITHMETIC_OVERFLOW);
    COMPAT_BASE_TEST_CHECK(compat_base_process_registry_is_empty(&compat_base_test_process_registry));
    COMPAT_BASE_TEST_CHECK(compat_base_bind_process_registry(NULL)==&compat_base_test_process_registry);
    COMPAT_BASE_TEST_CHECK(compat_base_destroy_process_registry(&compat_base_test_process_registry));
    return 0;
}
static int compat_base_test_check_envelope(void)
{
    BASE_API_MSG input={0},target={0},saved;
    STARTUPINFOA startup={0};
    VDM_CHECK check;
    VDM_CHECK_RESULT reply={STATUS_INVALID_PARAMETER,1,0};
    STARTUPINFOA untouched;
    input.u.CheckVDM.CmdLine="X.COM"; input.u.CheckVDM.CmdLen=6;
    input.u.CheckVDM.iTask=0xccccccccu; input.u.CheckVDM.VDMState=0xcccc;
    common_base_srv_encode_check_command(&input.u.CheckVDM,&check);
    COMPAT_BASE_TEST_CHECK(common_base_srv_decode_check_command(&check,&target,&startup));
    COMPAT_BASE_TEST_CHECK(!target.u.CheckVDM.iTask && !target.u.CheckVDM.VDMState);
    saved=target;
    memset(&startup,0xa5,sizeof(startup));untouched=startup;
    check.startup.present=2;
    COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&check,&target,&startup));
    COMPAT_BASE_TEST_CHECK(!memcmp(&startup,&untouched,sizeof(startup)) && !memcmp(&saved,&target,sizeof(target)));
    check.startup.present=0;check.console_mode=3;
    COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&check,&target,&startup));
    COMPAT_BASE_TEST_CHECK(!common_base_srv_apply_check_reply(&reply,&target.u.CheckVDM));
    COMPAT_BASE_TEST_CHECK(!memcmp(&saved,&target,sizeof(target)));
    puts("PASS: Check excludes output-only fields and rejects malformed request and reply");
    return 0;
}

static int compat_base_test_get_request_envelope(void)
{
    BASE_API_MSG input={0},decodedInput={0},untouched={0};
    VDM_GET packet;
    VDM_GET_RESULT state={0};
    STARTUPINFOA startup;
    COMPAT_BASE_TEST_CHECK(!common_base_srv_encode_get_command(&input,&packet));
    /* Only presence is input: encoding must not dereference this output
     * capture or read output-only scalar fields from the original call. */
    input.u.GetNextVDMCommand.StartupInfo=(LPSTARTUPINFOA)1;
    input.u.GetNextVDMCommand.iTask=0xccccccccu;
    input.u.GetNextVDMCommand.CodePage=0xccccccccu;
    input.u.GetNextVDMCommand.CurrentDrive=0xccccu;
    input.u.GetNextVDMCommand.dwCreationFlags=0xccccccccu;
    input.u.GetNextVDMCommand.fComingFromBat=0xcc;
    input.u.GetNextVDMCommand.VDMState=ASKING_FOR_FIRST_COMMAND;
    input.u.GetNextVDMCommand.ExitCode=37;
    COMPAT_BASE_TEST_CHECK(common_base_srv_encode_get_command(&input,&packet));
    COMPAT_BASE_TEST_CHECK(!packet.task && packet.state==ASKING_FOR_FIRST_COMMAND && packet.exit_code==37);
    packet.task=1;
    COMPAT_BASE_TEST_CHECK(common_base_srv_prepare_get_command(&packet,&decodedInput,&startup,&state)==ERROR_INVALID_PARAMETER);
    COMPAT_BASE_TEST_CHECK(!memcmp(&decodedInput,&untouched,sizeof(untouched)));
    packet.task=0;
    for (unsigned i=0;i<4;i++) {
        packet.capacity[i]=65536;
        COMPAT_BASE_TEST_CHECK(common_base_srv_prepare_get_command(&packet,&decodedInput,&startup,&state)==ERROR_INVALID_PARAMETER);
        COMPAT_BASE_TEST_CHECK(!memcmp(&decodedInput,&untouched,sizeof(untouched)));
        packet.capacity[i]=0;
    }
    COMPAT_BASE_TEST_CHECK(!common_base_srv_prepare_get_command(&packet,&decodedInput,&startup,&state));
    COMPAT_BASE_TEST_CHECK(decodedInput.u.GetNextVDMCommand.StartupInfo==&startup);
    COMPAT_BASE_TEST_CHECK(startup.cb==sizeof(startup) && !startup.dwFlags && !startup.lpReserved);
    common_base_srv_release_get_command(&state);
    puts("PASS: GetNext excludes output-only fields and validates task and capacities");
    return 0;
}

static int compat_base_test_get_reply_capacity(void)
{
    BASE_API_MSG input={0},decoded={0},saved={0};
    VDM_GET wire;
    VDM_GET_RESULT state={0};
    STARTUPINFOA startup;
    BASE_GET_NEXT_VDM_COMMAND_MSG *packet=&input.u.GetNextVDMCommand;
    BASE_GET_NEXT_VDM_COMMAND_MSG *result=&decoded.u.GetNextVDMCommand;
    packet->StartupInfo=(LPSTARTUPINFOA)1;
    packet->Env=(PCHAR)1;
    packet->CmdLine=(PCHAR)1; packet->CmdLen=4;
    for (unsigned i=0;i<2;++i) {
        packet->EnvLen=UINT32_MAX-i;
        COMPAT_BASE_TEST_CHECK(common_base_srv_encode_get_command(&input,&wire));
        COMPAT_BASE_TEST_CHECK(common_base_srv_prepare_get_command(&wire,&decoded,&startup,&state)==ERROR_ARITHMETIC_OVERFLOW);
        COMPAT_BASE_TEST_CHECK(!memcmp(&decoded,&saved,sizeof(saved)) && !state.fields[0].data);
    }
    packet->EnvLen=0;
    COMPAT_BASE_TEST_CHECK(common_base_srv_encode_get_command(&input,&wire));
    COMPAT_BASE_TEST_CHECK(!common_base_srv_prepare_get_command(&wire,&decoded,&startup,&state));
    COMPAT_BASE_TEST_CHECK(result->CmdLine==(PCHAR)state.fields[0].data);
    COMPAT_BASE_TEST_CHECK(result->CmdLen==4 && !memcmp(result->CmdLine,"\0\0\0\0",4));
    COMPAT_BASE_TEST_CHECK(result->Env && !result->EnvLen);
    result->CmdLine[0]='A';result->CmdLen=100;
    common_base_srv_finish_get_command(&decoded,&state);
    COMPAT_BASE_TEST_CHECK(state.required[0]==100 && state.fields[0].size==4 && state.fields[0].data[0]=='A');
    common_base_srv_release_get_command(&state);common_base_srv_release_get_command(&state);
    COMPAT_BASE_TEST_CHECK(!state.fields[0].data && !state.fields[4].data);
    puts("PASS: GetNext capacity overflow refused before mutation, storage zeroed, reply preallocated and release repeat-safe");
    return 0;
}

/* Handle checking may raise instead of returning ERROR_INVALID_HANDLE. */
static BOOL compat_base_test_closed_handle(HANDLE handle)
{
    DWORD flags;
    __try {
        return !GetHandleInformation(handle,&flags) && GetLastError()==ERROR_INVALID_HANDLE;
    } __except(GetExceptionCode()==STATUS_INVALID_HANDLE ?
               EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return TRUE;
    }
}


static int compat_base_test_redirect_streams(void)
{
    HANDLE pipe_read,pipe_write,copy;
    VDMINFO v={0};
    uint32_t input,output;
    COMPAT_BASE_TEST_CHECK(CreatePipe(&pipe_read,&pipe_write,NULL,0));
    COMPAT_BASE_TEST_CHECK(!compat_base_broker_vdm_receipt_accept(&compat_base_test_streams,COMPAT_BASE_BROKER_VDM_STDIN,pipe_read,&input));
    COMPAT_BASE_TEST_CHECK(!compat_base_broker_vdm_receipt_accept(&compat_base_test_streams,COMPAT_BASE_BROKER_VDM_STDOUT,pipe_write,&output));
    v.StdIn=ULongToHandle(input);v.StdOut=ULongToHandle(output+1);
    COMPAT_BASE_TEST_CHECK(compat_server_redirect(&v,FALSE)==STATUS_INVALID_HANDLE);
    COMPAT_BASE_TEST_CHECK(v.StdIn==ULongToHandle(input) && IsListEmpty(&compat_base_test_incoming.list));
    v.StdOut=v.StdErr=ULongToHandle(output);
    COMPAT_BASE_TEST_CHECK(compat_server_redirect(&v,TRUE)==0 && v.StdOut==v.StdErr && v.StdIn!=v.StdOut);
    COMPAT_BASE_TEST_CHECK(!compat_base_broker_vdm_receipt_resolve(&compat_base_test_incoming,2,HandleToULong(v.StdIn),COMPAT_BASE_BROKER_VDM_STDIN,&copy));
    DWORD bytes,flags;char ch;
    COMPAT_BASE_TEST_CHECK(GetHandleInformation(copy,&flags) && (flags&HANDLE_FLAG_INHERIT));
    COMPAT_BASE_TEST_CHECK(WriteFile(pipe_write,"x",1,&bytes,NULL) && bytes==1);
    COMPAT_BASE_TEST_CHECK(ReadFile(copy,&ch,1,&bytes,NULL) && bytes==1 && ch=='x');
    compat_base_broker_vdm_receipts_drain(&compat_base_test_incoming);
    COMPAT_BASE_TEST_CHECK(compat_base_test_closed_handle(copy));
    COMPAT_BASE_TEST_CHECK(CloseHandle(pipe_read) && CloseHandle(pipe_write));
    return 0;
}

static HANDLE compat_base_test_wait_handle(HANDLE token,DWORD role)
{
    HANDLE h=NULL;
    return compat_base_broker_vdm_receipt_resolve(&compat_base_test_streams,1,HandleToULong(token),role,&h)?NULL:h;
}

static int compat_base_test_lifecycle(ULONG kind,PCWSTR app,PCWSTR line,PCWSTR directory,PCSTR image,BOOL explicit_exit)
{
    BOOL wow=kind==BINARY_TYPE_WIN16;
    CHAR raw[]="PATH=X\0";
    ANSI_STRING env={sizeof(raw),sizeof(raw),raw};
    STARTUPINFOW launch={sizeof(launch)};
    BASE_API_MSG m={0};
    ULONG task;
    compat_base_interactive_scope interactive,wrong;
    COMPAT_BASE_TEST_CHECK(compat_base_process_logon(GetCurrentProcess(),&interactive.luid));
    wrong=interactive;++wrong.luid.LowPart;
    if(wow){
        COMPAT_BASE_TEST_CHECK(!BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,compat_base_test_local_console!=NULL,&launch));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ACCESS_DENIED);
        COMPAT_BASE_TEST_CHECK(!compat_base_bind_interactive_scope(&wrong));
        COMPAT_BASE_TEST_CHECK(!BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,compat_base_test_local_console!=NULL,&launch));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ACCESS_DENIED && !BaseSrvFindSharedWowBySequence(0));
        COMPAT_BASE_TEST_CHECK(compat_base_bind_interactive_scope(&interactive)==&wrong);
    }
    ULONG before=compat_base_test_launch_calls;
    COMPAT_BASE_TEST_CHECK(!BaseCheckVDM(kind,app,line,directory,NULL,&m,&task,0,compat_base_test_local_console!=NULL,&launch));
    COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER && compat_base_test_launch_calls==before);
    if(!wow){
        launch.dwFlags=STARTF_USEHOTKEY;
        launch.lpReserved=L"test reserved";
        launch.hStdInput=(HANDLE)42;
    }
    COMPAT_BASE_TEST_CHECK(BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,compat_base_test_local_console!=NULL,&launch));
    COMPAT_BASE_TEST_CHECK(m.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    PVDMINFO pending=wow?BaseSrvFindSharedWowBySequence(0)->pWOWRecord->lpVDMInfo:DOSHead->DOSRecord->lpVDMInfo;
    COMPAT_BASE_TEST_CHECK(pending && !strcmp(pending->AppName,image));
    char expected_dir[MAX_PATH];
    COMPAT_BASE_TEST_CHECK(WideCharToMultiByte(CP_OEMCP,0,directory,-1,expected_dir,sizeof(expected_dir),NULL,NULL));
    COMPAT_BASE_TEST_CHECK(pending->CurDirectory && !strcmp(pending->CurDirectory,expected_dir));
    COMPAT_BASE_TEST_CHECK(!memcmp(pending->Enviornment,raw,sizeof(raw)) && pending->Enviornment!=raw);
    if(!wow){
        COMPAT_BASE_TEST_CHECK(DOSHead->DOSRecord->VDMState==VDM_TO_TAKE_A_COMMAND);
        COMPAT_BASE_TEST_CHECK(!strcmp(pending->CmdLine,"/?\r\n") && !strcmp(pending->Reserved,"hotkey.42 test reserved"));
        COMPAT_BASE_TEST_CHECK(!(launch.dwFlags&STARTF_USEHOTKEY) && !launch.hStdInput);
    }else{
        PSHAREDWOWRECORD shared=BaseSrvFindSharedWowBySequence(0);
        COMPAT_BASE_TEST_CHECK(!memcmp(&shared->auth,&interactive.luid,sizeof(shared->auth)) && shared->pWOWRecord->iTask==task);
    }
    m=(BASE_API_MSG){0};
    m.u.UpdateVDMEntry.ConsoleHandle=wow?INVALID_HANDLE_VALUE:compat_base_test_local_console;
    m.u.UpdateVDMEntry.EntryIndex=UPDATE_VDM_PROCESS_HANDLE;
    m.u.UpdateVDMEntry.iTask=task;
    m.u.UpdateVDMEntry.BinaryType=kind;
    m.u.UpdateVDMEntry.VDMProcessHandle=GetCurrentProcess();
    COMPAT_BASE_TEST_CHECK(!compat_base_test_fixture_request(&m,BaseSrvUpdateVDMEntry));
    HANDLE parent_id=m.u.UpdateVDMEntry.WaitObjectForParent;
    HANDLE wait=compat_base_test_wait_handle(parent_id,COMPAT_BASE_BROKER_VDM_PARENT_WAIT);
    DWORD flags;
    COMPAT_BASE_TEST_CHECK(wait && GetHandleInformation(wait,&flags) && !(flags&HANDLE_FLAG_INHERIT));
    COMPAT_BASE_TEST_CHECK(WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
    COMPAT_BASE_TEST_CHECK(!BaseSrvUpdateVDMSequenceNumber(kind,compat_base_test_local_console,task,compat_base_test_caller.ClientId.UniqueProcess));
    COMPAT_BASE_TEST_CHECK(BaseSrvUpdateVDMSequenceNumber(kind,compat_base_test_local_console,task,compat_base_test_caller.ClientId.UniqueProcess)==STATUS_INVALID_PARAMETER);
    CSR_PROCESS stale=compat_base_test_caller;
    stale.SequenceNumber++;
    BaseSrvCleanupVDMResources(&stale);
    COMPAT_BASE_TEST_CHECK(WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
    char output[MAX_PATH],command[MAX_PATH];
    BASE_API_MSG raw_pif={0};
    char empty[2]={0x7b,0x7b};
    raw_pif.u.GetNextVDMCommand.ConsoleHandle=compat_base_test_local_console;
    raw_pif.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF|(wow?ASKING_FOR_WOW_BINARY:ASKING_FOR_DOS_BINARY);
    raw_pif.u.GetNextVDMCommand.iTask=task;
    raw_pif.u.GetNextVDMCommand.PifFile=empty;
    raw_pif.u.GetNextVDMCommand.PifLen=sizeof(empty);
    COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&raw_pif,BaseSrvGetNextVDMCommand));
    COMPAT_BASE_TEST_CHECK(!raw_pif.u.GetNextVDMCommand.PifLen && !empty[0] && empty[1]==0x7b);
    VDMINFO client={0};
    char pif[2]={0x7b,0x7b},title[MAX_PATH];
    client.VDMState=ASKING_FOR_PIF|(wow?ASKING_FOR_WOW_BINARY:ASKING_FOR_DOS_BINARY);
    client.iTask=task;client.PifFile=pif;client.PifLen=1;
    client.Title=title;client.TitleLen=sizeof(title);
    COMPAT_BASE_TEST_CHECK(GetNextVDMCommand(&client));
    COMPAT_BASE_TEST_CHECK(client.PifLen==0 && pif[0]==0 && pif[1]==0x7b && !strcmp(title,image));
    client=(VDMINFO){0};
    client.VDMState=ASKING_FOR_FIRST_COMMAND|(wow?ASKING_FOR_WOW_BINARY:ASKING_FOR_DOS_BINARY);
    char returned_dir[MAX_PATH];
    client.CurDirectory=returned_dir;client.CurDirectoryLen=sizeof(returned_dir);
    client.AppName=output;client.AppLen=1;
    client.CmdLine=command;client.CmdSize=sizeof(command);
    COMPAT_BASE_TEST_CHECK(!GetNextVDMCommand(&client));
    COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_INVALID_PARAMETER && client.AppLen==strlen(image)+1);
    client.AppLen=sizeof(output);client.CmdSize=sizeof(command);
    COMPAT_BASE_TEST_CHECK(GetNextVDMCommand(&client) && !strcmp(output,image));
    COMPAT_BASE_TEST_CHECK(client.CurDirectoryLen==strlen(expected_dir)+1 && !strcmp(returned_dir,expected_dir));
    if(wow){
        COMPAT_BASE_TEST_CHECK(client.iTask==task);
        client.AppLen=sizeof(output);client.CmdSize=sizeof(command);
        COMPAT_BASE_TEST_CHECK(GetNextVDMCommand(&client) && !client.CmdSize && !client.AppLen);
        if(explicit_exit){
            m=(BASE_API_MSG){0};
            m.u.ExitVDM.ConsoleHandle=compat_base_test_local_console;
            COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation(&m,BaseSrvExitVDM)==STATUS_INVALID_PARAMETER);
            m.u.ExitVDM.iWowTask=task+1;
            COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation(&m,BaseSrvExitVDM)==STATUS_NOT_FOUND);
            COMPAT_BASE_TEST_CHECK(WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
            m.u.ExitVDM.iWowTask=task;
            COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvExitVDM));
            COMPAT_BASE_TEST_CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
            COMPAT_BASE_TEST_CHECK(BaseSrvFindSharedWowBySequence(compat_base_test_caller.SequenceNumber));
            COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation(&m,BaseSrvExitVDM)==STATUS_NOT_FOUND);
            m.u.ExitVDM.iWowTask=MAXDWORD;
            COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvExitVDM));
            COMPAT_BASE_TEST_CHECK(!BaseSrvFindSharedWowBySequence(compat_base_test_caller.SequenceNumber));
            puts("PASS: ExitVDM distinguishes DOS, missing task, WOW task and ALL_TASKS");
        }
        COMPAT_BASE_TEST_CHECK(compat_base_bind_interactive_scope(NULL)==&interactive);
    }else{
        const CHAR dirs[]="C:\\TEST\0";
        m=(BASE_API_MSG){0};
        m.u.GetSetVDMCurDirs.ConsoleHandle=compat_base_test_local_console;
        m.u.GetSetVDMCurDirs.cchCurDirs=sizeof(dirs);
        m.u.GetSetVDMCurDirs.lpszzCurDirs=(char *)dirs;
        COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvSetVDMCurDirs));
        m.u.GetSetVDMCurDirs.lpszzCurDirs=output;
        m.u.GetSetVDMCurDirs.cchCurDirs=1;
        COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation(&m,BaseSrvGetVDMCurDirs)==STATUS_INVALID_PARAMETER);
        COMPAT_BASE_TEST_CHECK(m.u.GetSetVDMCurDirs.cchCurDirs==sizeof(dirs));
        COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvGetVDMCurDirs));
        COMPAT_BASE_TEST_CHECK(!memcmp(output,dirs,sizeof(dirs)) && !DOSHead->lpszzCurDirs);
        COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvGetVDMCurDirs));
        COMPAT_BASE_TEST_CHECK(!m.u.GetSetVDMCurDirs.cchCurDirs);
        m.u.BatNotification.ConsoleHandle=compat_base_test_local_console;
        m.u.BatNotification.fBeginEnd=TRUE;
        COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvBatNotification) && DOSHead->bat);
        m.u.BatNotification.fBeginEnd=FALSE;
        COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvBatNotification) && !DOSHead->bat);
        client.VDMState=INCREMENT_REENTER_COUNT;
        COMPAT_BASE_TEST_CHECK(GetNextVDMCommand(&client) && DOSHead->nReEntrancy==1);
        client.VDMState=DECREMENT_REENTER_COUNT;
        COMPAT_BASE_TEST_CHECK(GetNextVDMCommand(&client) && !DOSHead->nReEntrancy);
        DWORD result;
        compat_base_test_enqueue_gate=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE sender=CreateThread(NULL,0,compat_base_test_enqueue_after_wait,NULL,0,NULL);
        COMPAT_BASE_TEST_CHECK(sender && compat_base_test_enqueue_gate);
        client.VDMState=ASKING_FOR_DOS_BINARY;client.ErrorCode=37;
        client.CmdSize=sizeof(command);client.AppLen=sizeof(output);
        COMPAT_BASE_TEST_CHECK(GetNextVDMCommand(&client) && !strcmp(command,"NEXT.COM\r\n"));
        COMPAT_BASE_TEST_CHECK(WaitForSingleObject(sender,5000)==WAIT_OBJECT_0 && GetExitCodeThread(sender,&result) && !result);
        COMPAT_BASE_TEST_CHECK(!compat_base_test_enqueue_status && compat_base_test_retry_calls==2 && !compat_base_test_retry_exit && compat_base_test_queued_parent);
        COMPAT_BASE_TEST_CHECK(CloseHandle(sender) && CloseHandle(compat_base_test_enqueue_gate));
        compat_base_test_enqueue_gate=NULL;
        COMPAT_BASE_TEST_CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0 && WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
        m=(BASE_API_MSG){0};m.u.GetVDMExitCode.ConsoleHandle=compat_base_test_local_console;
        m.u.GetVDMExitCode.hParent=parent_id;
        COMPAT_BASE_TEST_CHECK(!ntsrv_exe_base_dispatch_operation(&m,BaseSrvGetVDMExitCode) && m.u.GetVDMExitCode.ExitCode==37);
        wait=compat_base_test_wait_handle(compat_base_test_queued_parent,COMPAT_BASE_BROKER_VDM_PARENT_WAIT);
        COMPAT_BASE_TEST_CHECK(wait && WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
    }
    BaseSrvCleanupVDMResources(&compat_base_test_caller);
    COMPAT_BASE_TEST_CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
    COMPAT_BASE_TEST_CHECK(!DOSHead && !BaseSrvFindSharedWowBySequence(compat_base_test_caller.SequenceNumber));
    BaseSrvCleanupVDMResources(&compat_base_test_caller);
    COMPAT_BASE_TEST_CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
    return 0;
}

int main(int argc, char **argv)
{
    BASE_API_MSG m={0};
    CSR_REPLY_STATUS reply = 0;
    VDMINFO clientInfo;
    WCHAR workingDirectory[MAX_PATH],directory[MAX_PATH],dosApp[MAX_PATH],wowApp[MAX_PATH];
    WCHAR kernelExe[MAX_PATH],dosCommand[MAX_PATH+8];
    CHAR dosAppA[MAX_PATH],wowAppA[MAX_PATH],kernelBase[MAX_PATH];
    if (argc==2 && !strcmp(argv[1],"--registry-child")) return 0;
    if (argc==2 && !strcmp(argv[1],"--registry-only")) {
        COMPAT_BASE_TEST_CHECK(compat_base_test_registry_setup()==0);
        return compat_base_test_registry_finish();
    }
    /* The runner supplies immutable media in its own directory, never the
     * user's installed package. Use short paths just as BaseCheckVDM does. */
    COMPAT_BASE_TEST_CHECK(GetCurrentDirectoryW(MAX_PATH,directory)>0);
    COMPAT_BASE_TEST_CHECK(GetShortPathNameW(directory,workingDirectory,MAX_PATH)>0);
    COMPAT_BASE_TEST_CHECK(swprintf(dosApp,MAX_PATH,L"%ls\\MEM.EXE",workingDirectory)>0);
    COMPAT_BASE_TEST_CHECK(swprintf(wowApp,MAX_PATH,L"%ls\\system32\\WRITE.EXE",workingDirectory)>0);
    COMPAT_BASE_TEST_CHECK(swprintf(kernelExe,MAX_PATH,L"%ls\\system32\\KRNL386.exe",workingDirectory)>0);
    COMPAT_BASE_TEST_CHECK(swprintf(dosCommand,MAX_PATH+8,L"\"%ls\"  /?",dosApp)>0);
    COMPAT_BASE_TEST_CHECK(WideCharToMultiByte(CP_OEMCP,0,dosApp,-1,dosAppA,sizeof(dosAppA),NULL,NULL)>0);
    COMPAT_BASE_TEST_CHECK(WideCharToMultiByte(CP_OEMCP,0,wowApp,-1,wowAppA,sizeof(wowAppA),NULL,NULL)>0);
    COMPAT_BASE_TEST_CHECK(WideCharToMultiByte(CP_ACP,0,kernelExe,-1,kernelBase,sizeof(kernelBase),NULL,NULL)>0);
    kernelBase[strlen(kernelBase)-4]=0;

    COMPAT_BASE_TEST_CHECK(!compat_base_test_registry_setup());
    compat_base_test_caller.fVDM=TRUE;
    compat_base_test_thread.Process=&compat_base_test_caller;
    compat_base_test_thread.ClientId.UniqueProcess=compat_base_test_caller.ClientId.UniqueProcess;
    compat_base_test_thread.ClientId.UniqueThread=ULongToHandle(GetCurrentThreadId());
    COMPAT_BASE_TEST_CHECK(!compat_server_base_bind_server_request_thread(&compat_base_test_thread));
    CSR_THREAD nested=compat_base_test_thread;
    COMPAT_BASE_TEST_CHECK(compat_server_base_bind_server_request_thread(&nested)==&compat_base_test_thread && compat_server_base_server_request_thread()==&nested);
    COMPAT_BASE_TEST_CHECK(compat_server_base_bind_server_request_thread(&compat_base_test_thread)==&nested);
    COMPAT_BASE_TEST_CHECK(!compat_base_broker_vdm_receipts_initialize(&compat_base_test_streams,1) && !compat_base_broker_vdm_receipts_initialize(&compat_base_test_incoming,2));
    InitializeCriticalSection(&compat_base_test_stream_lock);
    compat_server_base_initialize_resource_scope(&compat_base_test_parent_scope,&compat_base_test_streams,1,COMPAT_BASE_BROKER_VDM_PARENT_WAIT,&compat_base_test_next_wait);
    compat_server_base_initialize_resource_scope(&compat_base_test_worker_scope,&compat_base_test_streams,1,COMPAT_BASE_BROKER_VDM_WORKER_WAIT,&compat_base_test_next_wait);
    compat_base_test_parent_scope.resident=compat_base_test_parent_scope.reservation=(compat_server_base_receipt_route){&compat_base_test_stream_lock,&compat_base_test_incoming};
    COMPAT_BASE_TEST_CHECK(!compat_server_base_bind_resources(&compat_base_test_parent_scope));
    COMPAT_BASE_TEST_CHECK(!compat_base_test_redirect_streams());
    BaseSrvVDMInit();
    {
        DWORD before,after;
        COMPAT_BASE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
        ZeroMemory(&clientInfo,sizeof(clientInfo));
        clientInfo.VDMState=ASKING_FOR_FIRST_COMMAND;
        compat_base_test_denied_wait=CreateEventW(NULL,TRUE,FALSE,NULL);
        COMPAT_BASE_TEST_CHECK(compat_base_test_denied_wait);
        COMPAT_BASE_TEST_CHECK(!GetNextVDMCommand(&clientInfo));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_ACCESS_DENIED && CloseHandle(compat_base_test_denied_wait));
        compat_base_test_denied_wait=NULL;
        COMPAT_BASE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
        puts("PASS: GetNextVDMCommand wait failure leaves no handle");
    }
    COMPAT_BASE_TEST_CHECK(!compat_base_test_check_envelope());
    COMPAT_BASE_TEST_CHECK(!compat_base_test_get_request_envelope());
    {
        const char image[]="O:\\package with spaces\\ntvdm.exe";
        UNICODE_STRING commandLine={0};
        ULONG reserve=0;
        WCHAR shortKernel[MAX_PATH];
        CHAR tooLong[MAX_VDM_CFG_LINE+1];
        memset(tooLong,'x',sizeof(tooLong)-1); tooLong[sizeof(tooLong)-1]=0;
        COMPAT_BASE_TEST_CHECK(!BaseGetVdmConfigInfo(tooLong,"kernel",0,BINARY_TYPE_DOS,&commandLine,&reserve));
        COMPAT_BASE_TEST_CHECK(GetLastError()==ERROR_BAD_PATHNAME && !commandLine.Buffer && !reserve);
        COMPAT_BASE_TEST_CHECK(!BaseGetVdmConfigInfo("bad\"image","kernel",0,BINARY_TYPE_DOS,&commandLine,&reserve));
        COMPAT_BASE_TEST_CHECK(!BaseGetVdmConfigInfo(NULL,"kernel",0,BINARY_TYPE_DOS,&commandLine,&reserve));
        COMPAT_BASE_TEST_CHECK(commandLine.Buffer==NULL);
        COMPAT_BASE_TEST_CHECK(BaseGetVdmConfigInfo(image,kernelBase,0,BINARY_TYPE_DOS,&commandLine,&reserve));
        COMPAT_BASE_TEST_CHECK(!wcscmp(commandLine.Buffer,L"\"O:\\package with spaces\\ntvdm.exe\" -f"));
        COMPAT_BASE_TEST_CHECK(reserve==32*1024*1024);
        RtlFreeUnicodeString(&commandLine);
        COMPAT_BASE_TEST_CHECK(BaseGetVdmConfigInfo(image,kernelBase,0x12ab,BINARY_TYPE_DOS,&commandLine,&reserve));
        COMPAT_BASE_TEST_CHECK(!wcscmp(commandLine.Buffer,L"\"O:\\package with spaces\\ntvdm.exe\" -f -i12ab"));
        RtlFreeUnicodeString(&commandLine);
        COMPAT_BASE_TEST_CHECK(GetShortPathNameW(kernelExe,shortKernel,MAX_PATH)>0);
        COMPAT_BASE_TEST_CHECK(BaseGetVdmConfigInfo(image,kernelBase,0,BINARY_TYPE_WIN16,&commandLine,&reserve));
        COMPAT_BASE_TEST_CHECK(wcsstr(commandLine.Buffer,L"\" -f -w -a ")!=NULL);
        COMPAT_BASE_TEST_CHECK(!wcscmp(wcsstr(commandLine.Buffer,L" -a ")+4,shortKernel));
        RtlFreeUnicodeString(&commandLine);
        COMPAT_BASE_TEST_CHECK(BaseGetVdmConfigInfo(image,kernelBase,0x12ab,BINARY_TYPE_WIN16,&commandLine,&reserve));
        COMPAT_BASE_TEST_CHECK(wcsstr(commandLine.Buffer,L" -i12ab")!=NULL);
        COMPAT_BASE_TEST_CHECK(wcsstr(commandLine.Buffer,L" -w")!=NULL);
        RtlFreeUnicodeString(&commandLine);
        puts("PASS: original DOS/WOW worker command construction, package path spaces, session ID and config rejection");
    }
    {
        VDM_CHECK wire={0};
        BASE_API_MSG message={0},saved;
        STARTUPINFOA startup;
        BYTE command[]="X",empty[]={0},bad[]={'X',0};
        wire.fields[0].size=2;wire.fields[0].data=command;
        wire.fields[4].size=1;wire.fields[4].data=empty;
        COMPAT_BASE_TEST_CHECK(common_base_srv_decode_check_command(&wire,&message,&startup));
        COMPAT_BASE_TEST_CHECK(message.u.CheckVDM.EnvLen==1 && message.u.CheckVDM.Env[0]==0 && !strcmp(message.u.CheckVDM.CmdLine,"X"));
        memset(&message,0xa5,sizeof(message));saved=message;
        command[1]='Y';
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        command[1]=0;wire.fields[4].size=2;wire.fields[4].data=bad;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        wire.fields[4].size=1;wire.fields[4].data=empty;
        wire.fields[0].size=0;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&message,&startup));
        wire.fields[0].data=NULL;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&message,&startup));
        puts("PASS: CheckVDM rejects unterminated text/environment and empty present buffers; original single-NUL empty environment accepted");
        wire.fields[0].data=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,65536);
        COMPAT_BASE_TEST_CHECK(wire.fields[0].data!=NULL);
        wire.fields[0].size=65536;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        COMPAT_BASE_TEST_CHECK(HeapFree(GetProcessHeap(),0,wire.fields[0].data));
        wire.fields[0].size=10;wire.fields[0].data=NULL;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        puts("PASS: native CheckVDM payload rejects USHORT overflow and capacity-only input without mutation");
    }
    COMPAT_BASE_TEST_CHECK(!compat_base_test_get_reply_capacity());
    {
        STARTUPINFOA original,decoded,saved;
        VDM_CHECK wire;
        BASE_API_MSG msg={0};
        BASE_CHECKVDM_MSG *command=&msg.u.CheckVDM;
        command->CmdLine="X";
        command->CmdLen=2;
        command->StartupInfo=&original;
        memset(&original,0xa5,sizeof(original));
        original.dwX=1; original.dwY=2; original.dwXSize=3; original.dwYSize=4;
        original.dwXCountChars=5; original.dwYCountChars=6;
        original.dwFillAttribute=7; original.dwFlags=8; original.wShowWindow=0xffff;
        common_base_srv_encode_check_command(command,&wire);
        COMPAT_BASE_TEST_CHECK(common_base_srv_decode_check_command(&wire,&msg,&decoded));
        COMPAT_BASE_TEST_CHECK(decoded.cb==sizeof(decoded) && decoded.dwX==1 && decoded.dwY==2);
        COMPAT_BASE_TEST_CHECK(decoded.dwXSize==3 && decoded.dwYSize==4 && decoded.dwXCountChars==5 && decoded.dwYCountChars==6);
        COMPAT_BASE_TEST_CHECK(decoded.dwFillAttribute==7 && decoded.dwFlags==8 && decoded.wShowWindow==0xffff);
        COMPAT_BASE_TEST_CHECK(!decoded.lpReserved && !decoded.lpDesktop && !decoded.lpTitle && !decoded.lpReserved2 && !decoded.cbReserved2);
        COMPAT_BASE_TEST_CHECK(!decoded.hStdInput && !decoded.hStdOutput && !decoded.hStdError);
        saved=decoded; wire.startup.show=0x10000;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&msg,&decoded) && !memcmp(&saved,&decoded,sizeof(saved)));
        command->StartupInfo=NULL;
        common_base_srv_encode_check_command(command,&wire);
        COMPAT_BASE_TEST_CHECK(!wire.startup.present && common_base_srv_decode_check_command(&wire,&msg,&decoded) && decoded.cb==0);
        wire.startup.flags=1;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&msg,&decoded));
        wire.startup.flags=0; wire.startup.present=2;
        COMPAT_BASE_TEST_CHECK(!common_base_srv_decode_check_command(&wire,&msg,&decoded));
        puts("PASS: nine source startup scalars roundtrip without native pointers/handles; absent and invalid forms checked");
    }
    {
        PCSR_API_ROUTINE handlers[]={BaseSrvCheckVDM,
            BaseSrvUpdateVDMEntry,
            BaseSrvGetNextVDMCommand,
            BaseSrvExitVDM,
            BaseSrvIsFirstVDM,
            BaseSrvGetVDMExitCode,
            BaseSrvSetReenterCount,
            BaseSrvSetVDMCurDirs,
            BaseSrvGetVDMCurDirs,
            BaseSrvBatNotification,
            BaseSrvRegisterWowExec};
        COMPAT_BASE_TEST_CHECK(compat_server_base_bind_server_request_thread(NULL)==&compat_base_test_thread);
        for(unsigned i=0;i<ARRAYSIZE(handlers);++i)
            COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation((PCSR_API_MSG)&m,handlers[i])==STATUS_ACCESS_DENIED);
        COMPAT_BASE_TEST_CHECK(compat_server_base_bind_server_request_thread(&compat_base_test_thread)==NULL);
        COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation(NULL,BaseSrvIsFirstVDM)==STATUS_INVALID_PARAMETER);
        COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation((PCSR_API_MSG)&m,NULL)==STATUS_INVALID_PARAMETER);
        m.h.ClientId.UniqueProcess=(HANDLE)0x1234;
        COMPAT_BASE_TEST_CHECK(ntsrv_exe_base_dispatch_operation((PCSR_API_MSG)&m,BaseSrvIsFirstVDM)==0 && m.u.IsFirstVDM.FirstVDM);
        COMPAT_BASE_TEST_CHECK(m.h.ClientId.UniqueProcess==compat_base_test_thread.ClientId.UniqueProcess);
        COMPAT_BASE_TEST_CHECK(m.h.ClientId.UniqueThread==compat_base_test_thread.ClientId.UniqueThread);
        puts("PASS: production dispatch rejects unbound or missing typed requests without consuming first-VDM state; trusted identity replaces input");
    }
    COMPAT_BASE_TEST_CHECK(BaseSrvIsFirstVDM((PCSR_API_MSG)&m,&reply) == 0 && !m.u.IsFirstVDM.FirstVDM);

    COMPAT_BASE_TEST_CHECK(!GetNextVDMCommand(NULL));
    UINT worker_exit=MAXBYTE;
    compat_base_bind_dos_exit_status(&worker_exit);
    ExitVDM(FALSE,0);
    COMPAT_BASE_TEST_CHECK(compat_base_test_exit_calls==1);
    worker_exit++;
    ExitVDM(FALSE,0);
    COMPAT_BASE_TEST_CHECK(compat_base_test_exit_calls==1);
    ExitVDM(TRUE,1);
    COMPAT_BASE_TEST_CHECK(compat_base_test_exit_calls==2);
    compat_base_bind_dos_exit_status(NULL);
    HWND registration=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,NULL,NULL,NULL);
    COMPAT_BASE_TEST_CHECK(registration && RegisterWowExec(registration)!=STATUS_SUCCESS && DestroyWindow(registration));
    COMPAT_BASE_TEST_CHECK(RegisterWowExec(NULL)!=STATUS_SUCCESS);
    COMPAT_BASE_TEST_CHECK(!compat_base_test_lifecycle(BINARY_TYPE_DOS,dosApp,dosCommand,workingDirectory,dosAppA,FALSE));
    COMPAT_BASE_TEST_CHECK(!compat_base_test_lifecycle(BINARY_TYPE_WIN16,wowApp,L"WRITE.EXE",workingDirectory,wowAppA,FALSE));
    COMPAT_BASE_TEST_CHECK(!compat_base_test_lifecycle(BINARY_TYPE_WIN16,wowApp,L"WRITE.EXE",workingDirectory,wowAppA,TRUE));
    COMPAT_BASE_TEST_CHECK(compat_server_base_bind_resources(NULL)==&compat_base_test_parent_scope);
    COMPAT_BASE_TEST_CHECK(compat_server_base_bind_server_request_thread(NULL)==&compat_base_test_thread);
    compat_base_broker_vdm_receipts_drain(&compat_base_test_streams);
    compat_base_broker_vdm_receipts_drain(&compat_base_test_incoming);
    DeleteCriticalSection(&compat_base_test_stream_lock);
    COMPAT_BASE_TEST_CHECK(!compat_base_test_registry_finish());
    puts("PASS: original first-VDM, record/command/directory capacity, dispatch/completion, parent/worker events, reentry, empty-WOW, cleanup");
    return 0;
}
