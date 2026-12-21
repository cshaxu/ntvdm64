#include "native_image.h"
#include <winternl.h>

/* SectionImageInformation (ntmmapi.h). Keep the kernel layout on both ABIs. */
typedef struct {
    PVOID entry;
    ULONG zero_bits;
    SIZE_T reserve,commit;
    ULONG subsystem,version,gp;
    USHORT characteristics,dll_flags,machine;
    BYTE code,flags;
    ULONG loader_flags,file_size,checksum;
} image_info;
C_ASSERT(sizeof(image_info)==(sizeof(void *)==8 ? 64 : 48));
NTSYSAPI NTSTATUS NTAPI NtQuerySection(HANDLE,ULONG,PVOID,SIZE_T,PSIZE_T);
NTSYSAPI ULONG NTAPI RtlNtStatusToDosErrorNoTeb(NTSTATUS);

DWORD win32_native_image(PCWSTR path,DWORD *machine,DWORD *subsystem)
{
    image_info info;
    if(!machine || !subsystem)return ERROR_INVALID_PARAMETER;
    *machine=*subsystem=0;
    if(!path || !*path)return ERROR_INVALID_PARAMETER;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
        NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return GetLastError();
    HANDLE mapping=CreateFileMappingW(file,NULL,PAGE_READONLY|SEC_IMAGE,0,0,NULL);
    DWORD error=mapping ? ERROR_SUCCESS : GetLastError();
    CloseHandle(file);
    if(!mapping)return error;
    NTSTATUS status=NtQuerySection(mapping,1,&info,sizeof(info),NULL);
    CloseHandle(mapping);
    if(status<0)return RtlNtStatusToDosErrorNoTeb(status);
    if(info.characteristics&IMAGE_FILE_DLL)return ERROR_BAD_EXE_FORMAT;
    if((info.machine!=IMAGE_FILE_MACHINE_I386 && info.machine!=IMAGE_FILE_MACHINE_AMD64) ||
       (info.subsystem!=IMAGE_SUBSYSTEM_WINDOWS_CUI && info.subsystem!=IMAGE_SUBSYSTEM_WINDOWS_GUI))
        return ERROR_NOT_SUPPORTED;
    *machine=info.machine;
    *subsystem=info.subsystem;
    return ERROR_SUCCESS;
}

/* Use the process's native device path even from the opposite WOW64 view. */
DWORD win32_native_process_path(HANDLE process,PWSTR path,DWORD capacity)
{
    static const WCHAR root[]=L"\\\\?\\GLOBALROOT";
    const DWORD prefix=ARRAYSIZE(root)-1;
    if(!path || !capacity)return ERROR_INVALID_PARAMETER;
    *path=0;
    if(!process)return ERROR_INVALID_HANDLE;
    if(capacity<=prefix+1)return ERROR_INSUFFICIENT_BUFFER;
    capacity-=prefix;
    if(!QueryFullProcessImageNameW(process,PROCESS_NAME_NATIVE,path+prefix,&capacity))
        return GetLastError();
    if(!capacity || path[prefix]!=L'\\')return ERROR_INVALID_DATA;
    CopyMemory(path,root,prefix*sizeof(WCHAR));
    return ERROR_SUCCESS;
}

DWORD win32_native_process_image(HANDLE process,DWORD *machine,DWORD *subsystem)
{
    WCHAR path[MAX_PATH+32];
    if(!machine || !subsystem)return ERROR_INVALID_PARAMETER;
    *machine=*subsystem=0;
    DWORD error=win32_native_process_path(process,path,ARRAYSIZE(path));
    return error ? error : win32_native_image(path,machine,subsystem);
}
