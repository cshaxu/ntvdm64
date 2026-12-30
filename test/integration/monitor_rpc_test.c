/* Product-level management RPC fixture.  It starts the sibling BaseSrv,
 * exercises the same authenticated, connection-less wire calls used by
 * DTASKMGR, then terminates only that fixture-owned server. */
#include "common/base-srv/scope_interface.h"
#include <windows.h>
#include "compat/base/process_path_interface.h"
#include <rpc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "service.h"
#include "../support/rpc_async_test.h"
#include "ntsrv-exe/transport/rpc_security.h"
#include "common/protocol/version_interface.h"
#include "common/codec/native_launch_interface.h"
#include "common/rpc/management_interface.h"
#include "common/rpc/connection_interface.h"
#include "common/protocol/management_interface.h"
#include <rpcasync.h>
#include "common/rpc/call_interface.h"

#define CHECK(value) do { if (!(value)) { fprintf(stderr,"FAIL %d: %lu\n",__LINE__,(unsigned long)GetLastError()); return 1; } } while (0)


static const unsigned char version[APP_VERSION_BYTES]=APP_VERSION;
/* Real async wire negative, deliberately allowing version mutation. Normal
 * publication uses the production common bounded client, not this fixture. */
static DWORD observation_call(RPC_BINDING_HANDLE binding,HANDLE reporter,ULONG protocol,
    HANDLE child,DWORD flags)
{
    RPC_ASYNC_STATE async;DWORD error;
    error=lib_win32_rpc_begin_async(&async);if(error)return error;
    RpcTryExcept {
        Client_ObserveNativeCreationAsync(&async,binding,reporter,protocol,
            (unsigned char *)version,child,flags);
    }
    RpcExcept(1) {error=RpcExceptionCode();}
    RpcEndExcept
    return lib_win32_rpc_end_async(&async,error,NULL,10000);
}

static DWORD dos_observation_call(RPC_BINDING_HANDLE binding,VDM_CONNECTION connection,
    HANDLE process,DWORD generation,DWORD protocol)
{
    RPC_ASYNC_STATE async;common_dos_observation fact={0};DWORD error;
    fact.event=1;fact.occurrence=1;fact.direct=1;fact.psp=0x100;
    error=lib_win32_rpc_begin_async(&async);if(error)return error;
    RpcTryExcept {
        Client_ObserveDosEventAsync(&async,binding,connection,process,generation,protocol,
            (unsigned char *)version,&fact,0);
    }
    RpcExcept(1){error=RpcExceptionCode();}
    RpcEndExcept
    return lib_win32_rpc_end_async(&async,error,NULL,10000);
}

static void json_string(const WCHAR *value)
{
    const WCHAR *p;
    putwchar(L'"');
    for(p=value;*p;++p) {
        if(*p==L'"' || *p==L'\\')putwchar(L'\\');
        if(*p<32)wprintf(L"\\u%04x",(unsigned)*p);
        else putwchar(*p);
    }
    putwchar(L'"');
}
static void json_key(const DTASKMGR_KEY *key)
{
    wprintf(L"\"%016llx:%lu:%lu:%016llx\"",key->instance,
        key->category,key->generation,key->object);
}
static void json_snapshot(const DTASKMGR_WORKER *rows,ULONG count)
{
    ULONG i;
    putwchar(L'[');
    for(i=0;i<count;++i) {
        if(i)putwchar(L',');
        wprintf(L"{\"key\":");json_key(&rows[i].key);
        wprintf(L",\"parent\":");json_key(&rows[i].parent);
        wprintf(L",\"category\":%lu,\"pid\":%lu,\"kind\":%lu,\"depth\":%lu,\"actions\":%lu,\"state\":%lu,\"stack\":%lu,\"image\":",
            rows[i].key.category,rows[i].process_id,rows[i].kind,rows[i].depth,
            rows[i].actions,rows[i].display_state,rows[i].stack_depth);
        json_string(rows[i].image);putwchar(L'}');
    }
    wprintf(L"]\n");
}

