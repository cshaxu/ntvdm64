/* The actual service and client use D's copied payload and scoped receipts.
 * Supply the in-process transport only. Never treat receipt IDs as handles. */
#include "server.h"
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include "compat/include/base_config.h"
#include <base_server.h>
#include <base_dispatch.h>
#include "common/base_srv/base_command.h"
#include "compat/include/base_resource_scope.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>

static CSR_PROCESS caller;
static CSR_THREAD thread;
static OPENNT_BASE_PROCESS_REGISTRY processRegistry;
static HANDLE deniedWait;
static DWORD wait_for_worker(HANDLE handle,DWORD timeout)
{
    if(deniedWait && handle!=deniedWait && CompareObjectHandles(handle,deniedWait)){
        SetLastError(ERROR_ACCESS_DENIED);
        return WAIT_FAILED;
    }
    return WaitForSingleObject(handle,timeout);
}
#define WaitForSingleObject wait_for_worker
#include "compat/private/launch_worker.c"
#undef WaitForSingleObject
static OPENNT_BASE_RESOURCE_SCOPE parent_scope, worker_scope;
static broker_vdm_receipts streams, incoming;
static CRITICAL_SECTION stream_lock;
static DWORD next_wait;
static HANDLE local_console=(HANDLE)1;
extern PCONSOLERECORD DOSHead;

static ULONG launchCalls;
static HANDLE enqueueGate, queuedParent;
static ULONG retryCalls, retryExit;
static ULONG enqueueStatus;
static NTSTATUS fixture_request(PBASE_API_MSG message,uint32_t operation,ULONG length)
{
    NTSTATUS result;
    STARTUPINFOA decoded;
    BASE_CHECKVDM_MSG savedCheck={0};
    BASE_GET_NEXT_VDM_COMMAND_MSG savedGet={0};
    VDM_CHECK check;
    VDM_GET getRequest;
    VDM_GET_RESULT getCommand={0};
    if (deniedWait && operation==BROKER_VDM_GET_NEXT) {
        ((PBASE_API_MSG)message)->u.GetNextVDMCommand.WaitObjectForVDM=deniedWait;
        return STATUS_SUCCESS;
    }
    if(operation==BROKER_VDM_GET_NEXT)message->u.GetNextVDMCommand.ConsoleHandle=local_console;
    if(operation==BROKER_VDM_WOWEXEC)message->u.RegisterWowExec.ConsoleHandle=local_console;
    if(operation==BROKER_VDM_REENTER)message->u.SetReenterCount.ConsoleHandle=local_console;
    if (operation==BROKER_VDM_CHECK) ++launchCalls;
    if (enqueueGate && operation==BROKER_VDM_GET_NEXT) {
        PBASE_GET_NEXT_VDM_COMMAND_MSG packet = &((PBASE_API_MSG)message)->u.GetNextVDMCommand;
        ++retryCalls;
        if (retryCalls == 2) retryExit = packet->ExitCode;
    }
    if (operation==BROKER_VDM_CHECK) {
        savedCheck=message->u.CheckVDM;
        OpenNtBaseEncodeCheckCommand(&message->u.CheckVDM,&check);
        if (!OpenNtBaseDecodeCheckCommand(&check,message,&decoded))return STATUS_INVALID_PARAMETER;
    }
    if (operation==BROKER_VDM_GET_NEXT) {
        savedGet=message->u.GetNextVDMCommand;
        if (!OpenNtBaseEncodeGetCommand(message,&getRequest))return STATUS_INVALID_PARAMETER;
        if (OpenNtBasePrepareGetCommand(&getRequest,message,&decoded,&getCommand))return STATUS_NO_MEMORY;
    }
    OPENNT_BASE_RESOURCE_SCOPE *previous=OpenNtBaseBindResources(
        operation==BROKER_VDM_GET_NEXT?&worker_scope:&parent_scope);
    result = OpenNtBaseDispatchOperation(message,operation,length);
    OpenNtBaseBindResources(previous);
    if (operation==BROKER_VDM_GET_NEXT) {
        PBASE_GET_NEXT_VDM_COMMAND_MSG response=&((PBASE_API_MSG)message)->u.GetNextVDMCommand;
        uint64_t direct;
        OpenNtBaseFinishGetCommand(message,&getCommand);
        savedGet.WaitObjectForVDM=response->WaitObjectForVDM;
        *response=savedGet;
        if (!OpenNtBaseApplyGetCommand(&getCommand,message,&direct))result=STATUS_INVALID_PARAMETER;
        OpenNtBaseReleaseGetCommand(&getCommand);
    }
    if (operation==BROKER_VDM_CHECK) {
        VDM_CHECK_RESULT reply;
        BASE_API_MSG original=*message;
        original.u.CheckVDM.StartupInfo=savedCheck.StartupInfo;
        OpenNtBaseCheckResult(&original,&reply);
        *message=original;
        if (NT_SUCCESS((NTSTATUS)original.ReturnValue)) {
            message->u.CheckVDM.iTask=0xdeadbeef;
            message->u.CheckVDM.VDMState=0xffff;
        }
        if (!OpenNtBaseApplyCheckReply(&reply,&message->u.CheckVDM) ||
            reply.status!=original.ReturnValue || memcmp(message,&original,sizeof(original)))
            result=STATUS_INVALID_PARAMETER;
    }
    if (enqueueGate && operation==BROKER_VDM_GET_NEXT &&
        ((PBASE_API_MSG)message)->u.GetNextVDMCommand.WaitObjectForVDM) SetEvent(enqueueGate);
    if(operation==BROKER_VDM_GET_NEXT && NT_SUCCESS(result) && message->u.GetNextVDMCommand.WaitObjectForVDM){
        HANDLE *token=&message->u.GetNextVDMCommand.WaitObjectForVDM;
        if(broker_vdm_receipt_resolve(&streams,1,HandleToULong(*token),BROKER_VDM_WORKER_WAIT,token))
            return STATUS_INVALID_HANDLE;
    }
    return result;
}
#define FIXTURE(name,type,member,op) \
LONG name(type *p) \
{ \
    BASE_API_MSG m={0};m.u.member=*p; \
    LONG status=fixture_request(&m,op,sizeof(*p)); \
    *p=m.u.member;return status; \
}
FIXTURE(fixture_check,BASE_CHECKVDM_MSG,CheckVDM,BROKER_VDM_CHECK)
FIXTURE(ntvdm_base_next,BASE_GET_NEXT_VDM_COMMAND_MSG,GetNextVDMCommand,BROKER_VDM_GET_NEXT)
FIXTURE(ntvdm_base_exit,BASE_EXIT_VDM_MSG,ExitVDM,BROKER_VDM_EXIT)
#undef FIXTURE
static LONG fixture_reenter(ULONG flags)
{
    BASE_API_MSG m={0};m.u.SetReenterCount.fIncDec=flags;
    return fixture_request(&m,BROKER_VDM_REENTER,sizeof(m.u.SetReenterCount));
}
static LONG fixture_register(ULONG window)
{
    BASE_API_MSG m={0};m.u.RegisterWowExec.hwndWowExec=ULongToHandle(window);
    return fixture_request(&m,BROKER_VDM_WOWEXEC,sizeof(m.u.RegisterWowExec));
}
static LONG fixture_first(ULONG *first)
{
    BASE_API_MSG m={0};
    LONG rc=fixture_request(&m,BROKER_VDM_IS_FIRST,sizeof(m.u.IsFirstVDM));
    *first=m.u.IsFirstVDM.FirstVDM;return rc;
}
LONG ntvdm_base_client(const ntvdm_base_transport **t)
{
    static const ntvdm_base_transport transport={.check=fixture_check,.first=fixture_first,
        .register_wow=fixture_register,.reenter=fixture_reenter};
    *t=&transport;return STATUS_SUCCESS;
}
static DWORD WINAPI enqueue_after_wait(LPVOID unused)
{
    BASE_API_MSG message = {0};
    STARTUPINFOA startup = {sizeof(startup)};
    char command[] = "NEXT.COM\r\n";
    (void)unused;
    CSR_THREAD localThread = thread;
    if (OpenNtBaseServerRequestThread()!=NULL) return 3;
    if (WaitForSingleObject(enqueueGate,5000) != WAIT_OBJECT_0) return 2;
    if(OpenNtBaseBindResources(&parent_scope))return 8;
    localThread.ClientId.UniqueThread=(HANDLE)GetCurrentThreadId();
    if (OpenNtBaseBindServerRequestThread(&localThread)!=NULL) return 4;
    if (OpenNtBaseBindProcessRegistry(&processRegistry)!=NULL) return 6;
    message.u.CheckVDM.ConsoleHandle = (HANDLE)1;
    message.u.CheckVDM.BinaryType = BINARY_TYPE_DOS;
    message.u.CheckVDM.CmdLine = command;
    message.u.CheckVDM.CmdLen = sizeof(command);
    message.u.CheckVDM.StartupInfo = &startup;
    enqueueStatus = OpenNtBaseDispatchOperation((PCSR_API_MSG)&message,BROKER_VDM_CHECK,sizeof(message.u.CheckVDM));
    queuedParent = message.u.CheckVDM.WaitObjectForParent;
    if (OpenNtBaseBindProcessRegistry(NULL)!=&processRegistry) return 7;
    if (OpenNtBaseServerRequestThread()!=&localThread ||
        OpenNtBaseBindServerRequestThread(NULL)!=&localThread ||
        OpenNtBaseServerRequestThread()!=NULL) return 5;
    return 0;
}

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d error %lu: %s\n",__LINE__,GetLastError(),#x); return 1; } } while(0)

