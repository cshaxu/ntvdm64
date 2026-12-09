#define compat_guest_binary_type setup_original_binary
#define compat_guest_volume_information setup_original_volume
#define compat_guest_drive_space setup_original_space
#include "../../../src/compat/guest_files.c"
#undef compat_guest_volume_information
#undef compat_guest_drive_space
#undef compat_guest_binary_type
#include "setup_disk_trace.h"
BOOL compat_guest_volume_information(compat_guest_drives *drives,PCWSTR input,
    LPWSTR label,DWORD label_count,LPDWORD serial,LPDWORD max_component,
    LPDWORD flags,LPWSTR filesystem,DWORD filesystem_count)
{
    BOOL result=setup_original_volume(drives,input,label,label_count,serial,max_component,flags,filesystem,filesystem_count);
    setup_record("volume path=%ls result=%d error=%lu filesystem=%ls",input,result,GetLastError(),result&&filesystem?filesystem:L"");
    return result;
}
BOOL compat_guest_drive_space(compat_guest_drives *drives,PCWSTR input,
    LPDWORD sectors,LPDWORD bytes,LPDWORD available,LPDWORD total)
{
    BOOL result=setup_original_space(drives,input,sectors,bytes,available,total);
    setup_record("space path=%ls result=%d sectors=%lu bytes=%lu available=%lu total=%lu",input,result,result?*sectors:0,result?*bytes:0,result?*available:0,result?*total:0);
    return result;
}

BOOL compat_guest_binary_type(compat_guest_drives *drives,PCWSTR input,LPDWORD type)
{
    BOOL result=setup_original_binary(drives,input,type);
    setup_record("binary path=%ls result=%d type=%lu error=%lu",input,result,result?*type:999,GetLastError());
    return result;
}