static RPC_BINDING_HANDLE bind_server(const common_base_srv_broker_rpc_scope *scope)
{
    RPC_WSTR text=NULL;
    RPC_BINDING_HANDLE binding=NULL;
    RPC_STATUS status;
    status=RpcStringBindingComposeW(NULL,(RPC_WSTR)L"ncalrpc",NULL,(RPC_WSTR)scope->endpoint,NULL,&text);
    if (status==RPC_S_OK) status=RpcBindingFromStringBindingW(text,&binding);
    if (text) RpcStringFreeW(&text);
    if (status==RPC_S_OK) status=RpcBindingSetAuthInfoW(binding,NULL,
        RPC_C_AUTHN_LEVEL_PKT_PRIVACY,RPC_C_AUTHN_WINNT,NULL,RPC_C_AUTHZ_NONE);
    if (status!=RPC_S_OK) { if (binding) RpcBindingFree(&binding); SetLastError(status); return NULL; }
    return binding;
}

/* Exercise the production inner launcher, not a substitute role detector.
 * This is native launch/result evidence; no hidden backend or DOS is claimed. */
static int inner_launcher(HANDLE frontend,HANDLE execution,DWORD flags,DWORD expected)
{
    STARTUPINFOW startup={sizeof(startup)};
    PROCESS_INFORMATION child={0};
    HANDLE inherited_frontend=NULL,inherited_execution=NULL;
    WCHAR executable[MAX_PATH],cmd[MAX_PATH],command[1024],text[32];
    DWORD result,wait;
    CHECK(DuplicateHandle(GetCurrentProcess(),frontend,GetCurrentProcess(),
        &inherited_frontend,SYNCHRONIZE,TRUE,0));
    CHECK(DuplicateHandle(GetCurrentProcess(),execution,GetCurrentProcess(),
        &inherited_execution,SYNCHRONIZE,TRUE,0));
    swprintf_s(text,32,L"%llx",(unsigned long long)(ULONG_PTR)inherited_frontend);
    CHECK(SetEnvironmentVariableW(L"NTVDM_FRONTEND_CAPABILITY",text));
    swprintf_s(text,32,L"%llx",(unsigned long long)(ULONG_PTR)inherited_execution);
    CHECK(SetEnvironmentVariableW(L"NTVDM_EXECUTION_CONSOLE",text));
    CHECK(!compat_base_image_path("run16.exe",executable));
    CHECK(GetEnvironmentVariableW(L"COMSPEC",cmd,MAX_PATH));
    CHECK(swprintf_s(command,1024,L"\"%ls\" --id=%lu \"%ls\" /d /c exit /b 37",executable,common_base_srv_broker_run16_id,cmd)>0);
    CHECK(CreateProcessW(executable,command,NULL,NULL,TRUE,flags,NULL,NULL,&startup,&child));
    CloseHandle(child.hThread);
    CloseHandle(inherited_frontend);CloseHandle(inherited_execution);
    CHECK(SetEnvironmentVariableW(L"NTVDM_FRONTEND_CAPABILITY",NULL));
    CHECK(SetEnvironmentVariableW(L"NTVDM_EXECUTION_CONSOLE",NULL));
    wait=WaitForSingleObject(child.hProcess,15000);
    if (wait!=WAIT_OBJECT_0) {
        TerminateProcess(child.hProcess,99);WaitForSingleObject(child.hProcess,5000);
        CloseHandle(child.hProcess);fputs("inner launcher timed out\n",stderr);return 1;
    }
    CHECK(GetExitCodeProcess(child.hProcess,&result));
    CloseHandle(child.hProcess);
    if (result!=expected) { fprintf(stderr,"inner result=%lu expected=%lu\n",result,expected);return 1; }
    return 0;
}

