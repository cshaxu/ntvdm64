#include "common/base-srv/frontend_client_interface.h"
#include "common/protocol/frontend_instance_interface.h"
static common_frontend_key rejected_frontend;
static const common_frontend_key forged_frontend={0x7fffffff,0x7fffffff};
/* Actual broker-owned Console bootstrap/return. Run with no existing broker
 * in an isolated Console; this fixture never terminates an unrelated service. */
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include "common/base-srv/launcher_interface.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/codec/native_launch_interface.h"
#include "common/protocol/frontend_lifecycle_interface.h"
#include "ntvdm-exe/frontend/vm_frontend.h"
#include "compat/vm/mvdm_vm_io_interface.h"
#include "common/base-srv/management_client_interface.h"
#include "common/protocol/management_interface.h"

/* Adversarial peers still need a complete coherent package: RPC identity is
 * validated before the broker or its test replacement can bind. */
static BOOL copy_package_siblings(PCWSTR source,PCWSTR destination)
{
    static const WCHAR *const names[]={L"run16.exe",L"ntsrv.exe",L"ntcon.exe",
        L"ntvdm.exe",L"ntvwm.exe",L"ntmon.exe",L"WOW32.DLL",L"VDMREDIR.DLL",
        L"NTVDMD.DLL",L"nthook32.dll",L"nthook64.dll"};
    WCHAR input[MAX_PATH],output[MAX_PATH];size_t i;
    for(i=0;i<ARRAYSIZE(names);++i) {
        if(swprintf_s(input,ARRAYSIZE(input),L"%ls%ls",source,names[i])<0 ||
           swprintf_s(output,ARRAYSIZE(output),L"%ls\\%ls",destination,names[i])<0 ||
           !CopyFileW(input,output,FALSE))return FALSE;
    }
    return TRUE;
}
static int identity_role(PCWSTR label)
{
    WCHAR text[64],*end;HANDLE owner=NULL,capability;
    DWORD error,generation,pid;
    if(!GetEnvironmentVariableW(L"NTVDM_FRONTEND_CAPABILITY",text,64))return 70;
    capability=(HANDLE)(UINT_PTR)wcstoul(text,&end,16);
    if(!capability || *end)return 71;
    error=common_base_srv_client_connect_current();
    if(!error)error=common_base_srv_client_join_frontend(capability,NULL,&owner,&generation);
    if(!error) {
        pid=GetProcessId(owner);
        if(!pid || pid==GetCurrentProcessId() || WaitForSingleObject(owner,0)!=WAIT_TIMEOUT)error=ERROR_INVALID_DATA;
        else printf("FRONTEND-%ls=%lu\n",label,pid);
    }
    if(owner)CloseHandle(owner);
    common_base_srv_client_disconnect_current();
    return error ? 73 : 37;
}
static DWORD start_broker(PCWSTR image,PROCESS_INFORMATION *broker)
{
    STARTUPINFOW startup={sizeof(startup)};WCHAR command[MAX_PATH+20];DWORD error,i;
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --id=%lu",image,common_base_srv_broker_run16_id);
    if(!CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,broker))return GetLastError();
    CloseHandle(broker->hThread);broker->hThread=NULL;
    for(i=0;i<100;++i) {
        error=common_base_srv_client_connect_current();if(!error)return 0;
        if(WaitForSingleObject(broker->hProcess,50)==WAIT_OBJECT_0)break;
    }
    return error;
}
static void stop_broker(PROCESS_INFORMATION *broker)
{
    common_base_srv_client_disconnect_current();
    if(broker->hProcess) {
        TerminateProcess(broker->hProcess,ERROR_CANCELLED);
        WaitForSingleObject(broker->hProcess,5000);CloseHandle(broker->hProcess);
    }
    ZeroMemory(broker,sizeof(*broker));
}
/* Test-only sibling provider. Production StartFrontend has no caller-selected
 * executable: the fixture broker lives in an isolated build package whose
 * trusted sibling ntcon.exe is this controlled adversarial executable. */
