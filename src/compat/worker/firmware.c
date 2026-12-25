#include <windows.h>
#include "compat/worker/mvdm_firmware_interface.h"

long mvdm_softpc_firmware_read_embedded_rom(const char *file,void *dest,uint32_t available)
{
    if(!file || !dest)return 0;
    LPCSTR id=!strcmp(file,"bios1.rom")?"SOFTPC_BIOS1":
        !strcmp(file,"bios4.rom")?"SOFTPC_BIOS4":
        !strcmp(file,"v7vga.rom")?"SOFTPC_V7VGA":NULL;
    HRSRC resource=id?FindResourceA(NULL,id,MAKEINTRESOURCEA(10)):NULL;
    DWORD length=resource?SizeofResource(NULL,resource):0;
    if(!length || available<length)return 0;
    HGLOBAL handle=LoadResource(NULL,resource);
    const void *data=handle?LockResource(handle):NULL;
    if(data)memcpy(dest,data,length);
    return data?(long)length:0;
}
