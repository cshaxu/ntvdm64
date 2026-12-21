/* The actual service and client use D's copied payload and scoped receipts.
 * Supply the in-process transport only. Never treat receipt IDs as handles. */
#include "server.h"
#include "compat/include/base_client.h"
#include "compat/include/base_transport.h"
#include "compat/include/base_config.h"
extern const OPENNT_BASE_PROCESS_PROVIDER BaseProcessProvider;
#include <base_server.h>
#include <base_dispatch.h>
#include "common/base_srv/base_startup.h"
#include "common/base_srv/base_payload.h"
#include "common/base_srv/base_values.h"
#include "common/base_srv/base_command.h"
#include "compat/include/base_resource_scope.h"
#include <stdio.h>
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
static BOOL scalar_roundtrip(PBASE_API_MSG message, uint32_t operation)
{
    unsigned char values[sizeof(broker_vdm_check_values)], zero[sizeof(values)]={0};
    uint32_t size=operation==BROKER_VDM_CHECK?sizeof(broker_vdm_check_values):
        operation==BROKER_VDM_UPDATE?sizeof(broker_vdm_update_values):sizeof(broker_vdm_get_values);
    BASE_API_MSG copy=*message,expected=*message;
    if (operation!=BROKER_VDM_CHECK && operation!=BROKER_VDM_UPDATE && operation!=BROKER_VDM_GET_NEXT) return TRUE;
    if (operation==BROKER_VDM_GET_NEXT) {
        /* The Get scalar wire deliberately returns standard-stream presence,
         * not sender-local handles.  Typed RPC attachments later replace
         * these Boolean placeholders in the client binding. */
        expected.u.GetNextVDMCommand.StdIn=(HANDLE)(ULONG_PTR)
            (message->u.GetNextVDMCommand.StdIn!=NULL);
        expected.u.GetNextVDMCommand.StdOut=(HANDLE)(ULONG_PTR)
            (message->u.GetNextVDMCommand.StdOut!=NULL);
        expected.u.GetNextVDMCommand.StdErr=(HANDLE)(ULONG_PTR)
            (message->u.GetNextVDMCommand.StdErr!=NULL);
    }
    return OpenNtBaseEncodeValues(message,operation,values,size) &&
        OpenNtBaseDecodeValues(zero,size,operation,&copy) &&
        OpenNtBaseDecodeValues(values,size,operation,&copy) && !memcmp(&expected,&copy,sizeof(copy));
}

static BOOL scalar_negatives(void)
{
    BASE_API_MSG original, target;
    uint32_t op,i,size,values[9],expected[9]={1,2,3,4,5,6,0,0,0};
    memset(&original,0xa5,sizeof(original));
    for (op=BROKER_VDM_CHECK;op<=BROKER_VDM_GET_NEXT;++op) {
        size=op==BROKER_VDM_CHECK?sizeof(broker_vdm_check_values):
            op==BROKER_VDM_UPDATE?sizeof(broker_vdm_update_values):sizeof(broker_vdm_get_values);
        expected[6]=expected[7]=op==BROKER_VDM_GET_NEXT?7:0;
        if (op==BROKER_VDM_CHECK) {
            original.u.CheckVDM.iTask=1; original.u.CheckVDM.BinaryType=2;
            original.u.CheckVDM.CodePage=3; original.u.CheckVDM.dwCreationFlags=4;
            original.u.CheckVDM.CurDrive=5; original.u.CheckVDM.VDMState=6;
        } else if (op==BROKER_VDM_UPDATE) {
            original.u.UpdateVDMEntry.iTask=1; original.u.UpdateVDMEntry.BinaryType=2;
            original.u.UpdateVDMEntry.EntryIndex=3; original.u.UpdateVDMEntry.VDMCreationState=4;
        } else {
            original.u.GetNextVDMCommand.iTask=1; original.u.GetNextVDMCommand.CodePage=2;
            original.u.GetNextVDMCommand.dwCreationFlags=3; original.u.GetNextVDMCommand.ExitCode=4;
            original.u.GetNextVDMCommand.CurrentDrive=5; original.u.GetNextVDMCommand.VDMState=6;
            original.u.GetNextVDMCommand.fComingFromBat=7;
        }
        if (!scalar_roundtrip(&original,op) || !OpenNtBaseEncodeValues(&original,op,values,size) ||
            memcmp(values,expected,size)) return FALSE;
        for (i=0;i<size;++i) {
            target=original;
            if (OpenNtBaseDecodeValues(values,i,op,&target) || memcmp(&target,&original,sizeof(target))) return FALSE;
        }
        /* Each narrowing field independently rejects overflow, without
         * changing any preceding scalar, pointer or resource field. */
        for (i=op==BROKER_VDM_UPDATE?2:4;i<(op==BROKER_VDM_CHECK?6:size/4);++i) {
            uint32_t saved=values[i];
            values[i]=(op==BROKER_VDM_GET_NEXT && i==6)?0x100u:0x10000u;
            target=original;
            if (OpenNtBaseDecodeValues(values,size,op,&target) || memcmp(&target,&original,sizeof(target))) return FALSE;
            values[i]=saved;
        }
    }
    target=original;
    return !OpenNtBaseDecodeValues(values,28,0,&target) && !memcmp(&target,&original,sizeof(target));
}

