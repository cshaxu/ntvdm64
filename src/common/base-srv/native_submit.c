#include "launcher_interface.h"
#include "lib-win32/file/native_path_interface.h"

DWORD common_base_srv_launcher_submit(HANDLE cap,const common_codec_run16_native_start *start,HANDLE *target,HANDLE *receipt,DWORD *request)
{
    VDM_NATIVE view;
    WCHAR path[32767];
    if(!start || !target || !receipt || !request)return ERROR_INVALID_PARAMETER;
    *target=*receipt=NULL;
    *request=0;
    common_codec_run16_native_start input=*start;
    if(input.application && *input.application){
        DWORD error=lib_win32_file_native_application_path(input.application,path,ARRAYSIZE(path));
        if(error)return error;
        input.application=path;
    }
    DWORD e=common_codec_native_launch_view(&view,&input);
    if(e)return e;
    return common_base_srv_client_submit_native_request(COMMON_CODEC_NATIVE_REQUEST_LAUNCH,cap,&view,target,receipt,request);
}
