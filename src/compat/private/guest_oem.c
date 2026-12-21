#include <nt.h>
#include "compat/include/guest_oem_bindings.h"

static DWORD result_oem(PCWSTR path,DWORD nchars,PSTR buffer,DWORD n)
{
    if(!nchars)return 0;
    if(nchars>=MAX_PATH+1){SetLastError(ERROR_FILENAME_EXCED_RANGE);return 0;}
    int bytes=WideCharToMultiByte(CP_OEMCP,0,path,-1,NULL,0,NULL,NULL);
    if(!bytes||(DWORD)bytes>n)return bytes;
    return WideCharToMultiByte(CP_OEMCP,0,path,-1,buffer,bytes,NULL,NULL)?bytes-1:0;
}

DWORD compat_fs_GetFullPathNameOem(PCSTR in,DWORD n,PSTR buffer,PSTR *last)
{
    WCHAR name[MAX_PATH+1];
    if(last)*last=NULL;
    WCHAR result[MAX_PATH+1],*file=NULL;
    if(!MultiByteToWideChar(CP_OEMCP,MB_ERR_INVALID_CHARS,in,-1,name,ARRAYSIZE(name)))return 0;
    DWORD count=compat_fs_GetFullPathNameW(name,ARRAYSIZE(result),result,&file);
    DWORD size=result_oem(result,count,buffer,n);
    if(last && size && size<n)
        *last=file?buffer+WideCharToMultiByte(CP_OEMCP,0,result,(int)(file-result),NULL,0,NULL,NULL):NULL;
    return size;
}

DWORD compat_fs_GetCurrentDirectoryOem(DWORD n,PSTR buffer)
{
    WCHAR result[MAX_PATH+1];
    DWORD count=compat_fs_GetCurrentDirectoryW(ARRAYSIZE(result),result);
    return result_oem(result,count,buffer,n);
}
BOOL compat_fs_SetCurrentDirectoryOem(PCSTR path)
{
    WCHAR name[MAX_PATH+1];
    return MultiByteToWideChar(CP_OEMCP,MB_ERR_INVALID_CHARS,path,-1,name,ARRAYSIZE(name))&&compat_fs_SetCurrentDirectoryW(name);
}

ULONG NTAPI guest_unicode_to_oem_size(PCUNICODE_STRING s)
{
    return 1+WideCharToMultiByte(CP_OEMCP,0,s->Buffer,s->Length/sizeof(WCHAR),NULL,0,NULL,NULL);
}

static NTSTATUS encode_oem(POEM_STRING dest,PCUNICODE_STRING s,BOOLEAN allocate,BOOL counted)
{
    if(!dest||!s||(s->Length&1)||(s->Length&&!s->Buffer))return STATUS_INVALID_PARAMETER;
    ULONG bytes=guest_unicode_to_oem_size(s)-1,n=bytes+!counted;
    if(!bytes&&s->Length)return STATUS_INVALID_PARAMETER;
    if(!n){*dest=(OEM_STRING){0};return 0;}
    if(n>USHRT_MAX)return counted?STATUS_INVALID_PARAMETER_2:STATUS_BUFFER_OVERFLOW;
    if(counted)dest->Length=(USHORT)bytes;
    if(allocate){
        dest->Buffer=HeapAlloc(GetProcessHeap(),0,n);
        if(!dest->Buffer)return STATUS_NO_MEMORY;
        dest->MaximumLength=(USHORT)n;
    }
    if(!dest->Buffer || n>dest->MaximumLength)return STATUS_BUFFER_OVERFLOW;
    BOOL replaced=FALSE;
    if(bytes && (WideCharToMultiByte(CP_OEMCP,0,s->Buffer,s->Length/sizeof(WCHAR),dest->Buffer,
           bytes,NULL,counted&&GetOEMCP()!=CP_UTF8?&replaced:NULL)!=(int)bytes || replaced)){
        if(allocate){HeapFree(GetProcessHeap(),0,dest->Buffer);dest->Buffer=NULL;}
        return replaced?STATUS_UNMAPPABLE_CHARACTER:STATUS_INVALID_PARAMETER;
    }
    dest->Length=(USHORT)bytes;
    if(!counted)dest->Buffer[bytes]=0;
    return STATUS_SUCCESS;
}
NTSTATUS NTAPI guest_unicode_to_oem(POEM_STRING dest,PCUNICODE_STRING s,BOOLEAN allocate)
{return encode_oem(dest,s,allocate,FALSE);}
NTSTATUS NTAPI guest_unicode_to_counted_oem(POEM_STRING dest,PCUNICODE_STRING s,BOOLEAN allocate)
{return encode_oem(dest,s,allocate,TRUE);}