static int registry_setup(void)
{
    CHECK(OpenNtBaseInitializeProcessRegistry(&processRegistry));
    CHECK(OpenNtBaseBindProcessRegistry(&processRegistry)==NULL);
    CHECK(OpenNtBaseRegisterProcess(&processRegistry,&caller,GetCurrentProcess()));
    CHECK(caller.SequenceNumber==1);
    {
        HANDLE retained=NULL;
        CHECK(!OpenNtBaseRetainRegisteredProcess(&processRegistry,GetCurrentProcessId(),2,&retained));
        CHECK(GetLastError()==ERROR_ACCESS_DENIED && retained==NULL);
        CHECK(OpenNtBaseRetainRegisteredProcess(&processRegistry,GetCurrentProcessId(),1,&retained));
        CHECK(GetProcessId(retained)==GetCurrentProcessId());
        CHECK(CloseHandle(retained));
    }
    {
        CSR_PROCESS duplicate={0};
        CHECK(!OpenNtBaseRegisterProcess(&processRegistry,&duplicate,GetCurrentProcess()));
        CHECK(GetLastError()==ERROR_ALREADY_EXISTS);
        CHECK(!OpenNtBaseDestroyProcessRegistry(&processRegistry));
        CHECK(GetLastError()==ERROR_BUSY);

    }
    CHECK(server_process(NULL)==NULL && server_process(caller.ClientId.UniqueProcess)==&caller);
    return 0;
}