static BOOL command_negatives(void *payload,uint32_t bytes,const BASE_API_MSG *original)
{
    BASE_API_MSG copy;
    STARTUPINFOA startup, saved;
    uint32_t cut,id,invalid=2,old;
    unsigned char *presence=(unsigned char *)payload+sizeof(broker_vdm_message_header)+sizeof(broker_vdm_check_values);
    memset(&saved,0xa5,sizeof(saved));
    for (cut=0;cut<=bytes;++cut) {
        copy=*original; startup=saved; id=0xabcdu;
        if (OpenNtBaseDecodeCheckCommand(payload,cut,cut==bytes?2:1,&copy,&startup,&id) ||
            memcmp(&copy,original,sizeof(copy)) || memcmp(&startup,&saved,sizeof(saved)) || id!=0xabcdu) return FALSE;
    }
    memcpy(&old,presence,sizeof(old)); memcpy(presence,&invalid,sizeof(invalid));
    copy=*original; startup=saved; id=0xabcdu;
    invalid=OpenNtBaseDecodeCheckCommand(payload,bytes,1,&copy,&startup,&id);
    memcpy(presence,&old,sizeof(old));
    return !invalid && !memcmp(&copy,original,sizeof(copy)) &&
        !memcmp(&startup,&saved,sizeof(saved)) && id==0xabcdu;
}

/* Only this in-process client fixture receives raw XP CSR numbers. */
static uint32_t fixture_operation(CSR_API_NUMBER number)
{
    switch (number) {
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepCheckVDM): return BROKER_VDM_CHECK;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepUpdateVDMEntry): return BROKER_VDM_UPDATE;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepGetNextVDMCommand): return BROKER_VDM_GET_NEXT;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepExitVDM): return BROKER_VDM_EXIT;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepIsFirstVDM): return BROKER_VDM_IS_FIRST;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepGetVDMExitCode): return BROKER_VDM_EXIT_CODE;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepSetReenterCount): return BROKER_VDM_REENTER;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepSetVDMCurDirs): return BROKER_VDM_SET_DIRECTORIES;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepGetVDMCurDirs): return BROKER_VDM_GET_DIRECTORIES;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepBatNotification): return BROKER_VDM_BAT;
    case CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepRegisterWowExec): return BROKER_VDM_WOWEXEC;
    default: return 0;
    }
}