static int console_context_rpc(RPC_BINDING_HANDLE binding,HANDLE self)
{
    VDM_CONNECTION connection=NULL;
    HANDLE frontend=NULL,execution=NULL,root=NULL,restored=NULL;
    HANDLE forged=CreateEventW(NULL,TRUE,FALSE,NULL);
    ULONG server_protocol=0,generation=0;
    unsigned char server_version[APP_VERSION_BYTES]={0};
    unsigned char wrong_version[APP_VERSION_BYTES];
    DWORD error;
#define RPC_CHECK(call,expected) do { \
    RpcTryExcept { error=(call); } \
    RpcExcept(1) { error=RpcExceptionCode(); } RpcEndExcept \
    if(error!=(expected))fprintf(stderr,"RPC actual=%lu expected=%lu\n",error,(DWORD)(expected)); \
    CHECK(error==(expected)); \
} while (0)
    CHECK(forged);
    RPC_CHECK(test_rpc_connect(binding,self,APP_PROTOCOL_VERSION-1,(unsigned char *)version,
        &server_protocol,server_version,&connection,&generation),ERROR_REVISION_MISMATCH);
    CHECK(!connection && !generation);
    memcpy(wrong_version,version,sizeof(wrong_version));wrong_version[0]='!';
    RPC_CHECK(test_rpc_connect(binding,self,APP_PROTOCOL_VERSION,wrong_version,
        &server_protocol,server_version,&connection,&generation),ERROR_REVISION_MISMATCH);
    CHECK(!connection && !generation);
    RPC_CHECK(test_rpc_connect(binding,self,APP_PROTOCOL_VERSION,(unsigned char *)version,
        &server_protocol,server_version,&connection,&generation),ERROR_SUCCESS);
    CHECK(connection && generation && server_protocol==APP_PROTOCOL_VERSION &&
        !memcmp(server_version,version,sizeof(version)));
    /* A launcher cannot impersonate a native worker or report a guessed
     * request's startup, even with valid process/event attachments. */
    RPC_CHECK(test_rpc_native_startup_result(binding,connection,self,generation,
        generation,1,ERROR_SUCCESS,self,forged),ERROR_ACCESS_DENIED);
    RPC_CHECK(test_rpc_native_startup_result(binding,connection,self,generation+1,
        generation,1,ERROR_ACCESS_DENIED,NULL,NULL),ERROR_ACCESS_DENIED);
    RPC_CHECK(test_rpc_register_frontend_root(binding,connection,self,generation,forged),ERROR_ACCESS_DENIED);
    {
        common_rpc_connection peer={binding,connection,self,generation};
        DWORD response;
        COMMON_RPC_ASYNC(response,Client_FrontendStartupResult,COMMON_RPC_PEER(&peer),forged,ERROR_ACCESS_DENIED);
        RPC_CHECK(response,ERROR_ACCESS_DENIED);
        ++peer.generation;
        COMMON_RPC_ASYNC(response,Client_FrontendStartupResult,COMMON_RPC_PEER(&peer),forged,ERROR_SUCCESS);
        RPC_CHECK(response,ERROR_ACCESS_DENIED);
        --peer.generation;
        COMMON_RPC_ASYNC(response,Client_StartFrontend,COMMON_RPC_PEER(&peer),
            (ULONGLONG)(UINT_PTR)GetConsoleWindow(),TRUE,&root,&frontend,&restored);
        RPC_CHECK(response,ERROR_SUCCESS);
    }
    CHECK(root && frontend && restored);
    RPC_CHECK(test_rpc_acquire_console_context(binding,connection,self,generation+1,frontend,&execution),
        ERROR_ACCESS_DENIED);
    CHECK(!execution);
    RPC_CHECK(test_rpc_acquire_console_context(binding,connection,self,generation,frontend,&execution),
        ERROR_SUCCESS);
    CHECK(execution && WaitForSingleObject(execution,0)==WAIT_TIMEOUT);
    CHECK(!SetEvent(execution) && GetLastError()==ERROR_ACCESS_DENIED);
    {
        HANDLE received=NULL,sender=NULL,context=NULL,io=NULL,probe=NULL,target=NULL,receipt=NULL;
        VDM_NATIVE malformed={0};
        DWORD caller_generation=0;
        ULONG request=0;
        RPC_CHECK(test_rpc_submit_native_request(binding,connection,self,generation+1,COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME,frontend,NULL,
            &target,&receipt,&request),ERROR_ACCESS_DENIED);
        CHECK(!target && !receipt && !request);
        RPC_CHECK(test_rpc_submit_native_request(binding,connection,self,generation,COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME,execution,NULL,
            &target,&receipt,&request),ERROR_ACCESS_DENIED);
        CHECK(!target && !receipt && !request);
        RPC_CHECK(test_rpc_submit_native_request(binding,connection,self,generation,COMMON_CODEC_NATIVE_REQUEST_LAUNCH,frontend,&malformed,
            &target,&receipt,&request),ERROR_INVALID_DATA);
        CHECK(!target && !receipt && !request);
        /* Parent-resume is explicit; this fresh launcher has no completed
         * child/selected parent, so the original prepare contract rejects it.
         * This fresh launcher has no completed child/selected parent, so the
         * original service_prepare_parent_resume contract rejects its state;
         * it is not a pending command waiting for a worker to become ready. */
        RPC_CHECK(test_rpc_submit_native_request(binding,connection,self,generation,COMMON_CODEC_NATIVE_REQUEST_PARENT_RESUME,frontend,NULL,
            &target,&receipt,&request),ERROR_INVALID_STATE);
        CHECK(!target && !receipt && !request);
        RPC_CHECK(Client_GetNextNativeCommand(binding,connection,self,generation,&malformed,&sender,&context,&io,&request,&caller_generation),ERROR_ACCESS_DENIED);
        CHECK(!received && !sender && !context && !io);
        /* The launcher now retains a separate real NTCON root. It cannot
         * consume that root's worker-I/O request queue. */
        {
            RPC_ASYNC_STATE async;DWORD error=lib_win32_rpc_begin_async(&async);
            CHECK(!error);
            common_frontend_key probe_key={1,1};
            RpcTryExcept {Client_FrontendRequest(&async,binding,connection,self,generation,probe_key,&request,&probe);}
            RpcExcept(1){error=RpcExceptionCode();}
            RpcEndExcept
            CHECK(lib_win32_rpc_end_async(&async,error,NULL,10000)==ERROR_ACCESS_DENIED);
        }
        CHECK(!probe && !request && WaitForSingleObject(frontend,0)==WAIT_TIMEOUT);
        puts("PASS actual RPC worker-only execution: generation/capability/payload rejection, no client pipe attachment, no submit/take without worker admission");
    }
    RPC_CHECK(test_rpc_join_frontend(binding,connection,self,generation,frontend,frontend),ERROR_ACCESS_DENIED);
    RPC_CHECK(test_rpc_join_frontend(binding,connection,self,generation+1,frontend,execution),ERROR_ACCESS_DENIED);
    RPC_CHECK(test_rpc_join_frontend(binding,connection,self,generation,frontend,execution),ERROR_SUCCESS);
    CHECK(inner_launcher(frontend,frontend,CREATE_NO_WINDOW,ERROR_ACCESS_DENIED)==0);
    /* Positive nested execution belongs to the product CLI tests. */
    puts("PASS: production inner run16 rejects frontend object used as execution capability");
    RPC_CHECK(test_rpc_disconnect(binding,self,generation+1,&connection),ERROR_ACCESS_DENIED);
    CHECK(connection);
    RPC_CHECK(test_rpc_disconnect(binding,self,generation,&connection),ERROR_SUCCESS);
    CHECK(!connection);
    /* Launcher disconnect does not revoke a live root. Request its explicit
     * management close; no workerless-expiry policy retires it for this test. */
    CHECK(WaitForSingleObject(root,0)==WAIT_TIMEOUT);
    {
        common_rpc_management management={binding,self};
        DTASKMGR_WORKER *items=NULL;ULONG count=0,index;
        RPC_CHECK(common_rpc_task_snapshot(&management,&count,&items),ERROR_SUCCESS);
        for(index=0;index<count;++index)
            if(items[index].key.category==COMMON_PROTOCOL_MANAGEMENT_FRONTEND &&
                items[index].process_id==GetProcessId(root))break;
        CHECK(index<count);
        error=common_rpc_close_management_node(&management,&items[index].key);
        MIDL_user_free(items);CHECK(!error);
    }
    CHECK(WaitForSingleObject(root,15000)==WAIT_OBJECT_0);
    RPC_CHECK(test_rpc_connect(binding,self,APP_PROTOCOL_VERSION,(unsigned char *)version,
        &server_protocol,server_version,&connection,&generation),ERROR_SUCCESS);
    RPC_CHECK(test_rpc_join_frontend(binding,connection,self,generation,frontend,execution),ERROR_ACCESS_DENIED);
    RPC_CHECK(test_rpc_disconnect(binding,self,generation,&connection),ERROR_SUCCESS);
    CloseHandle(execution);CloseHandle(frontend);CloseHandle(root);
    CloseHandle(restored);CloseHandle(forged);
    puts("PASS: typed execution Console RPC, restricted rights, separate frontend authority, generation and root rundown");
