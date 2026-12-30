/* Exercise the production launcher's borrowed request at its two boundaries. */
#include <stdio.h>
#include <wchar.h>
#include "common/base-srv/launcher_interface.h"
#include "lib-win32/file/native_path_interface.h"

static DWORD common_base_srv_test_status,common_base_srv_test_calls;

DWORD lib_win32_file_native_application_path(PCWSTR image,PWSTR path,DWORD capacity)
{
    if(wcscmp(image,L"tool.exe"))return ERROR_FILE_NOT_FOUND;
    return wcscpy_s(path,capacity,L"C:\\apps\\tool.exe") ? ERROR_INSUFFICIENT_BUFFER : ERROR_SUCCESS;
}

DWORD common_base_srv_client_submit_native_request(DWORD operation,HANDLE capability,VDM_NATIVE *v,
    HANDLE *target,HANDLE *receipt,DWORD *request)
{
    ++common_base_srv_test_calls;
    if(operation!=COMMON_CODEC_NATIVE_REQUEST_LAUNCH || capability!=(HANDLE)1 ||
       *target || *receipt || *request || common_codec_native_launch_validate(v) ||
       wcscmp(v->fields[0].data,L"C:\\apps\\tool.exe") || wcscmp(v->fields[1].data,L"tool.exe /q") ||
       wcscmp(v->fields[2].data,L"C:\\work") || wcscmp(v->fields[3].data,L"KEY=value") ||
       v->console_mask || v->standard[0] || v->standard[1] || v->standard[2])
        return ERROR_INVALID_PARAMETER;
    if(common_base_srv_test_status)return common_base_srv_test_status;
    *target=(HANDLE)2;
    *receipt=(HANDLE)3;
    *request=91;
    return ERROR_SUCCESS;
}

int main(void)
{
    const DWORD statuses[]={0,ERROR_ACCESS_DENIED,ERROR_REVISION_MISMATCH,
        ERROR_INVALID_DATA,ERROR_BROKEN_PIPE,RPC_S_SERVER_UNAVAILABLE};
    common_codec_run16_native_start start={0};
    HANDLE target=NULL,receipt=NULL;
    DWORD request=0;
    if(common_base_srv_launcher_submit((HANDLE)1,NULL,&target,&receipt,&request)!=ERROR_INVALID_PARAMETER ||
       common_base_srv_test_calls)return 1;
    start.application=L"missing.exe";
    start.command=L"tool.exe /q";
    start.directory=L"C:\\work";
    start.environment=L"KEY=value\0";
    start.capabilities[0]=(HANDLE)123;
    start.capabilities[1]=(HANDLE)456;
    if(common_base_srv_launcher_submit((HANDLE)1,&start,&target,&receipt,&request)!=ERROR_FILE_NOT_FOUND ||
       common_base_srv_test_calls)return 2;
    start.application=L"tool.exe";
    for(DWORD i=0;i<ARRAYSIZE(statuses);++i) {
        target=receipt=INVALID_HANDLE_VALUE;
        request=99;
        common_base_srv_test_status=statuses[i];
        DWORD error=common_base_srv_launcher_submit((HANDLE)1,&start,&target,&receipt,&request);
        if(error!=statuses[i] || common_base_srv_test_calls!=i+1)return 3;
        if(error) {
            if(target || receipt || request)return 4;
        } else if(target!=(HANDLE)2 || receipt!=(HANDLE)3 || request!=91)return 5;
    }
    puts("PASS client-only RPC submission, normalized path, authority stripping and errors");
    return 0;
}