NTSTATUS NTAPI NtvdmBaseClientCallServer(PCSR_API_MSG message, void *capture,
    CSR_API_NUMBER number, ULONG length)
{
    const uint32_t operation=fixture_operation(number);
    NTSTATUS result;
    STARTUPINFOA decoded;
    LPSTARTUPINFOA savedStartup=NULL;
    BASE_CHECKVDM_MSG savedCheck={0};
    void *payload=NULL;
    uint32_t payloadBytes,requestId;
    BASE_GET_NEXT_VDM_COMMAND_MSG savedGet={0};
    OPENNT_BASE_GET_COMMAND getCommand={0};
    unsigned char getRequest[112+16*BROKER_VDM_PAYLOAD_FIELDS];
    if (deniedWait && operation==BROKER_VDM_GET_NEXT) {
        if (capture) return STATUS_INVALID_PARAMETER;
        ((PBASE_API_MSG)message)->u.GetNextVDMCommand.WaitObjectForVDM=deniedWait;
        return STATUS_SUCCESS;
    }
    if(operation==BROKER_VDM_GET_NEXT)message->u.GetNextVDMCommand.ConsoleHandle=local_console;
    if(operation==BROKER_VDM_WOWEXEC)message->u.RegisterWowExec.ConsoleHandle=local_console;
    if(operation==BROKER_VDM_REENTER)message->u.SetReenterCount.ConsoleHandle=local_console;
    if (!scalar_negatives()) return STATUS_INVALID_PARAMETER;
    if (operation==BROKER_VDM_UPDATE) {
        unsigned char update[48];
        if (!OpenNtBaseEncodeUpdateCommand((PBASE_API_MSG)message,3,1,update,sizeof(update),&payloadBytes) ||
            !OpenNtBaseDecodeUpdateCommand(update,payloadBytes,1,(PBASE_API_MSG)message,&requestId) || requestId!=3)
            return STATUS_INVALID_PARAMETER;
    }
    if (operation==BROKER_VDM_CHECK) ++launchCalls;
    if (enqueueGate && operation==BROKER_VDM_GET_NEXT) {
        PBASE_GET_NEXT_VDM_COMMAND_MSG packet = &((PBASE_API_MSG)message)->u.GetNextVDMCommand;
        ++retryCalls;
        if (retryCalls == 2) retryExit = packet->ExitCode;
    }
    if (operation==BROKER_VDM_CHECK) {
        PBASE_CHECKVDM_MSG packet=&((PBASE_API_MSG)message)->u.CheckVDM;
        savedCheck=*packet;
        if (!OpenNtBaseEncodeCheckCommand((PBASE_API_MSG)message,1,1,NULL,0,&payloadBytes)) return STATUS_INVALID_PARAMETER;
        payload=HeapAlloc(GetProcessHeap(),0,payloadBytes);
        if (!payload) return STATUS_NO_MEMORY;
        if (!OpenNtBaseEncodeCheckCommand((PBASE_API_MSG)message,1,1,payload,payloadBytes,&payloadBytes)) {
            HeapFree(GetProcessHeap(),0,payload); return STATUS_INVALID_PARAMETER;
        }
        if (!command_negatives(payload,payloadBytes,(PBASE_API_MSG)message)) {
            HeapFree(GetProcessHeap(),0,payload); return STATUS_INVALID_PARAMETER;
        }
        savedStartup=packet->StartupInfo;
        if (!OpenNtBaseDecodeCheckCommand(payload,payloadBytes,1,(PBASE_API_MSG)message,&decoded,&requestId) || requestId!=1) {
            *packet=savedCheck; HeapFree(GetProcessHeap(),0,payload); return STATUS_INVALID_PARAMETER;
        }
    }
    if (operation==BROKER_VDM_GET_NEXT) {
        PBASE_GET_NEXT_VDM_COMMAND_MSG packet=&((PBASE_API_MSG)message)->u.GetNextVDMCommand;
        savedGet=*packet;
        if (!OpenNtBaseEncodeGetCommand((PBASE_API_MSG)message,2,1,getRequest,sizeof(getRequest),&payloadBytes)) return STATUS_INVALID_PARAMETER;
        if (OpenNtBasePrepareGetCommand(getRequest,payloadBytes,1,(PBASE_API_MSG)message,&getCommand)) return STATUS_NO_MEMORY;
    }
    const OPENNT_BASE_RESOURCE_BINDING *previous=OpenNtBaseBindResources(
        operation==BROKER_VDM_GET_NEXT?&worker_scope.binding:&parent_scope.binding);
    result = OpenNtBaseDispatchOperation(message,operation,length);
    OpenNtBaseBindResources(previous);
    if (operation==BROKER_VDM_UPDATE) {
        unsigned char wire[32];
        uint32_t size,cut;
        BASE_API_MSG original=*(PBASE_API_MSG)message,copy;
        if (!OpenNtBaseEncodeUpdateReply(&original,3,1,wire,sizeof(wire),&size) || size!=sizeof(wire))
            return STATUS_INVALID_PARAMETER;
        for (cut=0;cut<sizeof(wire);++cut) {
            copy=original;
            if (OpenNtBaseApplyUpdateReply(wire,cut,1,3,&copy) || memcmp(&copy,&original,sizeof(copy)))
                return STATUS_INVALID_PARAMETER;
        }
        copy=original;
        if (OpenNtBaseApplyUpdateReply(wire,size,2,3,&copy) || OpenNtBaseApplyUpdateReply(wire,size,1,4,&copy) ||
            memcmp(&copy,&original,sizeof(copy))) return STATUS_INVALID_PARAMETER;
        copy.ReturnValue=~original.ReturnValue;
        if (!OpenNtBaseApplyUpdateReply(wire,size,1,3,&copy) || memcmp(&copy,&original,sizeof(copy)))
            return STATUS_INVALID_PARAMETER;
        *(PBASE_API_MSG)message=copy;
    }
    if (!scalar_roundtrip((PBASE_API_MSG)message,operation)) result=STATUS_INVALID_PARAMETER;
    if (operation==BROKER_VDM_GET_NEXT) {
        PBASE_GET_NEXT_VDM_COMMAND_MSG response=&((PBASE_API_MSG)message)->u.GetNextVDMCommand;
        uint64_t direct;
        BOOL prepared=OpenNtBaseFinishGetCommand((PBASE_API_MSG)message,&getCommand);
#define RESTORE_GET(p,n) response->p=savedGet.p; response->n=savedGet.n;
        RESTORE_GET(CmdLine,CmdLen) RESTORE_GET(AppName,AppLen)
        RESTORE_GET(PifFile,PifLen) RESTORE_GET(CurDirectory,CurDirectoryLen)
        RESTORE_GET(Env,EnvLen) RESTORE_GET(Desktop,DesktopLen)
        RESTORE_GET(Title,TitleLen) RESTORE_GET(Reserved,ReservedLen)
#undef RESTORE_GET
        response->StartupInfo=savedGet.StartupInfo;
        if (!prepared || OpenNtBaseApplyGetCommand(getCommand.reply,getCommand.reply_bytes,2,2,(PBASE_API_MSG)message,&direct) ||
            OpenNtBaseApplyGetCommand(getCommand.reply,getCommand.reply_bytes,1,3,(PBASE_API_MSG)message,&direct) ||
            !OpenNtBaseApplyGetCommand(getCommand.reply,getCommand.reply_bytes,1,2,(PBASE_API_MSG)message,&direct)) result=STATUS_INVALID_PARAMETER;
        OpenNtBaseReleaseGetCommand(&getCommand);
    }
    if (operation==BROKER_VDM_CHECK) {
        PBASE_CHECKVDM_MSG packet=&((PBASE_API_MSG)message)->u.CheckVDM;
        packet->StartupInfo=savedStartup;
        packet->CmdLine=savedCheck.CmdLine; packet->AppName=savedCheck.AppName;
        packet->PifFile=savedCheck.PifFile; packet->CurDirectory=savedCheck.CurDirectory;
        packet->Env=savedCheck.Env; packet->Desktop=savedCheck.Desktop;
        packet->Title=savedCheck.Title; packet->Reserved=savedCheck.Reserved;
        {
            unsigned char wire[40];
            uint32_t size,cut;
            BASE_API_MSG original=*(PBASE_API_MSG)message,copy;
            if (!OpenNtBaseEncodeCheckReply(&original,1,1,wire,sizeof(wire),&size) || size!=sizeof(wire))
                result=STATUS_INVALID_PARAMETER;
            else {
                for (cut=0;cut<sizeof(wire);++cut) {
                    copy=original;
                    if (OpenNtBaseApplyCheckReply(wire,cut,1,1,&copy) || memcmp(&copy,&original,sizeof(copy)))
                        result=STATUS_INVALID_PARAMETER;
                }
                copy=original;
                if (OpenNtBaseApplyCheckReply(wire,size,2,1,&copy) ||
                    OpenNtBaseApplyCheckReply(wire,size,1,2,&copy) || memcmp(&copy,&original,sizeof(copy)))
                    result=STATUS_INVALID_PARAMETER;
                if (NT_SUCCESS((NTSTATUS)original.ReturnValue)) {
                    copy.u.CheckVDM.iTask=0xdeadbeef;copy.u.CheckVDM.VDMState=0xffff;
                }
                if (!OpenNtBaseApplyCheckReply(wire,size,1,1,&copy) || memcmp(&copy,&original,sizeof(copy)))
                    result=STATUS_INVALID_PARAMETER;
                else *(PBASE_API_MSG)message=copy;
            }
        }
        HeapFree(GetProcessHeap(),0,payload);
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
static DWORD WINAPI enqueue_after_wait(LPVOID unused)
{
    BASE_API_MSG message = {0};
    STARTUPINFOA startup = {sizeof(startup)};
    char command[] = "NEXT.COM\r\n";
    (void)unused;
    CSR_THREAD localThread = thread;
    if (OpenNtBaseServerRequestThread()!=NULL) return 3;
    if (WaitForSingleObject(enqueueGate,5000) != WAIT_OBJECT_0) return 2;
    if(OpenNtBaseBindResources(&parent_scope.binding))return 8;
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
    CHECK(OpenNtBaseInitializeProcessRegistry(&processRegistry,&BaseProcessProvider));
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
static int check_update_envelopes(void)
{
    BASE_API_MSG input={0},target={0},saved;
    STARTUPINFOA startup={0};
    unsigned char check[256],update[48];
    uint32_t size,id,cut,index;
    broker_vdm_check_values checkValues;
    broker_vdm_update_values updateValues;
    input.u.CheckVDM.CmdLine="X.COM"; input.u.CheckVDM.CmdLen=6;
    input.u.CheckVDM.iTask=0xccccccccu; input.u.CheckVDM.VDMState=0xcccc;
    CHECK(OpenNtBaseEncodeCheckCommand(&input,1,1,NULL,0,&size));
    CHECK(size<=sizeof(check));
    memset(check,0xa5,sizeof(check));
    for(cut=0;cut<size;++cut) {
        uint32_t needed=0;
        CHECK(!OpenNtBaseEncodeCheckCommand(&input,1,1,check,cut,&needed));
        CHECK(needed==size);
    }
    for(index=0;index<sizeof(check);++index)CHECK(check[index]==0xa5);
    CHECK(OpenNtBaseEncodeCheckCommand(&input,1,1,check,sizeof(check),&size));
    memcpy(&checkValues,check+32,sizeof(checkValues));
    CHECK(!checkValues.task && !checkValues.state);
    CHECK(OpenNtBaseDecodeCheckCommand(check,size,1,&target,&startup,&id));
    CHECK(!target.u.CheckVDM.iTask && !target.u.CheckVDM.VDMState);
    for(index=UPDATE_VDM_UNDO_CREATION;index<=UPDATE_VDM_HOOKED_CTRLC;++index) {
        memset(&input,0,sizeof(input)); memset(&target,0,sizeof(target));
        input.u.UpdateVDMEntry.EntryIndex=(WORD)index;
        input.u.UpdateVDMEntry.iTask=42;
        input.u.UpdateVDMEntry.BinaryType=BINARY_TYPE_DOS;
        input.u.UpdateVDMEntry.VDMCreationState=VDM_PARTIALLY_CREATED;
        target.u.UpdateVDMEntry.VDMProcessHandle=(HANDLE)0x1234;
        target.u.UpdateVDMEntry.WaitObjectForParent=(HANDLE)0x5678;
        saved=target;
        memset(update,0xa5,sizeof(update));
        CHECK(!OpenNtBaseEncodeUpdateCommand(&input,8,9,update,sizeof(update)-1,&size) && size==sizeof(update));
        for (cut=0;cut<sizeof(update);++cut) CHECK(update[cut]==0xa5);
        CHECK(OpenNtBaseEncodeUpdateCommand(&input,8,9,update,sizeof(update),&size) && size==sizeof(update));
        memcpy(&updateValues,update+32,sizeof(updateValues));
        CHECK(updateValues.task==42 && updateValues.entry==index &&
            updateValues.creation_state==(index==UPDATE_VDM_UNDO_CREATION?(ULONG)VDM_PARTIALLY_CREATED:0));
        for(cut=0;cut<size;++cut) {
            id=99;
            CHECK(!OpenNtBaseDecodeUpdateCommand(update,cut,9,&target,&id));
            CHECK(id==99 && !memcmp(&target,&saved,sizeof(saved)));
        }
        CHECK(OpenNtBaseDecodeUpdateCommand(update,size,9,&target,&id) && id==8);
        CHECK(target.u.UpdateVDMEntry.VDMProcessHandle==(HANDLE)0x1234 &&
            target.u.UpdateVDMEntry.WaitObjectForParent==(HANDLE)0x5678);
    }
    puts("PASS: Check output-only fields omitted; Update original scalar inputs composed without resource values");
    return 0;
}

static int get_request_envelope(void)
{
    BASE_API_MSG input={0},decodedInput={0},untouched={0};
    OPENNT_BASE_GET_COMMAND state={0};
    unsigned char packet[112+16*BROKER_VDM_PAYLOAD_FIELDS],shortBuffer[sizeof(packet)];
    broker_vdm_get_values values;
    uint32_t bytes,cut;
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
    memset(shortBuffer,0xa5,sizeof(shortBuffer));
    CHECK(!OpenNtBaseEncodeGetCommand(&input,4,7,shortBuffer,sizeof(shortBuffer)-1,&bytes) && bytes==sizeof(packet));
    for (cut=0;cut<sizeof(shortBuffer);++cut) CHECK(shortBuffer[cut]==0xa5);
    CHECK(OpenNtBaseEncodeGetCommand(&input,4,7,packet,sizeof(packet),&bytes));
    memcpy(&values,packet+sizeof(broker_vdm_message_header),sizeof(values));
    CHECK(values.task==0 && values.code_page==0 && values.drive==0 && values.creation_flags==0 && values.from_bat==0);
    CHECK(values.state==ASKING_FOR_FIRST_COMMAND && values.exit_code==37 &&
        values.standard_mask==0);
    for (cut=0;cut<bytes;++cut) {
        CHECK(OpenNtBasePrepareGetCommand(packet,cut,7,&decodedInput,&state)==ERROR_INVALID_PARAMETER);
        CHECK(!memcmp(&decodedInput,&untouched,sizeof(untouched)) && !state.reply && !state.reply_bytes);
    }
    {
        const uint32_t invalid[]={2,0x10000,1,1};
        unsigned char malformed[sizeof(packet)+1];
        broker_vdm_message_header header;
        for (cut=0;cut<sizeof(broker_vdm_startup);++cut) {
            memcpy(malformed,packet,bytes);
            malformed[sizeof(header)+sizeof(values)+cut]^=1;
            CHECK(OpenNtBasePrepareGetCommand(malformed,bytes,7,&decodedInput,&state)==ERROR_INVALID_PARAMETER);
            CHECK(!memcmp(&decodedInput,&untouched,sizeof(untouched)) && !state.reply && !state.reply_bytes);
        }
        for (cut=0;cut<4;++cut) {
            memcpy(malformed,packet,bytes);
            memcpy(malformed+112+cut*sizeof(uint32_t),&invalid[cut],sizeof(uint32_t));
            CHECK(OpenNtBasePrepareGetCommand(malformed,bytes,7,&decodedInput,&state)==ERROR_INVALID_PARAMETER);
        }
        memcpy(malformed,packet,bytes);
        memcpy(&header,packet,sizeof(header));
        ++header.bytes; ++header.payload_bytes;
        memcpy(malformed,&header,sizeof(header)); malformed[bytes]=0;
        CHECK(OpenNtBasePrepareGetCommand(malformed,bytes+1,7,&decodedInput,&state)==ERROR_INVALID_PARAMETER);
        CHECK(!memcmp(&decodedInput,&untouched,sizeof(untouched)) && !state.reply && !state.reply_bytes);
    }
    CHECK(OpenNtBasePrepareGetCommand(packet,bytes,8,&decodedInput,&state)==ERROR_INVALID_PARAMETER);
    CHECK(!OpenNtBasePrepareGetCommand(packet,bytes,7,&decodedInput,&state));
    CHECK(decodedInput.u.GetNextVDMCommand.StartupInfo==&state.startup);
    CHECK(state.startup.cb==sizeof(state.startup) && state.startup.dwFlags==0 && state.startup.lpReserved==NULL);
    memset(&decodedInput,0,sizeof(decodedInput));
    OpenNtBaseReleaseGetCommand(&state); OpenNtBaseReleaseGetCommand(&state);
    CHECK(!state.reply && !state.reply_bytes);
    puts("PASS: GetNext envelope excludes uninitialized output fields, validates truncation/generation and preallocates reply");
    return 0;
}

static int get_reply_capacity(void)
{
    BASE_API_MSG input={0},decoded={0},saved={0};
    OPENNT_BASE_GET_COMMAND state={0};
    BASE_GET_NEXT_VDM_COMMAND_MSG *packet=&input.u.GetNextVDMCommand;
    BASE_GET_NEXT_VDM_COMMAND_MSG *result=&decoded.u.GetNextVDMCommand;
    unsigned char wire[241];
    broker_vdm_payload_span span;
    uint32_t bytes,i;
    packet->StartupInfo=(LPSTARTUPINFOA)1;
    packet->Env=(PCHAR)1;
    for (i=0;i<2;++i) {
        packet->EnvLen=UINT32_MAX-i*128;
        CHECK(OpenNtBaseEncodeGetCommand(&input,4,7,wire+1,240,&bytes));
        CHECK(OpenNtBasePrepareGetCommand(wire+1,bytes,7,&decoded,&state)==ERROR_ARITHMETIC_OVERFLOW);
        CHECK(!memcmp(&decoded,&saved,sizeof(saved)) && !state.reply && !state.reply_bytes);
    }
    packet->EnvLen=0;
    packet->CmdLine=(PCHAR)1; packet->CmdLen=4;
    CHECK(OpenNtBaseEncodeGetCommand(&input,4,7,wire+1,240,&bytes) && bytes==240);
    CHECK(!OpenNtBasePrepareGetCommand(wire+1,bytes,7,&decoded,&state));
    CHECK(state.reply_bytes==244 && result->CmdLine==(PCHAR)state.reply+240);
    CHECK(result->CmdLen==4 && !memcmp(result->CmdLine,"\0\0\0\0",4));
    CHECK(result->Env && !result->EnvLen);
    CHECK(OpenNtBasePrepareGetCommand(wire+1,bytes,7,&decoded,&state)==ERROR_INVALID_PARAMETER);
    result->CmdLine[0]='A'; result->CmdLen=100;
    CHECK(OpenNtBaseFinishGetCommand(&decoded,&state));
    CHECK(broker_vdm_payload_validate((PCHAR)state.reply+112,132));
    memcpy(&span,(PCHAR)state.reply+112,sizeof(span));
    CHECK(span.length==100 && span.data_bytes==4 && *((PCHAR)state.reply+240)=='A');
    memset(&decoded,0,sizeof(decoded));
    OpenNtBaseReleaseGetCommand(&state); OpenNtBaseReleaseGetCommand(&state);
    CHECK(!state.reply && !state.reply_bytes);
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
    CHECK(OpenNtBaseInitializeInteractiveScope(&interactive));
    wrong=interactive;++wrong.luid.LowPart;
    if(wow){
        CHECK(!BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,&launch));
        CHECK(GetLastError()==ERROR_ACCESS_DENIED);
        CHECK(!OpenNtBaseBindInteractiveScope(&wrong));
        CHECK(!BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,&launch));
        CHECK(GetLastError()==ERROR_ACCESS_DENIED && !BaseSrvFindSharedWowBySequence(0));
        CHECK(OpenNtBaseBindInteractiveScope(&interactive)==&wrong);
    }
    launcher_current()->ProcessParameters->ConsoleHandle=local_console;
    ULONG before=launchCalls;
    CHECK(!BaseCheckVDM(kind,app,line,directory,NULL,&m,&task,0,&launch));
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER && launchCalls==before);
    if(!wow){
        launch.dwFlags=STARTF_USEHOTKEY;
        launch.lpReserved=L"test reserved";
        launch.hStdInput=(HANDLE)42;
    }
    CHECK(BaseCheckVDM(kind,app,line,directory,&env,&m,&task,0,&launch));
    CHECK(m.u.CheckVDM.VDMState==VDM_NOT_PRESENT);
    PVDMINFO pending=wow?BaseSrvFindSharedWowBySequence(0)->pWOWRecord->lpVDMInfo:DOSHead->DOSRecord->lpVDMInfo;
    CHECK(pending && !strcmp(pending->AppName,image));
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
    CHECK(!NtvdmBaseClientCallServer(&m,NULL,CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,BasepUpdateVDMEntry),sizeof(m.u.UpdateVDMEntry)));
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
    client.AppName=output;client.AppLen=1;
    client.CmdLine=command;client.CmdSize=sizeof(command);
    CHECK(!GetNextVDMCommand(&client));
    CHECK(GetLastError()==ERROR_INVALID_PARAMETER && client.AppLen==strlen(image)+1);
    client.AppLen=sizeof(output);client.CmdSize=sizeof(command);
    CHECK(GetNextVDMCommand(&client) && !strcmp(output,image));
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
    OpenNtBaseInitializeResourceScope(&parent_scope,GetCurrentProcess(),&streams,1,BROKER_VDM_PARENT_WAIT,&next_wait);
    OpenNtBaseInitializeResourceScope(&worker_scope,GetCurrentProcess(),&streams,1,BROKER_VDM_WORKER_WAIT,&next_wait);
    parent_scope.resident=parent_scope.reservation=(OPENNT_BASE_RECEIPT_ROUTE){&stream_lock,&incoming};
    CHECK(!OpenNtBaseBindResources(&parent_scope.binding));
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
    CHECK(!check_update_envelopes());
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
        broker_vdm_payload_input fields[BROKER_VDM_PAYLOAD_FIELDS]={0};
        BASE_CHECKVDM_MSG message={0},saved;
        char commandText[2]={'X',0},emptyEnv[1]={0},badEnv[2]={'A',0};
        unsigned char wire[256]; uint32_t bytes;
        fields[0].present=1; fields[0].length=2; fields[0].data_bytes=2; fields[0].data=commandText;
        fields[4].present=1; fields[4].length=1; fields[4].data_bytes=1; fields[4].data=emptyEnv;
        CHECK(broker_vdm_payload_encode(fields,wire,sizeof(wire),&bytes));
        CHECK(OpenNtBaseDecodeCheckPayload(wire,bytes,&message));
        CHECK(message.EnvLen==1 && message.Env[0]==0 && !strcmp(message.CmdLine,"X"));
        memset(&message,0xa5,sizeof(message)); saved=message;
        commandText[1]='Y';
        CHECK(broker_vdm_payload_encode(fields,wire,sizeof(wire),&bytes));
        CHECK(!OpenNtBaseDecodeCheckPayload(wire,bytes,&message) && !memcmp(&message,&saved,sizeof(message)));
        commandText[1]=0; fields[4].length=2; fields[4].data_bytes=2; fields[4].data=badEnv;
        CHECK(broker_vdm_payload_encode(fields,wire,sizeof(wire),&bytes));
        CHECK(!OpenNtBaseDecodeCheckPayload(wire,bytes,&message) && !memcmp(&message,&saved,sizeof(message)));
        fields[4].length=1; fields[4].data_bytes=1; fields[4].data=emptyEnv;
        fields[0].length=0; fields[0].data_bytes=0;
        CHECK(broker_vdm_payload_encode(fields,wire,sizeof(wire),&bytes));
        CHECK(!OpenNtBaseDecodeCheckPayload(wire,bytes,&message));
        fields[0].present=0;
        CHECK(broker_vdm_payload_encode(fields,wire,sizeof(wire),&bytes));
        CHECK(!OpenNtBaseDecodeCheckPayload(wire,bytes,&message));
        puts("PASS: CheckVDM rejects unterminated text/environment and empty present buffers; original single-NUL empty environment accepted");
    }
    CHECK(!get_reply_capacity());
    {
        broker_vdm_payload_input fields[BROKER_VDM_PAYLOAD_FIELDS]={0};
        BASE_CHECKVDM_MSG decoded,saved;
        uint32_t bytes;
        void *large=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,65536);
        void *wire;
        CHECK(large!=NULL);
        fields[0].present=1; fields[0].length=65536; fields[0].data_bytes=65536; fields[0].data=large;
        CHECK(broker_vdm_payload_encode(fields,NULL,0,&bytes));
        wire=HeapAlloc(GetProcessHeap(),0,bytes); CHECK(wire!=NULL);
        CHECK(broker_vdm_payload_encode(fields,wire,bytes,&bytes));
        memset(&decoded,0xa5,sizeof(decoded)); saved=decoded;
        CHECK(!OpenNtBaseDecodeCheckPayload(wire,bytes,&decoded));
        CHECK(!memcmp(&decoded,&saved,sizeof(saved)));
        fields[0].length=10; fields[0].data_bytes=0;
        CHECK(broker_vdm_payload_encode(fields,wire,bytes,&bytes));
        CHECK(!OpenNtBaseDecodeCheckPayload(wire,bytes,&decoded));
        CHECK(!memcmp(&decoded,&saved,sizeof(saved)));
        CHECK(HeapFree(GetProcessHeap(),0,wire) && HeapFree(GetProcessHeap(),0,large));
        puts("PASS: native CheckVDM payload rejects USHORT overflow and capacity-only input without mutation");
    }
    {
        STARTUPINFOA original,decoded,saved;
        broker_vdm_startup wire;
        memset(&original,0xa5,sizeof(original));
        original.dwX=1; original.dwY=2; original.dwXSize=3; original.dwYSize=4;
        original.dwXCountChars=5; original.dwYCountChars=6;
        original.dwFillAttribute=7; original.dwFlags=8; original.wShowWindow=0xffff;
        OpenNtBaseEncodeStartup(&original,&wire);
        CHECK(OpenNtBaseDecodeStartup(&wire,&decoded));
        CHECK(decoded.cb==sizeof(decoded) && decoded.dwX==1 && decoded.dwY==2);
        CHECK(decoded.dwXSize==3 && decoded.dwYSize==4 && decoded.dwXCountChars==5 && decoded.dwYCountChars==6);
        CHECK(decoded.dwFillAttribute==7 && decoded.dwFlags==8 && decoded.wShowWindow==0xffff);
        CHECK(!decoded.lpReserved && !decoded.lpDesktop && !decoded.lpTitle && !decoded.lpReserved2 && !decoded.cbReserved2);
        CHECK(!decoded.hStdInput && !decoded.hStdOutput && !decoded.hStdError);
        saved=decoded; wire.show=0x10000;
        CHECK(!OpenNtBaseDecodeStartup(&wire,&decoded) && !memcmp(&saved,&decoded,sizeof(saved)));
        OpenNtBaseEncodeStartup(NULL,&wire);
        CHECK(!wire.present && OpenNtBaseDecodeStartup(&wire,&decoded) && decoded.cb==0);
        wire.flags=1;
        CHECK(!OpenNtBaseDecodeStartup(&wire,&decoded));
        wire.flags=0; wire.present=2;
        CHECK(!OpenNtBaseDecodeStartup(&wire,&decoded));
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
        CHECK(OpenNtBaseDispatchOperation((PCSR_API_MSG)&m,CSR_MAKE_API_NUMBER(BASESRV_SERVERDLL_INDEX,0),0)==STATUS_INVALID_PARAMETER);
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
    CHECK(OpenNtBaseBindResources(NULL)==&parent_scope.binding);
    CHECK(OpenNtBaseBindServerRequestThread(NULL)==&thread);
    broker_vdm_receipts_drain(&streams);
    broker_vdm_receipts_drain(&incoming);
    DeleteCriticalSection(&stream_lock);
    CHECK(!registry_finish());
    puts("PASS: original first-VDM, record/command/directory capacity, dispatch/completion, parent/worker events, reentry, empty-WOW, cleanup");
    return 0;
}
