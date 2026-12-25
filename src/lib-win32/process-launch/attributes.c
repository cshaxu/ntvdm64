#include "attributes_interface.h"
DWORD lib_win32_process_launch_attributes_init(lib_win32_process_launch_attributes *state,DWORD_PTR key,void *value,SIZE_T size)
{
    SIZE_T bytes=0;
    if(!state)return ERROR_INVALID_PARAMETER;
    if(state->list || state->initialized)return ERROR_INVALID_STATE;
    InitializeProcThreadAttributeList(NULL,1,0,&bytes);
    if(!bytes)return GetLastError();
    state->list=HeapAlloc(GetProcessHeap(),0,bytes);
    if(!state->list)return ERROR_NOT_ENOUGH_MEMORY;
    state->initialized=InitializeProcThreadAttributeList(state->list,1,0,&bytes);
    if(!state->initialized)return GetLastError();
    return !key || UpdateProcThreadAttribute(state->list,0,key,value,size,NULL,NULL) ? ERROR_SUCCESS : GetLastError();
}
void lib_win32_process_launch_attributes_destroy(lib_win32_process_launch_attributes *state)
{
    if(!state || !state->list)return;
    if(state->initialized)DeleteProcThreadAttributeList(state->list);
    HeapFree(GetProcessHeap(),0,state->list);
    *state=(lib_win32_process_launch_attributes){0};
}