static int rejected_peer(HANDLE caller,HANDLE capability)
{
    WCHAR mode[24];HANDLE probe=NULL,remote=NULL;DWORD error;
    if(!GetEnvironmentVariableW(L"FRONTEND_TEST_REPLY",mode,ARRAYSIZE(mode))) {
        (void)WaitForSingleObject(caller,30000);return 74;
    }
    probe=CreateEventW(NULL,TRUE,FALSE,NULL);if(!probe)return 80;
    if(DuplicateHandle(GetCurrentProcess(),probe,caller,&remote,SYNCHRONIZE,FALSE,0) ||
        GetLastError()!=ERROR_ACCESS_DENIED){CloseHandle(probe);return 81;}
    CloseHandle(probe);
    error=common_base_srv_client_connect_current();
    if(!error && !wcscmp(mode,L"capability")) {
        probe=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!probe)error=GetLastError();
        else {
            error=common_base_srv_client_frontend_startup_result(probe,ERROR_ACCESS_DENIED);
            if(error!=ERROR_ACCESS_DENIED) {
                (void)common_base_srv_client_frontend_startup_result(capability,ERROR_INVALID_DATA);
                error=ERROR_INVALID_DATA;
            }
            CloseHandle(probe);
        }
    } else if(!error) {
        /* Failure may be reported before registration; success may not.
         * Version/application mismatch is covered by the real RPC Connect
         * tests, not by a now-removed pipe reply version field. */
        error=common_base_srv_client_frontend_startup_result(capability,
            !wcscmp(mode,L"status") ? ERROR_ACCESS_DENIED : ERROR_SUCCESS);
        if(!wcscmp(mode,L"unregistered") && error!=ERROR_ACCESS_DENIED) {
            (void)common_base_srv_client_frontend_startup_result(capability,ERROR_INVALID_DATA);
            error=ERROR_INVALID_DATA;
        }
    }
    common_base_srv_client_disconnect_current();
    CloseHandle(caller);CloseHandle(capability);return (int)error;
}
static int startup_failures(void)
{
    static const WCHAR *modes[]={L"status",L"unregistered",L"capability"};
    WCHAR self[MAX_PATH],source[MAX_PATH],package[MAX_PATH],image[MAX_PATH],*slash;
    PROCESS_INFORMATION broker={0};HANDLE root=NULL,cap=NULL,restored=NULL;
    DWORD error,i,before=0,after=0;int failed=1;
    if(!GetModuleFileNameW(NULL,self,ARRAYSIZE(self)) || !wcsstr(self,L"\\build\\"))return 84;
    wcscpy_s(source,ARRAYSIZE(source),self);slash=wcsrchr(source,L'\\');if(!slash)return 84;slash[1]=0;
    swprintf_s(package,ARRAYSIZE(package),L"%lsbootstrap-rejections",source);
    if(!CreateDirectoryW(package,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS)return 84;
    /* The real service derives its package root from a system32 executable.
     * Keep the rejection-provider substitute at that same layout boundary. */
    wcscat_s(package,ARRAYSIZE(package),L"\\system32");
    if(!CreateDirectoryW(package,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS)return 84;
    if(!copy_package_siblings(source,package))return 84;
    swprintf_s(image,ARRAYSIZE(image),L"%ls\\ntcon.exe",package);
    if(!CopyFileW(self,image,FALSE))return 84;
    wcscat_s(source,ARRAYSIZE(source),L"ntsrv.exe");
    swprintf_s(image,ARRAYSIZE(image),L"%ls\\ntsrv.exe",package);
    if(!CopyFileW(source,image,FALSE))return 84;
    error=common_base_srv_client_connect_current();
    if(error!=RPC_S_SERVER_UNAVAILABLE){printf("FAIL existing broker/status=%lu\n",error);goto done;}
    for(i=0;i<ARRAYSIZE(modes);++i) {
        ULONGLONG began,elapsed;
        SetEnvironmentVariableW(L"FRONTEND_TEST_REPLY",modes[i]);
        error=start_broker(image,&broker);if(error)goto done;
        /* Warm the new RPC marshalling path independently of the rejection. */
        (void)common_base_srv_client_wait_frontend_console_restored();
        if(!GetProcessHandleCount(GetCurrentProcess(),&before))goto done;
        began=GetTickCount64();
        error=common_base_srv_client_start_frontend((uint64_t)(UINT_PTR)GetConsoleWindow(),TRUE,&root,&cap,&restored);
        elapsed=GetTickCount64()-began;
        if(!GetProcessHandleCount(GetCurrentProcess(),&after) || before!=after || root || cap || restored ||
            error!=ERROR_ACCESS_DENIED) {
            printf("FAIL rejection %lu error=%lu elapsed=%llu handles=%lu/%lu\n",i,error,elapsed,before,after);goto done;
        }
        printf("PASS broker-owned rejection %ls error=%lu no local handle leak\n",modes[i],error);
        stop_broker(&broker);
    }
    failed=0;
done:
    stop_broker(&broker);SetEnvironmentVariableW(L"FRONTEND_TEST_REPLY",NULL);
    if(root)CloseHandle(root);if(cap)CloseHandle(cap);if(restored)CloseHandle(restored);
    return failed;
}
static DWORD parent_pid(DWORD pid)
{
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    PROCESSENTRY32W entry={sizeof(entry)};DWORD parent=0;
    if(snapshot==INVALID_HANDLE_VALUE)return 0;
    if(Process32FirstW(snapshot,&entry))do {
        if(entry.th32ProcessID==pid){parent=entry.th32ParentProcessID;break;}
    }while(Process32NextW(snapshot,&entry));
    CloseHandle(snapshot);return parent;
}
static DWORD native_worker_result(HANDLE worker,HANDLE capability,BOOL completed,BOOL kill_worker,DWORD expected_io)
{
    WCHAR image[MAX_PATH],command[MAX_PATH+16],directory[MAX_PATH];
    LPWCH environment=NULL;common_codec_run16_native_start start={0};
    HANDLE target=NULL,receipt=NULL,control=NULL;
    DWORD request=0,error,result=0,target_completed=99;
    if(!GetEnvironmentVariableW(L"COMSPEC",image,ARRAYSIZE(image)) ||
        !GetCurrentDirectoryW(ARRAYSIZE(directory),directory)) {error=GetLastError();goto done;}
    environment=GetEnvironmentStringsW();if(!environment){error=GetLastError();goto done;}
    swprintf_s(command,ARRAYSIZE(command),completed ? L"\"%ls\" /d /c exit 37" : L"\"%ls\" /d /k",image);
    start.application=image;start.command=command;start.directory=directory;
    start.environment=environment;start.console_mask=7;
    /* Same one-shot admission as Run16: NTSRV owns readiness and I/O binding. */
    error=common_base_srv_launcher_submit(capability,&start,&target,&receipt,&request);
    if(error)goto done;
    if(!target || !receipt || !request || (!completed && WaitForSingleObject(target,0)!=WAIT_TIMEOUT))
        {error=ERROR_INVALID_DATA;goto done;}
    if(completed && WaitForSingleObject(receipt,10000)!=WAIT_OBJECT_0){error=ERROR_TIMEOUT;goto done;}
    if(kill_worker) {
        control=OpenProcess(PROCESS_TERMINATE|SYNCHRONIZE,FALSE,GetProcessId(worker));
        if(!control || !TerminateProcess(control,123)){error=GetLastError();goto done;}
    }
    if(WaitForSingleObject(receipt,10000)!=WAIT_OBJECT_0){error=ERROR_TIMEOUT;goto done;}
    if(control && WaitForSingleObject(control,5000)!=WAIT_OBJECT_0){error=ERROR_TIMEOUT;goto done;}
    /* The receipt is now broker-owned, not inferred from the killed process.
     * A wrong request cannot consume the latched result. */
    result=target_completed=99;
    error=common_base_srv_client_finish_native_request(request+1,&result,&target_completed);
    if(error!=ERROR_NOT_FOUND || target_completed || result){error=ERROR_INVALID_DATA;goto done;}
    result=target_completed=99;
    error=common_base_srv_client_finish_native_request(request,&result,&target_completed);
    printf("native finish: status=%lu result=%lu target-completed=%lu\n",
        error,result,target_completed);
    if(!kill_worker && error!=expected_io){error=ERROR_INVALID_DATA;goto done;}
    /* A broker-latched completion remains consumable after worker death.
     * A recorded final-I/O error cannot erase the actual result/return grant;
     * there is no final worker pipe reply to read after rundown. */
    if(completed ? (error && error!=expected_io && error!=ERROR_BROKEN_PIPE && error!=ERROR_PROCESS_ABORTED) || result!=37 || target_completed!=TRUE :
        error!=ERROR_PROCESS_ABORTED || result || target_completed)
        {error=ERROR_INVALID_DATA;goto done;}
    result=target_completed=99;
    error=common_base_srv_client_finish_native_request(request,&result,&target_completed);
    if(error!=ERROR_NOT_FOUND || target_completed || result){error=ERROR_INVALID_DATA;goto done;}
    puts(!kill_worker ? "PASS real native command completed; worker authenticated before service-loss injection" : completed ?
        "PASS actual target result 37 retained across worker rundown; wrong receipt denied; result consumed once" :
        "PASS broker signals native worker failure 1067; wrong receipt denied; result consumed once; no dead-channel read");
    error=0;
done:
    /* Fixture cleanup only; never a product target/tree termination policy. */
    if(target){
        if(WaitForSingleObject(target,5000)!=WAIT_OBJECT_0) {
            HANDLE cleanup=OpenProcess(PROCESS_TERMINATE,FALSE,GetProcessId(target));
            if(cleanup){TerminateProcess(cleanup,ERROR_CANCELLED);CloseHandle(cleanup);}
        }
        CloseHandle(target);
    }
    if(control)CloseHandle(control);if(receipt)CloseHandle(receipt);
    if(environment)FreeEnvironmentStringsW(environment);
    return error;
}
/* Test-only authenticated sibling, never installed. The real service creates
 * this worker from its reservation. Only final I/O is injected; target binding,
 * startup, completion and one-shot result consumption use production RPC. */
/* Actual RPC fixture carrier: registration uses the broker-created process
 * and reservation, not a seeded service watch or an authentication bypass. */
static DWORD instance_rpc_begin(common_frontend_key keys[2],HANDLE events[4])
{
    common_protocol_frontend_location location={0,1};common_frontend_key bad={0};
    HANDLE first=NULL,second=NULL;DWORD error,i,request;
    for(i=0;i<2;++i) {
        location.vm=i;
        error=common_base_srv_client_register_embedded_frontend(&location,&keys[i],&events[i*2],&events[i*2+1]);
        if(error)return error;
        if(!events[i*2+1])return ERROR_INVALID_DATA;
    }
    if(keys[0].instance==keys[1].instance)return ERROR_INVALID_DATA;
    {
        HANDLE contexts[2]={0},repeat=NULL;
        typedef BOOL (WINAPI *COMPARE_OBJECTS)(HANDLE,HANDLE);
        COMPARE_OBJECTS compare=(COMPARE_OBJECTS)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
        if(!compare)return ERROR_CALL_NOT_IMPLEMENTED;
        for(i=0;i<2;++i) {
            error=common_base_srv_client_acquire_console_context(events[i*2],&contexts[i]);
            if(error)break;
        }
        if(!error && compare(contexts[0],contexts[1]))error=ERROR_INVALID_DATA;
        if(!error)error=common_base_srv_client_acquire_console_context(events[0],&repeat);
        if(!error && !compare(contexts[0],repeat))error=ERROR_INVALID_DATA;
        if(repeat)CloseHandle(repeat);
        for(i=0;i<2;++i)if(contexts[i])CloseHandle(contexts[i]);
        if(error)return error;
    }
    error=common_base_srv_client_register_embedded_frontend(&location,&bad,&first,&second);
    if(error!=ERROR_ALREADY_EXISTS || first || second)return ERROR_INVALID_DATA;
    bad=keys[0];++bad.generation;
    error=common_base_srv_client_frontend_request(&bad,&request,&first);
    if(error!=ERROR_ACCESS_DENIED || first)return ERROR_INVALID_DATA;
    return ERROR_SUCCESS;
}
static DWORD instance_rpc_close_first(common_frontend_key keys[2])
{
    DWORD error,action=0;HANDLE state=NULL,server=NULL,shutdown=NULL,console=NULL,wow=NULL;
    error=common_base_srv_client_frontend_notice(&keys[0],COMMON_PROTOCOL_FE_NOTICE_CLOSE);if(error)return error;
    error=common_base_srv_client_retire_workerless_frontend(&keys[0],&action);
    if(error || action!=COMMON_PROTOCOL_FRONTEND_RETIRE_FINAL_CLOSE)return ERROR_INVALID_DATA;
    error=common_base_srv_client_retire_workerless_frontend(&keys[1],&action);
    if(error || action!=COMMON_PROTOCOL_FRONTEND_RETIRE_NONE)return ERROR_INVALID_DATA;
    error=common_base_srv_client_frontend_notice(&keys[0],COMMON_PROTOCOL_FE_NOTICE_UNREGISTER);if(error)return error;
    error=common_base_srv_client_frontend_request(&keys[0],&action,&state);
    if(error!=ERROR_ACCESS_DENIED || state)return ERROR_INVALID_DATA;
    keys[0].instance=0;
    error=common_base_srv_client_worker_controls(&server,&shutdown,&console,&wow);
    if(error || !server || !shutdown || !console || WaitForSingleObject(server,0)!=WAIT_TIMEOUT ||
        WaitForSingleObject(shutdown,0)!=WAIT_TIMEOUT || WaitForSingleObject(console,0)!=WAIT_TIMEOUT)return ERROR_INVALID_DATA;
    return ERROR_SUCCESS;
}
struct compat_vm_io { compat_vm_input input; };
typedef struct vm_host_fixture {
    ntvdm_exe_vm_host host[2];
    compat_vm_io io;
    common_protocol_frontend_location first,second;
    DTASKMGR_KEY first_row;
} vm_host_fixture;
HANDLE compat_vm_io_ready(compat_vm_io *io){return io->input.ready;}
DWORD compat_vm_io_dispatch(compat_vm_io *io,const HANDLE cancel[4],
    const compat_console_io_request *request,compat_console_io_reply *reply)
{(void)io;(void)cancel;(void)request;(void)reply;return ERROR_NOT_SUPPORTED;}
void compat_vm_io_finish(compat_vm_io *io){(void)io;}
static DWORD vm_snapshot(vm_host_fixture *fixture,BOOL first_present)
{
    common_rpc_management client={0};
    DTASKMGR_WORKER *rows=NULL;ULONG count=0,i,first=0,second=0;
    DWORD error=common_base_srv_management_open(&client);
    if(error)return error;
    error=common_rpc_task_snapshot(&client,&count,&rows);
    for(i=0;!error && i<count;++i) {
        DTASKMGR_WORKER *row=&rows[i];
        if(!first_present && row->key.category==COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND &&
            row->key.object==fixture->first_row.object){error=ERROR_INVALID_DATA;break;}
        if(row->key.category!=COMMON_PROTOCOL_MANAGEMENT_VM_FRONTEND || row->process_id!=GetCurrentProcessId())continue;
        if(row->frontend_vm!=10 && row->frontend_vm!=0x10000000bLL)continue;
        if(row->parent.category || row->depth || row->actions || row->image[0]){error=ERROR_INVALID_DATA;break;}
        if(row->frontend_vm==10){++first;fixture->first_row=row->key;}else ++second;
        if(common_rpc_close_management_node(&client,&row->key)!=ERROR_NOT_SUPPORTED)error=ERROR_INVALID_DATA;
    }
    if(!error && (first!=(first_present ? 1u : 0u) || second!=1))error=ERROR_INVALID_DATA;
    if(rows)MIDL_user_free(rows);
    common_base_srv_management_close(&client);
    return error;
}
static DWORD vm_host_begin(vm_host_fixture *fixture)
{
    HANDLE origins[2]={0},contexts[2]={0};
    DWORD error,i;
    typedef BOOL (WINAPI *COMPARE_OBJECTS)(HANDLE,HANDLE);
    COMPARE_OBJECTS compare=(COMPARE_OBJECTS)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"CompareObjectHandles");
    if(!compare)return ERROR_CALL_NOT_IMPLEMENTED;
    fixture->io.input.ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!fixture->io.input.ready)return GetLastError();
    error=ntvdm_exe_vm_host_register(fixture->host,10,1,&fixture->io,&fixture->first);
    if(!error)error=ntvdm_exe_vm_host_register(fixture->host+1,0x10000000bULL,2,&fixture->io,&fixture->second);
    if(!error)error=ntvdm_exe_vm_host_launch_context(fixture->host,&fixture->first,&origins[0],&contexts[0]);
    if(!error)error=ntvdm_exe_vm_host_launch_context(fixture->host+1,&fixture->second,&origins[1],&contexts[1]);
    if(!error && compare(contexts[0],contexts[1]))error=ERROR_INVALID_DATA;
    if(!error)error=vm_snapshot(fixture,TRUE);
    for(i=0;i<2;++i){if(origins[i])CloseHandle(origins[i]);if(contexts[i])CloseHandle(contexts[i]);}
    return error;
}
static DWORD vm_host_retire_first(vm_host_fixture *fixture)
{
    common_protocol_frontend_location replacement;
    HANDLE origin=NULL,execution=NULL;
    DWORD error=ntvdm_exe_vm_host_retire(fixture->host,&fixture->first);
    if(!error && ntvdm_exe_vm_host_launch_context(fixture->host,&fixture->first,&origin,&execution)!=ERROR_NOT_FOUND)error=ERROR_INVALID_DATA;
    if(!error)error=ntvdm_exe_vm_host_register(fixture->host,10,3,&fixture->io,&replacement);
    if(!error && replacement.incarnation==fixture->first.incarnation)error=ERROR_INVALID_DATA;
    if(!error)error=ntvdm_exe_vm_host_retire(fixture->host,&replacement);
    if(!error)error=ntvdm_exe_vm_host_launch_context(fixture->host+1,&fixture->second,&origin,&execution);
    if(origin)CloseHandle(origin);
    if(execution)CloseHandle(execution);
    if(!error)error=vm_snapshot(fixture,FALSE);
    return error;
}
static int result_worker(void)
{
    vm_host_fixture vm={0};
    common_frontend_key keys[2]={{0}};HANDLE instance_events[4]={0};
    WCHAR mode[2];BOOL instances=GetEnvironmentVariableW(L"T477_FRONTEND_INSTANCE_FIXTURE",mode,2)!=0;
    DWORD index;
    VDM_NATIVE packet={0};
    HANDLE caller=NULL,execution=NULL,frontend=NULL,receipt=NULL;
    STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION target={0};
    DWORD error,request=0,generation=0,exit_code=0;
    error=common_base_srv_client_connect_current();
    HANDLE release=NULL;
    if(!error)error=common_base_srv_client_open_native_backend(&release);
    if(release)CloseHandle(release);
    if(!error && instances)error=instance_rpc_begin(keys,instance_events);
    if(!error && instances)error=vm_host_begin(&vm);
    if(!error)error=common_base_srv_client_get_next_native_command(&packet,&caller,&execution,&frontend,&request,&generation);
    if(!error)error=common_codec_native_launch_validate(&packet);
    if(!error) {
        receipt=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!receipt)error=GetLastError();
    }
    if(!error && !CreateProcessW(packet.fields[0].data,packet.fields[1].data,NULL,NULL,FALSE,CREATE_SUSPENDED,
        NULL,NULL,&startup,&target))error=GetLastError();
    if(!error)error=common_base_srv_client_bind_native_target(request,target.hProcess,receipt);
    if(!error && ResumeThread(target.hThread)==(DWORD)-1)error=GetLastError();
    if(!error)error=common_base_srv_client_native_startup_result(generation,request,0,target.hProcess,receipt);
    if(!error && instances)error=instance_rpc_close_first(keys);
    if(!error && instances)error=vm_host_retire_first(&vm);
    if(!error && WaitForSingleObject(target.hProcess,10000)!=WAIT_OBJECT_0)error=ERROR_TIMEOUT;
    if(!error && !GetExitCodeProcess(target.hProcess,&exit_code))error=GetLastError();
    if(!error)error=common_base_srv_client_complete_native_request(request,exit_code,ERROR_WRITE_FAULT,0);
    if(!error && instances)error=common_base_srv_client_frontend_notice(&keys[1],COMMON_PROTOCOL_FE_NOTICE_CLOSE);
    if(!error && instances)error=common_base_srv_client_frontend_notice(&keys[1],COMMON_PROTOCOL_FE_NOTICE_UNREGISTER);
    for(int j=0;j<2;j++)if(vm.host[j].cancel) {
        DWORD close_error=ntvdm_exe_vm_host_retire(vm.host+j,&vm.host[j].id);
        if(close_error) {
            fprintf(stderr,"FAIL VM host teardown %lu; retaining live callback resources until process exit\n",close_error);
            ExitProcess(error ? error : close_error);
        }
    }
    if(vm.io.input.ready)CloseHandle(vm.io.input.ready);
    for(index=0;index<4;++index)if(instance_events[index])CloseHandle(instance_events[index]);
    if(target.hProcess) {
        if(WaitForSingleObject(target.hProcess,0)!=WAIT_OBJECT_0) {
            TerminateProcess(target.hProcess,ERROR_CANCELLED);WaitForSingleObject(target.hProcess,10000);
        }
        CloseHandle(target.hProcess);
    }
    if(target.hThread)CloseHandle(target.hThread);
    if(caller)CloseHandle(caller);if(execution)CloseHandle(execution);
    if(frontend)CloseHandle(frontend);if(receipt)CloseHandle(receipt);
    common_codec_native_launch_free(&packet);common_base_srv_client_disconnect_current();return (int)error;
}
static int native_io_error(BOOL instances)
{
    WCHAR self[MAX_PATH],source[MAX_PATH],directory[MAX_PATH],image[MAX_PATH],*slash;
    PROCESS_INFORMATION broker={0};HANDLE worker=NULL,root=NULL,capability=NULL,restored=NULL;
    DWORD error;const char *stage="connect";int failed=1;
    if(!GetModuleFileNameW(NULL,self,ARRAYSIZE(self)) || !wcsstr(self,L"\\build\\"))return 84;
    wcscpy_s(source,ARRAYSIZE(source),self);slash=wcsrchr(source,L'\\');if(!slash)return 84;slash[1]=0;
    swprintf_s(directory,ARRAYSIZE(directory),instances ? L"%lsfrontend-instances" : L"%lsnative-result",source);
    if(!CreateDirectoryW(directory,NULL))return 84;
    wcscat_s(directory,ARRAYSIZE(directory),L"\\system32");
    if(!CreateDirectoryW(directory,NULL))return 84;
    if(!copy_package_siblings(source,directory))return 84;
    swprintf_s(image,ARRAYSIZE(image),L"%ls\\ntvwm.exe",directory);
    if(!CopyFileW(self,image,FALSE))return 84;
    wcscat_s(source,ARRAYSIZE(source),L"ntcon.exe");
    swprintf_s(image,ARRAYSIZE(image),L"%ls\\ntcon.exe",directory);
    if(!CopyFileW(source,image,FALSE))return 84;
    slash=wcsrchr(source,L'\\');wcscpy_s(slash+1,ARRAYSIZE(source)-(size_t)(slash+1-source),L"ntsrv.exe");
    swprintf_s(image,ARRAYSIZE(image),L"%ls\\ntsrv.exe",directory);
    if(!CopyFileW(source,image,FALSE))return 84;
    error=common_base_srv_client_connect_current();
    if(error!=RPC_S_SERVER_UNAVAILABLE)goto done;
    if(instances)SetEnvironmentVariableW(L"T477_FRONTEND_INSTANCE_FIXTURE",L"1");
    error=start_broker(image,&broker);
    SetEnvironmentVariableW(L"T477_FRONTEND_INSTANCE_FIXTURE",NULL);
    if(error)goto done;
    stage="frontend";
    error=common_base_srv_client_start_frontend((uint64_t)(UINT_PTR)GetConsoleWindow(),TRUE,&root,&capability,&restored);
    if(error)goto done;
    stage="worker";
    error=common_base_srv_client_start_native_worker(COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&worker);
    if(!error){stage="result";error=native_worker_result(worker,capability,TRUE,FALSE,ERROR_WRITE_FAULT);}
    if(!error){puts("PASS actual RPC I/O-error reply retains exit 37/completed; consumed exactly once");failed=0;}
done:
    printf("native I/O-error fixture stage=%s status=%lu\n",stage,error);
    /* Keep the real broker alive until the fixture carrier has finished its
     * endpoint unregister calls, after reporting the direct target result. */
    if(instances && worker && WaitForSingleObject(worker,10000)!=WAIT_OBJECT_0)failed=1;
    stop_broker(&broker);
    if(worker){
        if(WaitForSingleObject(worker,10000)!=WAIT_OBJECT_0)failed=1;
        if(instances){DWORD worker_exit=1;if(!GetExitCodeProcess(worker,&worker_exit) || worker_exit)failed=1;}
        CloseHandle(worker);
    }
    if(root){if(WaitForSingleObject(root,10000)!=WAIT_OBJECT_0)failed=1;CloseHandle(root);}
    if(capability)CloseHandle(capability);if(restored)CloseHandle(restored);
    if(instances && !failed)puts("PASS actual RPC frontend identities and NTVDM VM host registry; handle reuse/retirement preserve sibling and backend completion");
    return failed;
}
int wmain(int argc,WCHAR **argv)
{
    common_base_srv_broker_run16_id=GetCurrentProcessId();
    if(argc>1 && common_base_srv_broker_parse_id(argv[1],wcslen(argv[1]),&common_base_srv_broker_run16_id)){++argv;--argc;}
    else if(argc>1 && common_base_srv_broker_parse_id(argv[argc-1],wcslen(argv[argc-1]),&common_base_srv_broker_run16_id))--argc;
    WCHAR image[MAX_PATH],command[MAX_PATH+20],*slash;
    STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION broker={0};
    HANDLE root=NULL,capability=NULL,restored=NULL,fake=NULL,owner=NULL,worker=NULL;
    DWORD error,result=0,generation=0,i;int failed=1;
    if(argc==2 && !wcscmp(argv[1],L"--cui-worker"))return result_worker();
    if(argc==2 && !wcscmp(argv[1],L"--frontend-instances"))return native_io_error(TRUE);
    if(argc==2 && !wcscmp(argv[1],L"--native-io-error"))return native_io_error(FALSE);
    if(argc==6 && !wcscmp(argv[1],L"--session"))return rejected_peer(
        (HANDLE)(UINT_PTR)wcstoul(argv[2],NULL,16),(HANDLE)(UINT_PTR)wcstoul(argv[3],NULL,16));
    if(argc==3 && !wcscmp(argv[1],L"--identity"))return identity_role(argv[2]);
    if(argc==2 && !wcscmp(argv[1],L"--startup-rejections"))return startup_failures();
    error=common_base_srv_client_connect_current();
    if(error!=RPC_S_SERVER_UNAVAILABLE){printf("FAIL existing broker/status=%lu\n",error);goto done;}
    if(!GetModuleFileNameW(NULL,image,ARRAYSIZE(image)) || !(slash=wcsrchr(image,L'\\')))goto done;
    if(wcscpy_s(slash+1,ARRAYSIZE(image)-(size_t)(slash+1-image),L"ntsrv.exe"))goto done;
    swprintf_s(command,ARRAYSIZE(command),L"\"%ls\" --id=%lu",image,common_base_srv_broker_run16_id);
    if(!CreateProcessW(image,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&broker)) {
        printf("FAIL broker CreateProcess=%lu image=%ls\n",GetLastError(),image);goto done;
    }
    CloseHandle(broker.hThread);broker.hThread=NULL;
    /* Test readiness only: production admission is blocking RPC. */
    for(i=0;i<100;++i) {
        error=common_base_srv_client_connect_current();if(!error)break;
        if(WaitForSingleObject(broker.hProcess,50)==WAIT_OBJECT_0)break;
    }
    if(error){printf("FAIL connect=%lu\n",error);goto done;}
    {
        static const WCHAR empty_environment[2]={0,0};
        static const WCHAR malformed_environment[2]={L'X',L'X'};
        HANDLE denied_worker=NULL,denied_parent=NULL;
        error=common_base_srv_client_start_vdm_worker(empty_environment,2,SW_HIDE,NULL,
            &denied_worker,&denied_parent);
        if(error!=ERROR_INVALID_STATE || denied_worker || denied_parent) {
            puts("FAIL VDM creation without original Check accepted");goto done;
        }
        error=common_base_srv_client_start_vdm_worker(malformed_environment,2,SW_HIDE,NULL,
            &denied_worker,&denied_parent);
        if(error!=ERROR_INVALID_PARAMETER || denied_worker || denied_parent) {
            puts("FAIL malformed VDM environment accepted");goto done;
        }
        puts("PASS broker VDM creation requires original Check; malformed environment denied; no exported handles");
    }
    error=common_base_srv_client_start_frontend(0,TRUE,NULL,&capability,&restored);
    if(error!=ERROR_INVALID_PARAMETER || root || capability || restored){puts("FAIL invalid output accepted");goto done;}
    error=common_base_srv_client_wait_frontend_console_restored();
    if(error){puts("FAIL request without a Console lease required a return");goto done;}
    /* Missing HWND metadata must still use the authenticated creator and
     * process/capability admission, not be rejected as a missing Console. */
    error=common_base_srv_client_start_frontend(0,TRUE,
        &root,&capability,&restored);
    if(error){printf("FAIL bootstrap=%lu\n",error);goto done;}
    if(parent_pid(GetProcessId(root))!=broker.dwProcessId){puts("FAIL frontend not created by broker");goto done;}
    error=common_base_srv_client_join_frontend(capability,NULL,&owner,&generation);
    if(error || GetProcessId(owner)!=GetProcessId(root)){puts("FAIL authenticated root identity");goto done;}
    CloseHandle(owner);owner=NULL;
    fake=CreateEventW(NULL,TRUE,FALSE,NULL);if(!fake)goto done;
    HANDLE rejected_change=NULL;
    error=common_base_srv_client_register_frontend_root(fake,&rejected_frontend,&rejected_change);
    if(rejected_change)return ERROR_INVALID_DATA;
    if(error!=ERROR_ACCESS_DENIED){puts("FAIL uncreated root registered");goto done;}
    error=common_base_srv_client_join_frontend(fake,NULL,&owner,&generation);
    if(error!=ERROR_ACCESS_DENIED || owner){puts("FAIL forged root capability accepted");goto done;}
    error=common_base_srv_client_frontend_notice(&forged_frontend,COMMON_PROTOCOL_FE_NOTICE_RESTORED);
    if(error!=ERROR_ACCESS_DENIED){puts("FAIL launcher forged restoration");goto done;}
    error=common_base_srv_client_wait_frontend_console_restored();
    if(error){printf("FAIL broker return barrier=%lu\n",error);goto done;}
    if(WaitForSingleObject(restored,0)!=WAIT_OBJECT_0){puts("FAIL missing broker restoration acknowledgement");goto done;}
    /* Reacquire the same root: its shared restoration event resets. The old
     * invocation's confirmation above must not depend on root process exit. */
    if(WaitForSingleObject(root,0)!=WAIT_TIMEOUT){puts("FAIL return killed resident frontend");goto done;}
    if(argc==2 && !wcscmp(argv[1],L"--workerless-park")) {
        if(WaitForSingleObject(root,11000)!=WAIT_TIMEOUT) {
            puts("FAIL live workerless root expired");goto done;
        }
        puts("PASS workerless root remains parked beyond the removed expiry");
        failed=0;goto done;
    }
    error=common_base_srv_client_start_native_worker(COMMON_PROTOCOL_NATIVE_LAUNCH_WIN32_CUI,&worker);
    if(error || !worker || parent_pid(GetProcessId(worker))!=broker.dwProcessId) {
        printf("FAIL native worker creation/parent=%lu\n",error);goto done;
    }
    puts("PASS authenticated service-created native worker; launcher does not create worker");
    if(argc==2 && (!wcscmp(argv[1],L"--native-worker-failure") ||
        !wcscmp(argv[1],L"--native-completed-worker-loss"))) {
        error=native_worker_result(worker,capability,!wcscmp(argv[1],L"--native-completed-worker-loss"),TRUE,0);
        if(error){printf("FAIL native worker failure receipt=%lu\n",error);goto done;}
        failed=0;goto done;
    }
    if(argc==2 && !wcscmp(argv[1],L"--worker-loss-park")) {
        HANDLE control;
        if(WaitForSingleObject(root,11000)!=WAIT_TIMEOUT) {
            puts("FAIL live worker root expired");goto done;
        }
        control=OpenProcess(PROCESS_TERMINATE|SYNCHRONIZE,FALSE,GetProcessId(worker));
        if(!control)goto done;
        if(!TerminateProcess(control,123)){CloseHandle(control);goto done;}
        WaitForSingleObject(control,5000);CloseHandle(control);
        if(WaitForSingleObject(root,11000)!=WAIT_TIMEOUT) {
            puts("FAIL worker loss armed an unapproved root expiry");goto done;
        }
        puts("PASS live worker and subsequent worker loss preserve parked frontend without an expiry");
        failed=0;goto done;
    }
    /* StartNativeWorker returns after Resume, not after worker Connect.
     * Complete real work before testing loss of an established connection;
     * killing the server immediately tests a different startup failure. */
    error=native_worker_result(worker,capability,TRUE,FALSE,0);
    if(error){printf("FAIL worker ready command=%lu\n",error);goto done;}
    TerminateProcess(broker.hProcess,123);
    if(WaitForSingleObject(broker.hProcess,5000)!=WAIT_OBJECT_0 ||
        WaitForSingleObject(root,5000)!=WAIT_OBJECT_0 || !GetExitCodeProcess(root,&result) ||
        result!=ERROR_INVALID_HANDLE){printf("FAIL broker-loss result=%lu\n",result);goto done;}
    if(WaitForSingleObject(worker,5000)!=WAIT_OBJECT_0 || !GetExitCodeProcess(worker,&result) ||
        result!=ERROR_INVALID_HANDLE){printf("FAIL native worker broker-loss result=%lu\n",result);goto done;}
    puts("PASS broker parent; authenticated root; invalid Console/capability/ack denied; RPC return barrier; broker loss");
    failed=0;
done:
    common_base_srv_client_disconnect_current();
    if(broker.hProcess){TerminateProcess(broker.hProcess,ERROR_CANCELLED);WaitForSingleObject(broker.hProcess,5000);CloseHandle(broker.hProcess);}
    if(root){if(WaitForSingleObject(root,5000)!=WAIT_OBJECT_0)TerminateProcess(root,ERROR_CANCELLED);CloseHandle(root);}
    if(worker){if(WaitForSingleObject(worker,5000)!=WAIT_OBJECT_0)TerminateProcess(worker,ERROR_CANCELLED);CloseHandle(worker);}
    if(capability)CloseHandle(capability);if(restored)CloseHandle(restored);
    if(fake)CloseHandle(fake);if(owner)CloseHandle(owner);
    return failed;
}