#undef RPC_CHECK
    return 0;
}

int main(int argc,char **argv)
{
    common_base_srv_broker_run16_id=GetCurrentProcessId();
    if(argc>1 && !strncmp(argv[argc-1],"--id=",5)) {
        if(!common_base_srv_broker_parse_startup_id(argv[--argc]))return ERROR_INVALID_PARAMETER;
    }
    common_base_srv_broker_rpc_scope scope={0};
    RPC_BINDING_HANDLE binding;
    common_rpc_management management;
    PROCESS_INFORMATION broker={0};
    STARTUPINFOW startup={sizeof(startup)};
    WCHAR path[MAX_PATH];
    HANDLE self;
    DWORD error=RPC_S_SERVER_UNAVAILABLE,attempt;
    ULONG count=0;
    DTASKMGR_WORKER *entries=NULL;
    BOOL empty=argc==2 && !_stricmp(argv[1],"--empty");
    BOOL tree=argc==2 && !_stricmp(argv[1],"--tree-json");
    BOOL carrier=argc==3 && !_stricmp(argv[1],"--carrier-json");
    BOOL trace=carrier || argc==3 && !_stricmp(argv[1],"--trace-json");
    BOOL gui_check=argc==3 && !_stricmp(argv[1],"--check-gui");
    BOOL node_close=argc==4 && !_stricmp(argv[1],"--close-node");
    BOOL wow_task_close=argc==2 && !_stricmp(argv[1],"--close-wow-task");
    BOOL wow_task_close_index=argc==3 && !_stricmp(argv[1],"--close-wow-task-index");
    ULONG wow_task_index=wow_task_close_index ? strtoul(argv[2],NULL,10) : 0;
    ULONG selected_category=gui_check ? COMMON_PROTOCOL_MANAGEMENT_GUI_TARGET : node_close ? strtoul(argv[2],NULL,10) : COMMON_PROTOCOL_MANAGEMENT_WORKER;
    BOOL existing=trace || tree || gui_check || node_close || wow_task_close || wow_task_close_index ||
        (argc>=2 && (!_stricmp(argv[1],"--existing") || !_stricmp(argv[1],"--terminate")));
    BOOL terminate=(argc==2 || argc==3) && !_stricmp(argv[1],"--terminate");
    DWORD selected_pid=gui_check ? strtoul(argv[2],NULL,10) : node_close ? strtoul(argv[3],NULL,10) : terminate && argc==3 ? strtoul(argv[2],NULL,10) : 0;
    ULONG index;
    if (argc!=1 && !empty && !existing) { fputs("usage: monitor-rpc-test [--empty|--existing|--tree-json|--terminate [pid]|--check-gui pid|--close-node category pid|--close-wow-task|--close-wow-task-index index]\n",stderr); return 2; }
    CHECK(common_base_srv_broker_rpc_capture_scope(&scope));
    if (!existing) {
        CHECK(!compat_base_image_path("ntsrv.exe",path));
        WCHAR command[40];
        swprintf_s(command,ARRAYSIZE(command),L"ntsrv.exe --id=%lu",common_base_srv_broker_run16_id);
        CHECK(CreateProcessW(path,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&broker));
    }
    self=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE|PROCESS_DUP_HANDLE,FALSE,GetCurrentProcessId());
    CHECK(self!=NULL);
    binding=bind_server(&scope); CHECK(binding!=NULL);
    management.binding=binding;management.process=self;
    for (attempt=0;attempt<100;++attempt) {
        error=common_rpc_task_snapshot(&management,&count,&entries);
        if (error==ERROR_SUCCESS) break;
        Sleep(50);
    }
    if(error!=ERROR_SUCCESS || (existing && !tree && !count)) {
        fprintf(stderr,"TaskSnapshot error=%lu count=%lu existing=%d\n",
            (unsigned long)error,(unsigned long)count,existing);
        return 1;
    }
    if (existing) {
        if(trace) {
            WORKER_TRACE_NODE *nodes=NULL;ULONG actual=0,coverage=0;
            DWORD selector=strtoul(argv[2],NULL,10);
            CHECK(selector);
            for(index=0;index<count;++index)
                if(entries[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER &&
                   (carrier ? entries[index].kind : entries[index].process_id)==selector)break;
            CHECK(index<count);
            CHECK(!common_rpc_worker_task_trace(&management,&entries[index].key,&coverage,&actual,&nodes));
            if(carrier) {
                wprintf(L"{\"pid\":%lu,\"before\":",entries[index].process_id);
                json_snapshot(entries,count);
                MIDL_user_free(entries);entries=NULL;count=0;
                CHECK(!common_rpc_task_snapshot(&management,&count,&entries));
                wprintf(L",\"after\":");
                json_snapshot(entries,count);
                putwchar(L',');
            } else putwchar(L'{');
            wprintf(L"\"coverage\":%lu,\"nodes\":[",coverage);
            for(index=0;index<actual;++index) {
                if(index)putwchar(L',');
                wprintf(L"{\"node\":%llu,\"parent\":%llu,\"relation\":%lu,\"source\":%lu,\"kind\":%lu,\"pid\":%lu,\"task\":%lu,\"state\":%lu,\"flags\":%lu,\"psp\":%lu,\"entered\":%llu,\"started\":%llu,\"image\":",
                    nodes[index].node,nodes[index].parent,nodes[index].relation,nodes[index].source,
                    nodes[index].kind,nodes[index].process_id,nodes[index].task,
                    nodes[index].state,nodes[index].flags,nodes[index].dos_psp,
                    nodes[index].entered_order,nodes[index].created_filetime);
                json_string(nodes[index].image);putwchar(L'}');
            }
            wprintf(L"]}\n");if(nodes)MIDL_user_free(nodes);
            MIDL_user_free(entries);RpcBindingFree(&binding);CloseHandle(self);return 0;
        }
        if(tree) {
            json_snapshot(entries,count);
            MIDL_user_free(entries);RpcBindingFree(&binding);CloseHandle(self);
            return 0;
        }
        for (index=0;index<count;++index)
            wprintf(L"%ls pid=%lu task=%lu kind=%lu state=%lu image=%ls\n",
                entries[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER ? L"WORKER" : L"NODE",
                (unsigned long)entries[index].process_id,(unsigned long)entries[index].task,
                (unsigned long)entries[index].kind,(unsigned long)entries[index].state,
                entries[index].image);
        if (terminate || gui_check || node_close || wow_task_close || wow_task_close_index) {
            ULONG selected=0;
            if(wow_task_close || wow_task_close_index) {
                ULONG tasks=0; BOOL selected_task=FALSE;
                for(index=0;index<count;++index)
                    if(entries[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WOW_TASK) {
                        if(tasks==wow_task_index) {selected=index;selected_task=TRUE;}
                        ++tasks;
                    }
                if(wow_task_close)CHECK(tasks==1);
                else CHECK(selected_task);
            } else if(argc==3 || node_close) {
                CHECK(selected_pid!=0);
                for(selected=0;selected<count;++selected)
                    if(entries[selected].process_id==selected_pid &&
                        entries[selected].key.category==selected_category)break;
                CHECK(selected<count);
            } else {
                ULONG workers=0;
                for(index=0;index<count;++index)if(entries[index].key.category==COMMON_PROTOCOL_MANAGEMENT_WORKER) {
                    selected=index;++workers;
                }
                CHECK(workers==1);
            }
            error=common_rpc_close_management_node(&management,&entries[selected].key);
            if(gui_check) {
                const DTASKMGR_WORKER *row=&entries[selected];
                CHECK(!row->actions && !row->depth && !row->parent.instance && !row->parent.category &&
                      !row->parent.generation && !row->parent.object);
                CHECK(error==ERROR_NOT_SUPPORTED);
            } else {
                if(error)fprintf(stderr,"TerminateWorker pid=%lu error=%lu\n",
                    (unsigned long)entries[selected].process_id,(unsigned long)error);
                CHECK(error==ERROR_SUCCESS);
                puts("PASS: authenticated DTASKMGR RPC accepted selected live node close");
            }
        }
        MIDL_user_free(entries); RpcBindingFree(&binding); CloseHandle(self);
        puts("PASS: authenticated DTASKMGR RPC sees at least one live worker");
        return 0;
    }
    CHECK(count==0 && entries==NULL);
    /* The empty path isolates the public management ABI from the host's
     * separately exercised Console named-pipe policy. */
    if (!empty) CHECK(console_context_rpc(binding,self)==0);
    RpcTryExcept {
        error=test_rpc_task_snapshot(binding,self,APP_PROTOCOL_VERSION+1,(unsigned char *)version,
            &count,&entries);
    }
    RpcExcept(1) { error=RpcExceptionCode(); }
    RpcEndExcept
    CHECK(error==ERROR_REVISION_MISMATCH);
    {
        unsigned char wrong_version[APP_VERSION_BYTES];
        memcpy(wrong_version,version,sizeof(wrong_version));wrong_version[0]^=1;
        RpcTryExcept {
            error=test_rpc_task_snapshot(binding,self,APP_PROTOCOL_VERSION,wrong_version,&count,&entries);
        }
        RpcExcept(1) {error=RpcExceptionCode();}
        RpcEndExcept
        CHECK(error==ERROR_REVISION_MISMATCH);
    }
    RpcTryExcept {
        DTASKMGR_KEY stale={1,COMMON_PROTOCOL_MANAGEMENT_WORKER,1,0};
        error=common_rpc_close_management_node(&management,&stale);
    }
    RpcExcept(1) { error=RpcExceptionCode(); }
    RpcEndExcept
    CHECK(error==ERROR_INVALID_HANDLE);
    {
        DTASKMGR_KEY absent={1,COMMON_PROTOCOL_MANAGEMENT_WORKER,1,0};
        WORKER_TRACE_NODE *nodes=NULL;ULONG actual=0,coverage=0;
        CHECK(common_rpc_worker_task_trace(&management,&absent,&coverage,&actual,&nodes)==ERROR_INVALID_HANDLE);
        CHECK(!actual && !coverage && !nodes);
        RpcTryExcept {
            error=test_rpc_worker_task_trace(binding,self,APP_PROTOCOL_VERSION-1,
                (unsigned char *)version,&absent,&coverage,&actual,&nodes);
        }
        RpcExcept(1) {error=RpcExceptionCode();}
        RpcEndExcept
        CHECK(error==ERROR_REVISION_MISMATCH && !actual && !coverage && !nodes);
    }
    {
        /* Real typed object whose parent is this authenticated client, but
         * this client is not a registered Direct/Observed reporter. */
        STARTUPINFOW created_start={sizeof(created_start)};PROCESS_INFORMATION created={0};
        WCHAR own[MAX_PATH],line[MAX_PATH+32];
        CHECK(GetModuleFileNameW(NULL,own,MAX_PATH));
        swprintf_s(line,ARRAYSIZE(line),L"\"%s\" --empty --id=%lu",own,common_base_srv_broker_run16_id);
        CHECK(CreateProcessW(own,line,NULL,NULL,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,
            NULL,NULL,&created_start,&created));
        RpcTryExcept {
            error=observation_call(binding,self,APP_PROTOCOL_VERSION,created.hProcess,CREATE_SUSPENDED);
        }
        RpcExcept(1) {error=RpcExceptionCode();}
        RpcEndExcept
        CHECK(error==ERROR_ACCESS_DENIED);
        RpcTryExcept {
            /* An attachment of a different real process cannot stand in for
             * the RPC caller even though both processes share the logon. */
            error=observation_call(binding,created.hProcess,APP_PROTOCOL_VERSION,self,0);
        }
        RpcExcept(1) {error=RpcExceptionCode();}
        RpcEndExcept
        CHECK(error==RPC_S_ACCESS_DENIED);
        RpcTryExcept {
            error=observation_call(binding,self,APP_PROTOCOL_VERSION-1,created.hProcess,0);
        }
        RpcExcept(1) {error=RpcExceptionCode();}
        RpcEndExcept
        CHECK(error==ERROR_REVISION_MISMATCH);
        {
            VDM_CONNECTION connected=NULL;ULONG generation=0,protocol=0;
            unsigned char application[32]={0};
            CHECK(!test_rpc_connect(binding,self,APP_PROTOCOL_VERSION,(unsigned char *)version,
                &protocol,application,&connected,&generation) && connected && generation);
            CHECK(dos_observation_call(binding,connected,self,generation,APP_PROTOCOL_VERSION)==ERROR_ACCESS_DENIED);
            CHECK(dos_observation_call(binding,connected,self,generation+1,APP_PROTOCOL_VERSION)==ERROR_ACCESS_DENIED);
            CHECK(dos_observation_call(binding,connected,created.hProcess,generation,APP_PROTOCOL_VERSION)==RPC_S_ACCESS_DENIED);
            CHECK(dos_observation_call(binding,connected,self,generation,APP_PROTOCOL_VERSION-1)==ERROR_REVISION_MISMATCH);
            CHECK(!test_rpc_disconnect(binding,self,generation,&connected) && !connected);
            puts("PASS real DOS observation rejects non-worker, wrong generation, false process attachment and old protocol");
        }
        CHECK(WaitForSingleObject(created.hProcess,0)==WAIT_TIMEOUT);
        CHECK(TerminateProcess(created.hProcess,0) && WaitForSingleObject(created.hProcess,5000)==WAIT_OBJECT_0);
        CloseHandle(created.hThread);CloseHandle(created.hProcess);
        CHECK(!common_rpc_task_snapshot(&management,&count,&entries) && !count && !entries);
        puts("PASS real native observation rejects unknown reporter, false process attachment and old protocol without creating tasks");
    }
    RpcBindingFree(&binding); CloseHandle(self);
    /* A preceding isolated root test can still own the singleton during its
     * empty grace. Our duplicate broker then exits normally; never terminate
     * that other process or mistake termination of our exited copy for a fail. */
    if(WaitForSingleObject(broker.hProcess,0)==WAIT_TIMEOUT)
        CHECK(TerminateProcess(broker.hProcess,0));
    else {
        DWORD code;
        CHECK(GetExitCodeProcess(broker.hProcess,&code) && code==0);
    }
    CHECK(WaitForSingleObject(broker.hProcess,5000)==WAIT_OBJECT_0);
    CloseHandle(broker.hThread);CloseHandle(broker.hProcess);
    puts(empty ? "PASS: empty PID-only DTASKMGR RPC rejects version and absent worker"
        : "PASS: authenticated DTASKMGR RPC sees empty broker, rejects version and cannot terminate absent worker");
    return 0;
}
