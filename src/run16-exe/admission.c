#include "admission.h"
#include "common/base-srv/scope_interface.h"
#include "lib-win32/process-image/native_image_interface.h"

/* Stop at the first target token. Its arguments belong to the application. */
int run16_exe_parse_launch_options(PCWSTR tail,run16_exe_launch_options *out)
{
    if(!out)return FALSE;
    *out=(run16_exe_launch_options){0};
    if(!tail)return FALSE;
    BOOL selected=FALSE;
    for(;;){
        tail+=wcsspn(tail,L" \t");
        if(!*tail)return FALSE;
        if(wcsncmp(tail,L"--",2)){
            out->command=tail;
            return TRUE;
        }
        size_t n=wcscspn(tail,L" \t");
        if(n==6 && !out->wait && !wmemcmp(tail,L"--wait",6))out->wait=TRUE;
        else if(!selected && common_base_srv_broker_parse_id(tail,n,&out->run16_id))selected=TRUE;
        else return FALSE;
        tail+=n;
    }
}

DWORD run16_exe_classify_native_launch_type(PCWSTR path,DWORD *type)
{
    if(!type)return ERROR_INVALID_PARAMETER;
    DWORD machine,subsystem,status=lib_win32_process_image_native_image(path,&machine,&subsystem);
    *type=status ? 0 : common_protocol_native_launch_type_from_image(machine,subsystem);
    if(status)return status;
    return *type ? 0 : ERROR_BAD_EXE_FORMAT;
}
