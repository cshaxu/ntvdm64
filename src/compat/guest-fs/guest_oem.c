#include "../xp-abi/nt.h"
#include "compat/include/guest_oem_bindings.h"

ULONG NTAPI compat_guest_fs_unicode_to_oem_size(PCUNICODE_STRING text)
{
    int count=text->Length/2;
    return count?1u+WideCharToMultiByte(CP_OEMCP,0,text->Buffer,count,NULL,0,NULL,NULL):1u;
}
static NTSTATUS compat_guest_fs_convert(PCUNICODE_STRING text,POEM_STRING output,BOOLEAN own,BOOL terminate)
{
    if(!text || !output || text->Length%2 || (!text->Buffer && text->Length))return STATUS_INVALID_PARAMETER;
    ULONG len=compat_guest_fs_unicode_to_oem_size(text)-1,need=len+terminate;
    if(text->Length && !len)return STATUS_INVALID_PARAMETER;
    if(need>MAXWORD)return terminate?STATUS_BUFFER_OVERFLOW:STATUS_INVALID_PARAMETER_2;
    if(!need){*output=(OEM_STRING){0};return STATUS_SUCCESS;}
    if(!terminate)output->Length=(USHORT)len;
    if(own){
        output->Buffer=HeapAlloc(GetProcessHeap(),0,need);
        if(!output->Buffer)return STATUS_NO_MEMORY;
        output->MaximumLength=(USHORT)need;
    }else if(!output->Buffer || output->MaximumLength<need)return STATUS_BUFFER_OVERFLOW;
    BOOL loss=FALSE;
    BOOL *check=terminate || GetOEMCP()==CP_UTF8?NULL:&loss;
    int used=len?WideCharToMultiByte(CP_OEMCP,0,text->Buffer,text->Length/2,output->Buffer,len,NULL,check):0;
    if(loss || (ULONG)used!=len){
        if(own){HeapFree(GetProcessHeap(),0,output->Buffer);output->Buffer=NULL;}
        return loss?STATUS_UNMAPPABLE_CHARACTER:STATUS_INVALID_PARAMETER;
    }
    output->Length=(USHORT)len;
    if(terminate)output->Buffer[len]='\0';
    return STATUS_SUCCESS;
}
NTSTATUS NTAPI compat_guest_fs_unicode_to_oem(POEM_STRING o,PCUNICODE_STRING s,BOOLEAN alloc){return compat_guest_fs_convert(s,o,alloc,TRUE);}
NTSTATUS NTAPI compat_guest_fs_unicode_to_counted_oem(POEM_STRING o,PCUNICODE_STRING s,BOOLEAN alloc){return compat_guest_fs_convert(s,o,alloc,FALSE);}