static int registry_finish(void)
{
    CHECK(OpenNtBaseRemoveProcess(&processRegistry,&caller));
    CHECK(!OpenNtBaseRemoveProcess(&processRegistry,&caller) && GetLastError()==ERROR_NOT_FOUND);
    CHECK(!OpenNtBaseRegisterProcess(&processRegistry,&caller,NULL));
    CHECK(OpenNtBaseRegisterProcess(&processRegistry,&caller,GetCurrentProcess()));
    CHECK(caller.SequenceNumber==2);
    {
        HANDLE retained=NULL,stale=NULL;
        CHECK(!OpenNtBaseRetainRegisteredProcess(&processRegistry,GetCurrentProcessId(),1,&stale));
        CHECK(GetLastError()==ERROR_ACCESS_DENIED && stale==NULL);
        CHECK(OpenNtBaseRetainRegisteredProcess(&processRegistry,GetCurrentProcessId(),2,&retained));
        CHECK(OpenNtBaseRemoveProcess(&processRegistry,&caller));
        CHECK(WaitForSingleObject(retained,0)==WAIT_TIMEOUT);
        CHECK(!OpenNtBaseRetainRegisteredProcess(&processRegistry,GetCurrentProcessId(),2,&stale));
        CHECK(GetLastError()==ERROR_NOT_FOUND && stale==NULL);
        CHECK(CloseHandle(retained));
        CHECK(OpenNtBaseRegisterProcess(&processRegistry,&caller,GetCurrentProcess()));
    }
    CHECK(OpenNtBaseRemoveProcess(&processRegistry,&caller));

    {
        WCHAR image[MAX_PATH], command[MAX_PATH+32];
        STARTUPINFOW startupInfo={sizeof(startupInfo)};
        PROCESS_INFORMATION child={0};
        CSR_PROCESS childRecord={0};
        HANDLE retained=NULL;
        BOOL registered;
        DWORD size=GetModuleFileNameW(NULL,image,MAX_PATH), code;
        CHECK(size>0 && size<MAX_PATH);
        CHECK(_snwprintf(command,MAX_PATH+32,L"\"%ls\" --registry-child",image)>0);
        CHECK(CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&startupInfo,&child));
        registered=OpenNtBaseRegisterProcess(&processRegistry,&childRecord,child.hProcess);
        CHECK(ResumeThread(child.hThread)!=MAXDWORD);
        CHECK(CloseHandle(child.hThread));
        CHECK(WaitForSingleObject(child.hProcess,5000)==WAIT_OBJECT_0);
        CHECK(GetExitCodeProcess(child.hProcess,&code) && code==0);
        CHECK(CloseHandle(child.hProcess));
        CHECK(registered);
        CHECK(!OpenNtBaseRetainRegisteredProcess(&processRegistry,child.dwProcessId,childRecord.SequenceNumber,&retained));
        CHECK(GetLastError()==ERROR_PROCESS_ABORTED && !retained);
        CHECK(OpenNtBaseRemoveProcess(&processRegistry,&childRecord));
    }
    processRegistry.next=MAXDWORD;
    CHECK(!OpenNtBaseRegisterProcess(&processRegistry,&caller,GetCurrentProcess()));
    CHECK(GetLastError()==ERROR_ARITHMETIC_OVERFLOW);
    CHECK(OpenNtBaseProcessRegistryIsEmpty(&processRegistry));
    CHECK(OpenNtBaseBindProcessRegistry(NULL)==&processRegistry);
    CHECK(OpenNtBaseDestroyProcessRegistry(&processRegistry));
    return 0;
}
static int check_envelope(void)
{
    BASE_API_MSG input={0},target={0},saved;
    STARTUPINFOA startup={0};
    VDM_CHECK check;
    VDM_CHECK_RESULT reply={STATUS_INVALID_PARAMETER,1,0};
    STARTUPINFOA untouched;
    input.u.CheckVDM.CmdLine="X.COM"; input.u.CheckVDM.CmdLen=6;
    input.u.CheckVDM.iTask=0xccccccccu; input.u.CheckVDM.VDMState=0xcccc;
    OpenNtBaseEncodeCheckCommand(&input.u.CheckVDM,&check);
    CHECK(OpenNtBaseDecodeCheckCommand(&check,&target,&startup));
    CHECK(!target.u.CheckVDM.iTask && !target.u.CheckVDM.VDMState);
    saved=target;
    memset(&startup,0xa5,sizeof(startup));untouched=startup;
    check.startup.present=2;
    CHECK(!OpenNtBaseDecodeCheckCommand(&check,&target,&startup));
    CHECK(!memcmp(&startup,&untouched,sizeof(startup)) && !memcmp(&saved,&target,sizeof(target)));
    check.startup.present=0;check.console_mode=3;
    CHECK(!OpenNtBaseDecodeCheckCommand(&check,&target,&startup));
    CHECK(!OpenNtBaseApplyCheckReply(&reply,&target.u.CheckVDM));
    CHECK(!memcmp(&saved,&target,sizeof(target)));
    puts("PASS: Check excludes output-only fields and rejects malformed request and reply");
    return 0;
}

static int get_request_envelope(void)
{
    BASE_API_MSG input={0},decodedInput={0},untouched={0};
    VDM_GET packet;
    VDM_GET_RESULT state={0};
    STARTUPINFOA startup;
    CHECK(!OpenNtBaseEncodeGetCommand(&input,&packet));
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
    CHECK(OpenNtBaseEncodeGetCommand(&input,&packet));
    CHECK(!packet.task && packet.state==ASKING_FOR_FIRST_COMMAND && packet.exit_code==37);
    packet.task=1;
    CHECK(OpenNtBasePrepareGetCommand(&packet,&decodedInput,&startup,&state)==ERROR_INVALID_PARAMETER);
    CHECK(!memcmp(&decodedInput,&untouched,sizeof(untouched)));
    packet.task=0;
    for (unsigned i=0;i<4;i++) {
        packet.capacity[i]=65536;
        CHECK(OpenNtBasePrepareGetCommand(&packet,&decodedInput,&startup,&state)==ERROR_INVALID_PARAMETER);
        CHECK(!memcmp(&decodedInput,&untouched,sizeof(untouched)));
        packet.capacity[i]=0;
    }
    CHECK(!OpenNtBasePrepareGetCommand(&packet,&decodedInput,&startup,&state));
    CHECK(decodedInput.u.GetNextVDMCommand.StartupInfo==&startup);
    CHECK(startup.cb==sizeof(startup) && !startup.dwFlags && !startup.lpReserved);
    OpenNtBaseReleaseGetCommand(&state);
    puts("PASS: GetNext excludes output-only fields and validates task and capacities");
    return 0;
}

