#include "native_image_interface.h"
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
} lib_win32_process_image_info;
C_ASSERT(sizeof(lib_win32_process_image_info)==(sizeof(void *)==8 ? 64 : 48));
NTSYSAPI NTSTATUS NTAPI NtQuerySection(HANDLE,ULONG,PVOID,SIZE_T,PSIZE_T);
NTSYSAPI ULONG NTAPI RtlNtStatusToDosErrorNoTeb(NTSTATUS);

DWORD lib_win32_process_image_native_image(PCWSTR path,DWORD *out_machine,DWORD *out_subsystem)
{
    lib_win32_process_image_info info;
    if(!out_machine || !out_subsystem)return ERROR_INVALID_PARAMETER;
    *out_machine=*out_subsystem=0;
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
    *out_machine=info.machine;
    *out_subsystem=info.subsystem;
    return ERROR_SUCCESS;
}

/* Use the process's native device path even from the opposite WOW64 view. */
DWORD lib_win32_process_image_native_process_path(HANDLE process,PWSTR out_path,DWORD capacity)
{
    static const WCHAR root[]=L"\\\\?\\GLOBALROOT";
    const DWORD prefix=ARRAYSIZE(root)-1;
    if(!out_path || !capacity)return ERROR_INVALID_PARAMETER;
    *out_path=0;
    if(!process)return ERROR_INVALID_HANDLE;
    if(capacity<=prefix+1)return ERROR_INSUFFICIENT_BUFFER;
    capacity-=prefix;
    if(!QueryFullProcessImageNameW(process,PROCESS_NAME_NATIVE,out_path+prefix,&capacity))
        return GetLastError();
    if(!capacity || out_path[prefix]!=L'\\')return ERROR_INVALID_DATA;
    CopyMemory(out_path,root,prefix*sizeof(WCHAR));
    return ERROR_SUCCESS;
}

DWORD lib_win32_process_image_native_process_image(HANDLE process,DWORD *out_machine,DWORD *out_subsystem)
{
    WCHAR path[MAX_PATH+32];
    if(!out_machine || !out_subsystem)return ERROR_INVALID_PARAMETER;
    *out_machine=*out_subsystem=0;
    DWORD error=lib_win32_process_image_native_process_path(process,path,ARRAYSIZE(path));
    return error ? error : lib_win32_process_image_native_image(path,out_machine,out_subsystem);
}
