#include "launcher.h"
#include "lib-win32/file/native_path_interface.h"

DWORD launcher_submit(HANDLE cap,const run16_native_start *start,HANDLE *target,HANDLE *receipt,DWORD *request)
{
    VDM_NATIVE view;
    WCHAR path[32767];
    if(!start || !target || !receipt || !request)return ERROR_INVALID_PARAMETER;
    *target=*receipt=NULL;
    *request=0;
    run16_native_start input=*start;
    if(input.application && *input.application){
        DWORD error=lib_win32_file_native_application_path(input.application,path,ARRAYSIZE(path));
        if(error)return error;
        input.application=path;
    }
    DWORD e=native_launch_view(&view,&input);
    if(e)return e;
    return OpenNtBaseClientSubmitNativeRequest(OPENNT_BASE_NATIVE_REQUEST_LAUNCH,cap,&view,target,receipt,request);
}