static int get_reply_capacity(void)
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
        CHECK(OpenNtBaseEncodeGetCommand(&input,&wire));
        CHECK(OpenNtBasePrepareGetCommand(&wire,&decoded,&startup,&state)==ERROR_ARITHMETIC_OVERFLOW);
        CHECK(!memcmp(&decoded,&saved,sizeof(saved)) && !state.fields[0].data);
    }
    packet->EnvLen=0;
    CHECK(OpenNtBaseEncodeGetCommand(&input,&wire));
    CHECK(!OpenNtBasePrepareGetCommand(&wire,&decoded,&startup,&state));
    CHECK(result->CmdLine==(PCHAR)state.fields[0].data);
    CHECK(result->CmdLen==4 && !memcmp(result->CmdLine,"\0\0\0\0",4));
    CHECK(result->Env && !result->EnvLen);
    result->CmdLine[0]='A';result->CmdLen=100;
    OpenNtBaseFinishGetCommand(&decoded,&state);
    CHECK(state.required[0]==100 && state.fields[0].size==4 && state.fields[0].data[0]=='A');
    OpenNtBaseReleaseGetCommand(&state);OpenNtBaseReleaseGetCommand(&state);
    CHECK(!state.fields[0].data && !state.fields[4].data);
    puts("PASS: GetNext capacity overflow refused before mutation, storage zeroed, reply preallocated and release repeat-safe");
    return 0;
}

/* Handle checking may raise instead of returning ERROR_INVALID_HANDLE. */
static BOOL closed_handle(HANDLE handle)
{
    DWORD flags;
    __try {
        return !GetHandleInformation(handle,&flags) && GetLastError()==ERROR_INVALID_HANDLE;
    } __except(GetExceptionCode()==STATUS_INVALID_HANDLE ?
               EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return TRUE;
    }
}


static int redirect_streams(void)
{
    HANDLE pipe_read,pipe_write,copy;
    VDMINFO v={0};
    uint32_t input,output;
    CHECK(CreatePipe(&pipe_read,&pipe_write,NULL,0));
    CHECK(!broker_vdm_receipt_accept(&streams,BROKER_VDM_STDIN,pipe_read,&input));
    CHECK(!broker_vdm_receipt_accept(&streams,BROKER_VDM_STDOUT,pipe_write,&output));
    v.StdIn=ULongToHandle(input);v.StdOut=ULongToHandle(output+1);
    CHECK(server_redirect(&v,FALSE)==STATUS_INVALID_HANDLE);
    CHECK(v.StdIn==ULongToHandle(input) && IsListEmpty(&incoming.list));
    v.StdOut=v.StdErr=ULongToHandle(output);
    CHECK(server_redirect(&v,TRUE)==0 && v.StdOut==v.StdErr && v.StdIn!=v.StdOut);
    CHECK(!broker_vdm_receipt_resolve(&incoming,2,HandleToULong(v.StdIn),BROKER_VDM_STDIN,&copy));
    DWORD bytes,flags;char ch;
    CHECK(GetHandleInformation(copy,&flags) && (flags&HANDLE_FLAG_INHERIT));
    CHECK(WriteFile(pipe_write,"x",1,&bytes,NULL) && bytes==1);
    CHECK(ReadFile(copy,&ch,1,&bytes,NULL) && bytes==1 && ch=='x');
    broker_vdm_receipts_drain(&incoming);
    CHECK(closed_handle(copy));
    CHECK(CloseHandle(pipe_read) && CloseHandle(pipe_write));
    return 0;
}

static HANDLE wait_handle(HANDLE token,DWORD role)
{
    HANDLE h=NULL;
    return broker_vdm_receipt_resolve(&streams,1,HandleToULong(token),role,&h)?NULL:h;
}

