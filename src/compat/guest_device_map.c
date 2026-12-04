#define WIN32_LEAN_AND_MEAN
#include "include/guest_device_map.h"
#include "include/guest_fs.h"
typedef LONG (NTAPI *query_process_fn)(HANDLE,ULONG,PVOID,ULONG,PULONG);
typedef struct device_map_query {ULONG map;BYTE type[32];} device_map_query;
typedef char query_size_must_be_36[sizeof(device_map_query)==36?1:-1];

LONG NTAPI compat_guest_query_process_information(HANDLE process,ULONG kind,
    PVOID output,ULONG length,PULONG returned)
{
    query_process_fn native_query=(query_process_fn)GetProcAddress(
        GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationProcess");
    compat_guest_drives *context=NULL,*snapshot=NULL;
    device_map_query query;DWORD error,mask;unsigned drive;LONG status;
    if(!native_query)return (LONG)0xc0000002; /* STATUS_NOT_IMPLEMENTED */
    if(kind!=23 || (process!=GetCurrentProcess() &&
        GetProcessId(process)!=GetCurrentProcessId()))
        return native_query(process,kind,output,length,returned);
    error=compat_guest_fs_select_context(&context);
    if(error){SetLastError(error);return (LONG)0xc0000001;}
    if(!compat_guest_drives_mask(context))
        return native_query(process,kind,output,length,returned);
    if(returned)*returned=sizeof(query);
    /* This binding implements the original Query, not the later EX flags ABI. */
    if(length!=sizeof(query))return (LONG)0xc0000004;
    if(!output)return (LONG)0xc000000d;
    error=compat_guest_drives_clone_context(context,&snapshot);
    if(error){SetLastError(error);return (LONG)0xc0000017;}
    status=native_query(process,kind,&query,sizeof(query),NULL);
    if(status<0)goto done;
    mask=compat_guest_drives_mask(snapshot);
    query.map|=mask;
    for(drive=0;drive<26;++drive)if(mask&(1u<<drive)){
        WCHAR root[4]={(WCHAR)(L'A'+drive),L':',L'\\',0};
        UINT type=compat_guest_drive_type(snapshot,root);
        /* Win32 DRIVE_NO_ROOT_DIR is not NT DOSDEVICE_DRIVE_CALCULATE.
         * A disappeared mapping never inherits the native same-letter type. */
        query.type[drive]=(BYTE)(type>=DRIVE_REMOVABLE && type<=DRIVE_RAMDISK?type:0);
    }
    CopyMemory(output,&query,sizeof(query));
done:
    compat_guest_drives_close(snapshot);return status;
}
