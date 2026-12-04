/* Setup queries the same immutable drive configuration as a new worker.
 * No process, broker or guest is started, and no second mapping is retained. */
#define WIN32_LEAN_AND_MEAN
#include "guest_path_query.h"
#include "compat/include/guest_drives.h"
#include "compat/include/system_root.h"
#include <wchar.h>

DWORD run16_guest_path_query(PCWSTR path)
{
    WCHAR ini[32768], native[32768], short_name[32768];
    char text[65536];
    compat_guest_drives *drives=NULL;
    PWSTR guest=NULL, host=NULL;
    PCWSTR output;
    HANDLE file=INVALID_HANDLE_VALUE, console=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD error, length, written, mode;
    BOOL substituted=FALSE;
    int bytes;
    if(!path || !path[0] || path[1]!=L':' || path[2]!=L'\\')
        return ERROR_BAD_PATHNAME;
    error=compat_product_path_w(L"ntvdm64.ini",ini,32768);
    if(error)goto done;
    error=compat_guest_drives_open(ini,&drives);
    if(error)goto done;
    if(drives){
        error=compat_guest_drives_resolve(drives,path,&guest,&host);
        if(error)goto done;
    }
    file=CreateFileW(host?host:path,FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,NULL);
    if(file==INVALID_HANDLE_VALUE){error=GetLastError();goto done;}
    length=GetFinalPathNameByHandleW(file,native,32768,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if(!length || length>=32768){error=length?ERROR_FILENAME_EXCED_RANGE:GetLastError();goto done;}
    /* Setup accepts local short paths. Do not reinterpret UNC/device roots. */
    if(wcsncmp(native,L"\\\\?\\",4) || native[5]!=L':'){
        error=ERROR_BAD_PATHNAME;goto done;
    }
    output=native+4;
    length=GetShortPathNameW(output,short_name,32768);
    if(!length || length>=32768){error=length?ERROR_FILENAME_EXCED_RANGE:GetLastError();goto done;}
    if(wcschr(short_name,L' ') || length+2>=32768){error=ERROR_BAD_PATHNAME;goto done;}
    short_name[length++]=L'\r';short_name[length++]=L'\n';short_name[length]=0;
    if(GetConsoleMode(console,&mode)){
        error=WriteConsoleW(console,short_name,length,&written,NULL) && written==length?
            ERROR_SUCCESS:ERROR_WRITE_FAULT;
    }else{
        bytes=WideCharToMultiByte(CP_OEMCP,WC_NO_BEST_FIT_CHARS,short_name,(int)length,
            text,sizeof(text),NULL,&substituted);
        if(!bytes || substituted){error=ERROR_NO_UNICODE_TRANSLATION;goto done;}
        error=WriteFile(console,text,(DWORD)bytes,&written,NULL) && written==(DWORD)bytes?
            ERROR_SUCCESS:ERROR_WRITE_FAULT;
    }
done:
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    compat_guest_drives_close(drives);
    return error;
}
