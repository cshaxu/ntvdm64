#include "image.h"

DWORD win32_process_image_machine(HANDLE process,WORD *machine)
{
    USHORT guest,host;
    if(!process || !machine)return ERROR_INVALID_PARAMETER;
    if(!IsWow64Process2(process,&guest,&host))return GetLastError();
    if(host!=IMAGE_FILE_MACHINE_AMD64 ||
       (guest && guest!=IMAGE_FILE_MACHINE_I386))return ERROR_NOT_SUPPORTED;
    *machine=guest ? guest : host;
    return ERROR_SUCCESS;
}
