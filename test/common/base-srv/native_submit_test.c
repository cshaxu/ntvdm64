/* Launcher-only unit with substituted authenticated RPC. Real broker role,
 * version and typed-object rejection remain monitor_rpc_test's responsibility.
 * No old native control pipe or numeric reply DTO is emulated here. */
#include <windows.h>
#include <stdio.h>
#include "common/base-srv/launcher_interface.h"
#include <wchar.h>

static DWORD common_base_srv_test_scenario,common_base_srv_test_final_status,common_base_srv_test_created;
static HANDLE common_base_srv_test_final_ready,common_base_srv_test_final_permission,common_base_srv_test_completion_thread;
static DWORD WINAPI common_base_srv_test_complete_target(void *context)
{
    HANDLE target=context;DWORD error=ERROR_SUCCESS;
    if(WaitForSingleObject(target,5000)!=WAIT_OBJECT_0 ||
        WaitForSingleObject(common_base_srv_test_final_permission,5000)!=WAIT_OBJECT_0)error=ERROR_TIMEOUT;
    if(!error) {
        common_base_srv_test_final_status=common_base_srv_test_scenario==7 ? ERROR_WRITE_FAULT : common_base_srv_test_scenario==8 ? ERROR_BROKEN_PIPE : ERROR_SUCCESS;
        if(!SetEvent(common_base_srv_test_final_ready))error=GetLastError();
    }
    CloseHandle(target);return error;
}
DWORD common_base_srv_client_submit_native_request(DWORD operation,HANDLE capability,VDM_NATIVE *v,
    HANDLE *target,HANDLE *receipt,DWORD *request)
{
    static const DWORD errors[]={0,ERROR_ACCESS_DENIED,ERROR_REVISION_MISMATCH,
        ERROR_INVALID_DATA,ERROR_BROKEN_PIPE,RPC_S_SERVER_UNAVAILABLE};
    PROCESS_INFORMATION process={0};
    DWORD error;
    *target=*receipt=NULL;*request=0;
    if(capability!=(HANDLE)1)return ERROR_ACCESS_DENIED;
    if(operation!=COMMON_CODEC_NATIVE_REQUEST_LAUNCH)return ERROR_INVALID_PARAMETER;
    if(common_codec_native_launch_validate(v))return ERROR_INVALID_DATA;
    if(common_base_srv_test_scenario<6 && errors[common_base_srv_test_scenario])return errors[common_base_srv_test_scenario];
    /* The launcher emits a borrowed command view. CreateProcess may edit
     * its argument, so give it an owned copy. No worker or UI is involved. */
    STARTUPINFOW info={sizeof(info)};
    WCHAR command[2*MAX_PATH];
    if(wcscpy_s(command,ARRAYSIZE(command),v->fields[1].data))return ERROR_INVALID_DATA;
    if(!CreateProcessW(v->fields[0].data,command,NULL,NULL,FALSE,CREATE_NO_WINDOW|CREATE_UNICODE_ENVIRONMENT,
        v->fields[3].data,v->fields[2].data,&info,&process))return GetLastError();
    ++common_base_srv_test_created;CloseHandle(process.hThread);
    *target=process.hProcess;*request=91;
    *receipt=CreateEventW(NULL,TRUE,common_base_srv_test_scenario<6,NULL);
    if(!*receipt){error=GetLastError();CloseHandle(*target);*target=NULL;*request=0;return error;}
    if(common_base_srv_test_scenario>=6 && common_base_srv_test_scenario<=8) {
        HANDLE owned=NULL;
        if(!DuplicateHandle(GetCurrentProcess(),*target,GetCurrentProcess(),&owned,SYNCHRONIZE,FALSE,0))return GetLastError();
        common_base_srv_test_completion_thread=CreateThread(NULL,0,common_base_srv_test_complete_target,owned,0,NULL);
        if(!common_base_srv_test_completion_thread){error=GetLastError();CloseHandle(owned);return error;}
    }
    return ERROR_SUCCESS;
}
DWORD common_base_srv_client_finish_native_request(DWORD request,DWORD *exit_code,DWORD *target_completed)
{
    if(request!=91 || !exit_code || !target_completed)return ERROR_INVALID_PARAMETER;
    if(common_base_srv_test_scenario==12){*exit_code=*target_completed=0;return ERROR_PROCESS_ABORTED;}
    if(WaitForSingleObject(common_base_srv_test_final_ready,5000)!=WAIT_OBJECT_0)return ERROR_TIMEOUT;
    *exit_code=37;*target_completed=TRUE;return common_base_srv_test_final_status;
}
int main(void)
{
    WCHAR image[MAX_PATH],command[2*MAX_PATH],directory[MAX_PATH];LPWCH environment;
    common_codec_run16_native_start start={0};
    DWORD expected[]={0,ERROR_ACCESS_DENIED,ERROR_REVISION_MISMATCH,ERROR_INVALID_DATA,
        ERROR_BROKEN_PIPE,RPC_S_SERVER_UNAVAILABLE};
    if(!GetEnvironmentVariableW(L"COMSPEC",image,MAX_PATH) || !GetCurrentDirectoryW(MAX_PATH,directory))return 1;
    environment=GetEnvironmentStringsW();if(!environment)return 1;
    swprintf_s(command,2*MAX_PATH,L"\"%ls\" /d /c exit 37",image);
    start.application=image;start.command=command;start.directory=directory;start.environment=environment;
    /* Launcher authority slots must be stripped before copied RPC submission. */
    start.capabilities[0]=(HANDLE)123;start.capabilities[1]=(HANDLE)456;
    {
        HANDLE target=NULL,receipt=NULL;DWORD request=0,before=common_base_srv_test_created;
        if(common_base_srv_launcher_submit((HANDLE)1,NULL,&target,&receipt,&request)!=ERROR_INVALID_PARAMETER ||
            common_base_srv_test_created!=before)return 13; /* Parent reacquisition belongs to NTSRV. */
    }
    for(common_base_srv_test_scenario=0;common_base_srv_test_scenario<6;++common_base_srv_test_scenario) {
        HANDLE target=NULL,receipt=NULL;DWORD error,result=0,request=0,before=common_base_srv_test_created;
        error=common_base_srv_launcher_submit((HANDLE)1,&start,&target,&receipt,&request);
        printf("native submission scenario=%lu error=%lu expected=%lu\n",common_base_srv_test_scenario,error,expected[common_base_srv_test_scenario]);
        if(error!=expected[common_base_srv_test_scenario])return 2;
        if(!error) {
            if(!target || !receipt || request!=91 || WaitForSingleObject(target,5000)!=WAIT_OBJECT_0 ||
                !GetExitCodeProcess(target,&result) || result!=37)return 3;
            CloseHandle(target);CloseHandle(receipt);
        } else if(target || receipt || request || common_base_srv_test_created!=before)return 4;
    }
    for(common_base_srv_test_scenario=6;common_base_srv_test_scenario<=8;++common_base_srv_test_scenario) {
        HANDLE target=NULL,receipt=NULL;DWORD result,error,request=0,completed=0,thread_result;
        DWORD wanted=common_base_srv_test_scenario==6 ? 0 : common_base_srv_test_scenario==7 ? ERROR_WRITE_FAULT : ERROR_BROKEN_PIPE;
        common_base_srv_test_final_ready=CreateEventW(NULL,TRUE,FALSE,NULL);common_base_srv_test_final_permission=CreateEventW(NULL,TRUE,FALSE,NULL);
        if(!common_base_srv_test_final_ready || !common_base_srv_test_final_permission)return 5;
        error=common_base_srv_launcher_submit((HANDLE)1,&start,&target,&receipt,&request);
        if(error || WaitForSingleObject(target,5000)!=WAIT_OBJECT_0 ||
            !GetExitCodeProcess(target,&result) || result!=37)return 6;
        if(WaitForSingleObject(common_base_srv_test_final_ready,0)!=WAIT_TIMEOUT || WaitForSingleObject(receipt,0)!=WAIT_TIMEOUT)return 7;
        if(!SetEvent(common_base_srv_test_final_permission))return 8;
        result=0;error=common_base_srv_client_finish_native_request(request,&result,&completed);
        if(error!=wanted || result!=37 || !completed ||
            WaitForSingleObject(common_base_srv_test_completion_thread,5000)!=WAIT_OBJECT_0 ||
            !GetExitCodeThread(common_base_srv_test_completion_thread,&thread_result) || thread_result)return 9;
        printf("PASS final presentation case=%lu status=%lu target=37\n",common_base_srv_test_scenario,error);
        CloseHandle(common_base_srv_test_completion_thread);CloseHandle(target);CloseHandle(receipt);
        CloseHandle(common_base_srv_test_final_ready);CloseHandle(common_base_srv_test_final_permission);
    }
    common_base_srv_test_scenario=12;
    {
        DWORD result=99,completed=99;
        if(common_base_srv_client_finish_native_request(91,&result,&completed)!=ERROR_PROCESS_ABORTED || result || completed)return 11;
        puts("PASS broker failure returned with cleared result, no dead-channel read");
    }
    FreeEnvironmentStringsW(environment);
    puts("PASS client-only RPC submission, authority stripping, real exit 37, I/O barrier and errors; no parent-resume entry");
    return 0;
}
