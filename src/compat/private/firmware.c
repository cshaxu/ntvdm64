#include "compat/include/mvdm_firmware.h"
#include <windows.h>
#include <string.h>
long mvdm_softpc_firmware_read_embedded_rom(const char *name,void *out,uint32_t capacity)
{
    static const char *const roms[][2]={
        {"bios1.rom","SOFTPC_BIOS1"},{"bios4.rom","SOFTPC_BIOS4"},{"v7vga.rom","SOFTPC_V7VGA"}
    };
    if(!name || !out)return 0;
    for(size_t i=0;i<ARRAYSIZE(roms);i++)if(!strcmp(name,roms[i][0])){
        HRSRC res=FindResourceA(NULL,roms[i][1],MAKEINTRESOURCEA(10));
        DWORD n=res?SizeofResource(NULL,res):0;
        if(!n || n>capacity)return 0;
        HGLOBAL data=LoadResource(NULL,res);
        void *src=data?LockResource(data):NULL;
        if(!src)return 0;
        memcpy(out,src,n);
        return (long)n;
    }
    return 0;
}