static int lifecycle(ULONG kind,PCWSTR app,PCWSTR line,PCWSTR directory,PCSTR image,BOOL explicit_exit)
{
    BOOL wow=kind==BINARY_TYPE_WIN16;
    CHAR raw[]="PATH=X\0";
    ANSI_STRING env={sizeof(raw),sizeof(raw),raw};
    STARTUPINFOW launch={sizeof(launch)};
    BASE_API_MSG m={0};
    ULONG task;
    OPENNT_BASE_INTERACTIVE_SCOPE interactive,wrong;
    CHECK(OpenNtBaseProcessLogon(GetCurrentProcess(),&interactive.luid));
    wrong=interactive;++wrong.luid.LowPart;
    if(wow){
        CHECK(!BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,local_console!=NULL,&launch));
        CHECK(GetLastError()==ERROR_ACCESS_DENIED);
        CHECK(!OpenNtBaseBindInteractiveScope(&wrong));
        CHECK(!BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,local_console!=NULL,&launch));
        CHECK(GetLastError()==ERROR_ACCESS_DENIED && !BaseSrvFindSharedWowBySequence(0));
        CHECK(OpenNtBaseBindInteractiveScope(&interactive)==&wrong);
    }
    ULONG before=launchCalls;
    CHECK(!BaseCheckVDM(kind,app,line,directory,NULL,&m,&task,0,local_console!=NULL,&launch));
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER && launchCalls==before);
    if(!wow){
        launch.dwFlags=STARTF_USEHOTKEY;
        launch.lpReserved=L"test reserved";
        launch.hStdInput=(HANDLE)42;
    }
    CHECK(BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,local_console!=NULL,&launch));
    CHECK(m.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    PVDMINFO pending=wow?BaseSrvFindSharedWowBySequence(0)->pWOWRecord->lpVDMInfo:DOSHead->DOSRecord->lpVDMInfo;
    CHECK(pending && !strcmp(pending->AppName,image));
    char expected_dir[MAX_PATH];
    CHECK(WideCharToMultiByte(CP_OEMCP,0,directory,-1,expected_dir,sizeof(expected_dir),NULL,NULL));
    CHECK(pending->CurDirectory && !strcmp(pending->CurDirectory,expected_dir));
    CHECK(!memcmp(pending->Enviornment,raw,sizeof(raw)) && pending->Enviornment!=raw);
    if(!wow){
        CHECK(DOSHead->DOSRecord->VDMState==VDM_TO_TAKE_A_COMMAND);
        CHECK(!strcmp(pending->CmdLine,"/?\r\n") && !strcmp(pending->Reserved,"hotkey.42 test reserved"));
        CHECK(!(launch.dwFlags&STARTF_USEHOTKEY) && !launch.hStdInput);
    }else{
        PSHAREDWOWRECORD shared=BaseSrvFindSharedWowBySequence(0);
        CHECK(!memcmp(&shared->auth,&interactive.luid,sizeof(shared->auth)) && shared->pWOWRecord->iTask==task);
    }
    m=(BASE_API_MSG){0};
    m.u.UpdateVDMEntry.ConsoleHandle=wow?INVALID_HANDLE_VALUE:local_console;
    m.u.UpdateVDMEntry.EntryIndex=UPDATE_VDM_PROCESS_HANDLE;
    m.u.UpdateVDMEntry.iTask=task;
    m.u.UpdateVDMEntry.BinaryType=kind;
    m.u.UpdateVDMEntry.VDMProcessHandle=GetCurrentProcess();
    CHECK(!fixture_request(&m,BROKER_VDM_UPDATE,sizeof(m.u.UpdateVDMEntry)));
    HANDLE parent_id=m.u.UpdateVDMEntry.WaitObjectForParent;
    HANDLE wait=wait_handle(parent_id,BROKER_VDM_PARENT_WAIT);
    DWORD flags;
    CHECK(wait && GetHandleInformation(wait,&flags) && !(flags&HANDLE_FLAG_INHERIT));
    CHECK(WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
    CHECK(!BaseSrvUpdateVDMSequenceNumber(kind,local_console,task,caller.ClientId.UniqueProcess));
    CHECK(BaseSrvUpdateVDMSequenceNumber(kind,local_console,task,caller.ClientId.UniqueProcess)==STATUS_INVALID_PARAMETER);
    CSR_PROCESS stale=caller;
    stale.SequenceNumber++;
    BaseSrvCleanupVDMResources(&stale);
    CHECK(WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
    char output[MAX_PATH],command[MAX_PATH];
    BASE_API_MSG raw_pif={0};
    char empty[2]={0x7b,0x7b};
    raw_pif.u.GetNextVDMCommand.ConsoleHandle=local_console;
    raw_pif.u.GetNextVDMCommand.VDMState=ASKING_FOR_PIF|(wow?ASKING_FOR_WOW_BINARY:ASKING_FOR_DOS_BINARY);
    raw_pif.u.GetNextVDMCommand.iTask=task;
    raw_pif.u.GetNextVDMCommand.PifFile=empty;
    raw_pif.u.GetNextVDMCommand.PifLen=sizeof(empty);
    CHECK(!OpenNtBaseDispatchOperation(&raw_pif,BROKER_VDM_GET_NEXT,sizeof(raw_pif.u.GetNextVDMCommand)));
    CHECK(!raw_pif.u.GetNextVDMCommand.PifLen && !empty[0] && empty[1]==0x7b);
    VDMINFO client={0};
    char pif[2]={0x7b,0x7b},title[MAX_PATH];
    client.VDMState=ASKING_FOR_PIF|(wow?ASKING_FOR_WOW_BINARY:ASKING_FOR_DOS_BINARY);
    client.iTask=task;client.PifFile=pif;client.PifLen=1;
    client.Title=title;client.TitleLen=sizeof(title);
    CHECK(GetNextVDMCommand(&client));
    CHECK(client.PifLen==0 && pif[0]==0 && pif[1]==0x7b && !strcmp(title,image));
    client=(VDMINFO){0};
    client.VDMState=ASKING_FOR_FIRST_COMMAND|(wow?ASKING_FOR_WOW_BINARY:ASKING_FOR_DOS_BINARY);
    char returned_dir[MAX_PATH];
    client.CurDirectory=returned_dir;client.CurDirectoryLen=sizeof(returned_dir);
    client.AppName=output;client.AppLen=1;
    client.CmdLine=command;client.CmdSize=sizeof(command);
    CHECK(!GetNextVDMCommand(&client));
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER && client.AppLen==strlen(image)+1);
    client.AppLen=sizeof(output);client.CmdSize=sizeof(command);
    CHECK(GetNextVDMCommand(&client) && !strcmp(output,image));
    CHECK(client.CurDirectoryLen==strlen(expected_dir)+1 && !strcmp(returned_dir,expected_dir));
    if(wow){
        CHECK(client.iTask==task);
        client.AppLen=sizeof(output);client.CmdSize=sizeof(command);
        CHECK(GetNextVDMCommand(&client) && !client.CmdSize && !client.AppLen);
        if(explicit_exit){
            m=(BASE_API_MSG){0};
            m.u.ExitVDM.ConsoleHandle=local_console;
            CHECK(OpenNtBaseDispatchOperation(&m,BROKER_VDM_EXIT,sizeof(m.u.ExitVDM))==STATUS_INVALID_PARAMETER);
            m.u.ExitVDM.iWowTask=task+1;
            CHECK(OpenNtBaseDispatchOperation(&m,BROKER_VDM_EXIT,sizeof(m.u.ExitVDM))==STATUS_NOT_FOUND);
            CHECK(WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
            m.u.ExitVDM.iWowTask=task;
            CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_EXIT,sizeof(m.u.ExitVDM)));
            CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
            CHECK(BaseSrvFindSharedWowBySequence(caller.SequenceNumber));
            CHECK(OpenNtBaseDispatchOperation(&m,BROKER_VDM_EXIT,sizeof(m.u.ExitVDM))==STATUS_NOT_FOUND);
            m.u.ExitVDM.iWowTask=MAXDWORD;
            CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_EXIT,sizeof(m.u.ExitVDM)));
            CHECK(!BaseSrvFindSharedWowBySequence(caller.SequenceNumber));
            puts("PASS: ExitVDM distinguishes DOS, missing task, WOW task and ALL_TASKS");
        }
        CHECK(OpenNtBaseBindInteractiveScope(NULL)==&interactive);
    }else{
        const CHAR dirs[]="C:\\TEST\0";
        m=(BASE_API_MSG){0};
        m.u.GetSetVDMCurDirs.ConsoleHandle=local_console;
        m.u.GetSetVDMCurDirs.cchCurDirs=sizeof(dirs);
        m.u.GetSetVDMCurDirs.lpszzCurDirs=(char *)dirs;
        CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_SET_DIRECTORIES,sizeof(m.u.GetSetVDMCurDirs)));
        m.u.GetSetVDMCurDirs.lpszzCurDirs=output;
        m.u.GetSetVDMCurDirs.cchCurDirs=1;
        CHECK(OpenNtBaseDispatchOperation(&m,BROKER_VDM_GET_DIRECTORIES,sizeof(m.u.GetSetVDMCurDirs))==STATUS_INVALID_PARAMETER);
        CHECK(m.u.GetSetVDMCurDirs.cchCurDirs==sizeof(dirs));
        CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_GET_DIRECTORIES,sizeof(m.u.GetSetVDMCurDirs)));
        CHECK(!memcmp(output,dirs,sizeof(dirs)) && !DOSHead->lpszzCurDirs);
        CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_GET_DIRECTORIES,sizeof(m.u.GetSetVDMCurDirs)));
        CHECK(!m.u.GetSetVDMCurDirs.cchCurDirs);
        m.u.BatNotification.ConsoleHandle=local_console;
        m.u.BatNotification.fBeginEnd=TRUE;
        CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_BAT,sizeof(m.u.BatNotification)) && DOSHead->bat);
        m.u.BatNotification.fBeginEnd=FALSE;
        CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_BAT,sizeof(m.u.BatNotification)) && !DOSHead->bat);
        client.VDMState=INCREMENT_REENTER_COUNT;
        CHECK(GetNextVDMCommand(&client) && DOSHead->nReEntrancy==1);
        client.VDMState=DECREMENT_REENTER_COUNT;
        CHECK(GetNextVDMCommand(&client) && !DOSHead->nReEntrancy);
        DWORD result;
        enqueueGate=CreateEventW(NULL,TRUE,FALSE,NULL);
        HANDLE sender=CreateThread(NULL,0,enqueue_after_wait,NULL,0,NULL);
        CHECK(sender && enqueueGate);
        client.VDMState=ASKING_FOR_DOS_BINARY;client.ErrorCode=37;
        client.CmdSize=sizeof(command);client.AppLen=sizeof(output);
        CHECK(GetNextVDMCommand(&client) && !strcmp(command,"NEXT.COM\r\n"));
        CHECK(WaitForSingleObject(sender,5000)==WAIT_OBJECT_0 && GetExitCodeThread(sender,&result) && !result);
        CHECK(!enqueueStatus && retryCalls==2 && !retryExit && queuedParent);
        CHECK(CloseHandle(sender) && CloseHandle(enqueueGate));
        enqueueGate=NULL;
        CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0 && WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
        m=(BASE_API_MSG){0};m.u.GetVDMExitCode.ConsoleHandle=local_console;
        m.u.GetVDMExitCode.hParent=parent_id;
        CHECK(!OpenNtBaseDispatchOperation(&m,BROKER_VDM_EXIT_CODE,sizeof(m.u.GetVDMExitCode)) && m.u.GetVDMExitCode.ExitCode==37);
        wait=wait_handle(queuedParent,BROKER_VDM_PARENT_WAIT);
        CHECK(wait && WaitForSingleObject(wait,0)==WAIT_TIMEOUT);
    }
    BaseSrvCleanupVDMResources(&caller);
    CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
    CHECK(!DOSHead && !BaseSrvFindSharedWowBySequence(caller.SequenceNumber));
    BaseSrvCleanupVDMResources(&caller);
    CHECK(WaitForSingleObject(wait,0)==WAIT_OBJECT_0);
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
        CHECK(registry_setup()==0);
        return registry_finish();
    }
    /* The runner supplies immutable media in its own directory, never the
     * user's installed package. Use short paths just as BaseCheckVDM does. */
    CHECK(GetCurrentDirectoryW(MAX_PATH,directory)>0);
    CHECK(GetShortPathNameW(directory,workingDirectory,MAX_PATH)>0);
    CHECK(swprintf(dosApp,MAX_PATH,L"%ls\\MEM.EXE",workingDirectory)>0);
    CHECK(swprintf(wowApp,MAX_PATH,L"%ls\\system32\\WRITE.EXE",workingDirectory)>0);
    CHECK(swprintf(kernelExe,MAX_PATH,L"%ls\\system32\\KRNL386.exe",workingDirectory)>0);
    CHECK(swprintf(dosCommand,MAX_PATH+8,L"\"%ls\"  /?",dosApp)>0);
    CHECK(WideCharToMultiByte(CP_OEMCP,0,dosApp,-1,dosAppA,sizeof(dosAppA),NULL,NULL)>0);
    CHECK(WideCharToMultiByte(CP_OEMCP,0,wowApp,-1,wowAppA,sizeof(wowAppA),NULL,NULL)>0);
    CHECK(WideCharToMultiByte(CP_ACP,0,kernelExe,-1,kernelBase,sizeof(kernelBase),NULL,NULL)>0);
    kernelBase[strlen(kernelBase)-4]=0;

    CHECK(!registry_setup());
    caller.fVDM=TRUE;
    thread.Process=&caller;
    thread.ClientId.UniqueProcess=caller.ClientId.UniqueProcess;
    thread.ClientId.UniqueThread=ULongToHandle(GetCurrentThreadId());
    CHECK(!OpenNtBaseBindServerRequestThread(&thread));
    CSR_THREAD nested=thread;
    CHECK(OpenNtBaseBindServerRequestThread(&nested)==&thread && OpenNtBaseServerRequestThread()==&nested);
    CHECK(OpenNtBaseBindServerRequestThread(&thread)==&nested);
    CHECK(!broker_vdm_receipts_initialize(&streams,1) && !broker_vdm_receipts_initialize(&incoming,2));
    InitializeCriticalSection(&stream_lock);
    OpenNtBaseInitializeResourceScope(&parent_scope,&streams,1,BROKER_VDM_PARENT_WAIT,&next_wait);
    OpenNtBaseInitializeResourceScope(&worker_scope,&streams,1,BROKER_VDM_WORKER_WAIT,&next_wait);
    parent_scope.resident=parent_scope.reservation=(OPENNT_BASE_RECEIPT_ROUTE){&stream_lock,&incoming};
    CHECK(!OpenNtBaseBindResources(&parent_scope));
    CHECK(!redirect_streams());
    BaseSrvVDMInit();
    {
        DWORD before,after;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
        ZeroMemory(&clientInfo,sizeof(clientInfo));
        clientInfo.VDMState=ASKING_FOR_FIRST_COMMAND;
        deniedWait=CreateEventW(NULL,TRUE,FALSE,NULL);
        CHECK(deniedWait);
        CHECK(!GetNextVDMCommand(&clientInfo));
        CHECK(GetLastError()==ERROR_ACCESS_DENIED && CloseHandle(deniedWait));
        deniedWait=NULL;
        CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && before==after);
        puts("PASS: GetNextVDMCommand wait failure leaves no handle");
    }
    CHECK(!check_envelope());
    CHECK(!get_request_envelope());
    {
        const char image[]="O:\\package with spaces\\ntvdm.exe";
        UNICODE_STRING commandLine={0};
        ULONG reserve=0;
        WCHAR shortKernel[MAX_PATH];
        CHAR tooLong[MAX_VDM_CFG_LINE+1];
        memset(tooLong,'x',sizeof(tooLong)-1); tooLong[sizeof(tooLong)-1]=0;
        CHECK(!BaseGetVdmConfigInfo(tooLong,"kernel",0,BINARY_TYPE_DOS,&commandLine,&reserve));
        CHECK(GetLastError()==ERROR_BAD_PATHNAME && !commandLine.Buffer && !reserve);
        CHECK(!BaseGetVdmConfigInfo("bad\"image","kernel",0,BINARY_TYPE_DOS,&commandLine,&reserve));
        CHECK(!BaseGetVdmConfigInfo(NULL,"kernel",0,BINARY_TYPE_DOS,&commandLine,&reserve));
        CHECK(commandLine.Buffer==NULL);
        CHECK(BaseGetVdmConfigInfo(image,kernelBase,0,BINARY_TYPE_DOS,&commandLine,&reserve));
        CHECK(!wcscmp(commandLine.Buffer,L"\"O:\\package with spaces\\ntvdm.exe\" -f"));
        CHECK(reserve==32*1024*1024);
        RtlFreeUnicodeString(&commandLine);
        CHECK(BaseGetVdmConfigInfo(image,kernelBase,0x12ab,BINARY_TYPE_DOS,&commandLine,&reserve));
        CHECK(!wcscmp(commandLine.Buffer,L"\"O:\\package with spaces\\ntvdm.exe\" -f -i12ab"));
        RtlFreeUnicodeString(&commandLine);
        CHECK(GetShortPathNameW(kernelExe,shortKernel,MAX_PATH)>0);
        CHECK(BaseGetVdmConfigInfo(image,kernelBase,0,BINARY_TYPE_WIN16,&commandLine,&reserve));
        CHECK(wcsstr(commandLine.Buffer,L"\" -f -w -a ")!=NULL);
        CHECK(!wcscmp(wcsstr(commandLine.Buffer,L" -a ")+4,shortKernel));
        RtlFreeUnicodeString(&commandLine);
        CHECK(BaseGetVdmConfigInfo(image,kernelBase,0x12ab,BINARY_TYPE_WIN16,&commandLine,&reserve));
        CHECK(wcsstr(commandLine.Buffer,L" -i12ab")!=NULL);
        CHECK(wcsstr(commandLine.Buffer,L" -w")!=NULL);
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
        CHECK(OpenNtBaseDecodeCheckCommand(&wire,&message,&startup));
        CHECK(message.u.CheckVDM.EnvLen==1 && message.u.CheckVDM.Env[0]==0 && !strcmp(message.u.CheckVDM.CmdLine,"X"));
        memset(&message,0xa5,sizeof(message));saved=message;
        command[1]='Y';
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        command[1]=0;wire.fields[4].size=2;wire.fields[4].data=bad;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        wire.fields[4].size=1;wire.fields[4].data=empty;
        wire.fields[0].size=0;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&message,&startup));
        wire.fields[0].data=NULL;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&message,&startup));
        puts("PASS: CheckVDM rejects unterminated text/environment and empty present buffers; original single-NUL empty environment accepted");
        wire.fields[0].data=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,65536);
        CHECK(wire.fields[0].data!=NULL);
        wire.fields[0].size=65536;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        CHECK(HeapFree(GetProcessHeap(),0,wire.fields[0].data));
        wire.fields[0].size=10;wire.fields[0].data=NULL;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&message,&startup) && !memcmp(&message,&saved,sizeof(message)));
        puts("PASS: native CheckVDM payload rejects USHORT overflow and capacity-only input without mutation");
    }
    CHECK(!get_reply_capacity());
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
        OpenNtBaseEncodeCheckCommand(command,&wire);
        CHECK(OpenNtBaseDecodeCheckCommand(&wire,&msg,&decoded));
        CHECK(decoded.cb==sizeof(decoded) && decoded.dwX==1 && decoded.dwY==2);
        CHECK(decoded.dwXSize==3 && decoded.dwYSize==4 && decoded.dwXCountChars==5 && decoded.dwYCountChars==6);
        CHECK(decoded.dwFillAttribute==7 && decoded.dwFlags==8 && decoded.wShowWindow==0xffff);
        CHECK(!decoded.lpReserved && !decoded.lpDesktop && !decoded.lpTitle && !decoded.lpReserved2 && !decoded.cbReserved2);
        CHECK(!decoded.hStdInput && !decoded.hStdOutput && !decoded.hStdError);
        saved=decoded; wire.startup.show=0x10000;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&msg,&decoded) && !memcmp(&saved,&decoded,sizeof(saved)));
        command->StartupInfo=NULL;
        OpenNtBaseEncodeCheckCommand(command,&wire);
        CHECK(!wire.startup.present && OpenNtBaseDecodeCheckCommand(&wire,&msg,&decoded) && decoded.cb==0);
        wire.startup.flags=1;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&msg,&decoded));
        wire.startup.flags=0; wire.startup.present=2;
        CHECK(!OpenNtBaseDecodeCheckCommand(&wire,&msg,&decoded));
        puts("PASS: nine source startup scalars roundtrip without native pointers/handles; absent and invalid forms checked");
    }
    {
        const uint32_t api=BROKER_VDM_IS_FIRST;
        uint32_t op;
        CHECK(OpenNtBaseBindServerRequestThread(NULL)==&thread);
        for(op=BROKER_VDM_CHECK;op<=BROKER_VDM_WOWEXEC;++op)
            CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,op,0)==STATUS_ACCESS_DENIED);
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,api,sizeof(m.u.IsFirstVDM))==STATUS_ACCESS_DENIED);
        CHECK(OpenNtBaseBindServerRequestThread(&thread)==NULL);
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,api,sizeof(m.u.IsFirstVDM)-1)==STATUS_INVALID_PARAMETER);
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,api,sizeof(m.u.IsFirstVDM)+1)==STATUS_INVALID_PARAMETER);
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,0x10000u,0)==STATUS_INVALID_PARAMETER);
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,0,0)==STATUS_INVALID_PARAMETER);
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,BROKER_VDM_WOWEXEC+1,0)==STATUS_INVALID_PARAMETER);
        m.h.ClientId.UniqueProcess=(HANDLE)0x1234;
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,api,sizeof(m.u.IsFirstVDM))==0 && m.u.IsFirstVDM.FirstVDM);
        CHECK(m.h.ClientId.UniqueProcess==thread.ClientId.UniqueProcess);
        CHECK(m.h.ClientId.UniqueThread==thread.ClientId.UniqueThread);
        puts("PASS: production dispatch rejects unbound/short/long/unknown requests without consuming first-VDM state; trusted identity replaces input");
    }
    CHECK(BaseSrvIsFirstVDM((PCSR_API_MSG)&m,&reply) == 0 && !m.u.IsFirstVDM.FirstVDM);

    CHECK(!GetNextVDMCommand(NULL));
    HWND registration=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,NULL,NULL,NULL);
    CHECK(registration && RegisterWowExec(registration)!=STATUS_SUCCESS && DestroyWindow(registration));
    CHECK(RegisterWowExec(NULL)!=STATUS_SUCCESS);
    CHECK(!lifecycle(BINARY_TYPE_DOS,dosApp,dosCommand,workingDirectory,dosAppA,FALSE));
    CHECK(!lifecycle(BINARY_TYPE_WIN16,wowApp,L"WRITE.EXE",workingDirectory,wowAppA,FALSE));
    CHECK(!lifecycle(BINARY_TYPE_WIN16,wowApp,L"WRITE.EXE",workingDirectory,wowAppA,TRUE));
    CHECK(OpenNtBaseBindResources(NULL)==&parent_scope);
    CHECK(OpenNtBaseBindServerRequestThread(NULL)==&thread);
    broker_vdm_receipts_drain(&streams);
    broker_vdm_receipts_drain(&incoming);
    DeleteCriticalSection(&stream_lock);
    CHECK(!registry_finish());
    puts("PASS: original first-VDM, record/command/directory capacity, dispatch/completion, parent/worker events, reentry, empty-WOW, cleanup");
    return 0;
}
