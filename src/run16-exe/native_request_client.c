#include "run16-exe/native_request_client.h"
#include "common/base_srv/base_rpc_client.h"
#include "lib-win32/file/native_path.h"
DWORD run16_native_request_submit(HANDLE root_capability,const run16_native_start *start,HANDLE *target,HANDLE *receipt,DWORD *request)
{
    run16_native_start local={0};
    VDM_NATIVE view;DWORD error;
    WCHAR application[32767];
    if(!start || !target || !receipt || !request)return ERROR_INVALID_PARAMETER;
    *target=NULL;*receipt=NULL;
    *request=0;
    local=*start;
    /* The caller owns file discovery, including its own WOW64 view.
     * Preserve that selected file across a different-width worker;
     * the original command/argv text and creation contract stay intact. */
    if(local.application && *local.application) {
        error=common_native_application_path(local.application,application,ARRAYSIZE(application));
        if(error)return error;
        local.application=application;
    }
    error=native_launch_view(&view,&local);if(error)return error;
    return OpenNtBaseClientSubmitNativeRequest(OPENNT_BASE_NATIVE_REQUEST_LAUNCH,
        root_capability,&view,target,receipt,request);
}
DWORD run16_native_request_finish(DWORD request,DWORD *exit_code,DWORD *target_completed)
{
    if(!exit_code || !target_completed || !request)return ERROR_INVALID_PARAMETER;
    *exit_code=*target_completed=0;
    return OpenNtBaseClientFinishNativeRequest(request,exit_code,target_completed);
}
