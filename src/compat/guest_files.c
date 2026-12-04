#define WIN32_LEAN_AND_MEAN
#include "include/guest_files.h"
#include <wchar.h>

PWSTR compat_guest_file_name_to_wide(LPCSTR input,UINT page)
{
    int count;PWSTR output;DWORD error;
    if(!input){SetLastError(ERROR_INVALID_PARAMETER);return NULL;}
    count=MultiByteToWideChar(page,0,input,-1,NULL,0);
    if(!count)return NULL;
    output=HeapAlloc(GetProcessHeap(),0,(SIZE_T)count*sizeof(WCHAR));
    if(!output){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return NULL;}
    if(!MultiByteToWideChar(page,0,input,-1,output,count)){
        error=GetLastError();HeapFree(GetProcessHeap(),0,output);SetLastError(error);
        return NULL;
    }
    return output;
}

BOOL compat_guest_binary_type(compat_guest_drives *context,PCWSTR input,LPDWORD type)
{
    PWSTR guest=NULL,host=NULL;
    DWORD error=compat_guest_drives_resolve(context,input,&guest,&host);
    BOOL result=FALSE;
    if(!error){result=GetBinaryTypeW(host,type);error=GetLastError();}
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    SetLastError(error);return result;
}

/* Keep the native prefix/unique-number and create-versus-name-only contract.
 * Only the directory is resolved. The returned name uses the saved guest
 * directory, never a reverse search through potentially aliased drive roots.
 * Both guest and backing paths must fit the native GetTempFileName contract. */
UINT compat_guest_temp_name(compat_guest_drives *drives,PCWSTR directory,
    PCWSTR prefix,UINT unique,PWSTR output)
{
    PWSTR guest=NULL,host=NULL;
    WCHAR generated[MAX_PATH];
    PCWSTR leaf;
    size_t length;DWORD error;UINT result=0;
    if(!directory || !prefix || !output){
        SetLastError(ERROR_INVALID_PARAMETER);return 0;
    }
    error=compat_guest_drives_resolve(drives,directory,&guest,&host);
    if(error)goto done;
    length=wcslen(guest);
    if(length>MAX_PATH-14 || wcslen(host)>MAX_PATH-14){
        error=ERROR_FILENAME_EXCED_RANGE;goto done;
    }
    result=GetTempFileNameW(host,prefix,unique,generated);
    error=GetLastError();
    if(!result)goto done;
    leaf=wcsrchr(generated,L'\\');
    if(!leaf || wcslen(leaf+1)>12){
        if(!unique)DeleteFileW(generated);
        result=0;error=ERROR_INVALID_DATA;goto done;
    }
    CopyMemory(output,guest,length*sizeof(WCHAR));
    if(length && output[length-1]!=L'\\')output[length++]=L'\\';
    wcscpy_s(output+length,MAX_PATH-length,leaf+1);
done:
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    SetLastError(error);return result;
}

DWORD compat_guest_temp_create(compat_guest_drives *drives,PCWSTR directory,
    PWSTR *guest_name,HANDLE *file)
{
    static volatile LONG sequence;
    PWSTR guest=NULL,host=NULL,name=NULL,backing=NULL;
    DWORD error,attributes,attempt;
    size_t guest_length,host_length;
    SECURITY_ATTRIBUTES security={sizeof(security),NULL,TRUE};
    if(!guest_name || !file)return ERROR_INVALID_PARAMETER;
    *guest_name=NULL;*file=INVALID_HANDLE_VALUE;
    error=compat_guest_drives_resolve(drives,directory,&guest,&host);
    if(error)return error;
    attributes=GetFileAttributesW(host);
    if(attributes==INVALID_FILE_ATTRIBUTES){error=GetLastError();goto done;}
    if(!(attributes&FILE_ATTRIBUTE_DIRECTORY)){error=ERROR_DIRECTORY;goto done;}
    guest_length=wcslen(guest);host_length=wcslen(host);
    /* One optional separator, an 8.3 name, and its terminator. */
    if(guest_length+14>32768 || host_length+14>32768){
        error=ERROR_FILENAME_EXCED_RANGE;goto done;
    }
    name=HeapAlloc(GetProcessHeap(),0,(guest_length+14)*sizeof(WCHAR));
    backing=HeapAlloc(GetProcessHeap(),0,(host_length+14)*sizeof(WCHAR));
    if(!name || !backing){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    error=ERROR_FILE_EXISTS;
    for(attempt=0;attempt<256;++attempt){
        DWORD number=((DWORD)InterlockedIncrement(&sequence)^GetCurrentProcessId()^
            GetTickCount())&0x0fffffffu;
        swprintf_s(name,guest_length+14,L"%ls%lsT%07lX.TMP",guest,
            guest[guest_length-1]==L'\\'?L"":L"\\",number);
        swprintf_s(backing,host_length+14,L"%ls%lsT%07lX.TMP",host,
            host[host_length-1]==L'\\'?L"":L"\\",number);
        *file=CreateFileW(backing,GENERIC_READ|GENERIC_WRITE,
            FILE_SHARE_READ|FILE_SHARE_WRITE,&security,CREATE_NEW,
            FILE_ATTRIBUTE_TEMPORARY,NULL);
        if(*file!=INVALID_HANDLE_VALUE){*guest_name=name;name=NULL;error=0;break;}
        error=GetLastError();
        if(error!=ERROR_FILE_EXISTS && error!=ERROR_ALREADY_EXISTS)break;
    }
done:
    compat_guest_drives_free(name);compat_guest_drives_free(backing);
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    return error;
}

/* One output convention for all guest path-returning APIs. Do not expose the
 * backing name or infer a guest letter by reverse-matching host directories. */
static DWORD path_result(PWSTR value,DWORD error,DWORD capacity,PWSTR output,
    PWSTR *file_part)
{
    size_t length;DWORD result=0;
    if(file_part)*file_part=NULL;
    if(error)goto done;
    length=wcslen(value);
    if(length>=MAXDWORD){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    if(capacity<=length){result=(DWORD)length+1;goto done;}
    if(!output){error=ERROR_INVALID_PARAMETER;goto done;}
    CopyMemory(output,value,(length+1)*sizeof(WCHAR));
    if(file_part){
        PWSTR last=wcsrchr(output,L'\\');
        if(last && last[1])*file_part=last+1;
    }
    result=(DWORD)length;
done:
    compat_guest_drives_free(value);
    if(error)SetLastError(error);
    return result;
}

DWORD compat_guest_full_path(compat_guest_drives *drives,PCWSTR input,
    DWORD capacity,PWSTR output,PWSTR *file_part)
{
    PWSTR guest=NULL,host=NULL;
    DWORD error=compat_guest_drives_resolve(drives,input,&guest,&host);
    compat_guest_drives_free(host);
    return path_result(guest,error,capacity,output,file_part);
}


DWORD compat_guest_search_path_list(compat_guest_drives *drives,PCWSTR paths,
    PCWSTR name,PCWSTR extension,DWORD capacity,PWSTR output,PWSTR *part)
{
    compat_guest_drives *snapshot=NULL;
    PWSTR leaf=NULL,candidate=NULL,guest=NULL,host=NULL;
    PCWSTR cursor,end,base;
    size_t length,extra,prefix,total;DWORD error=ERROR_FILE_NOT_FOUND,result;
    BOOL qualified;
    if(part)*part=NULL;
    if(!drives || !paths || !name || !*name){
        SetLastError(ERROR_INVALID_PARAMETER);return 0;
    }
    base=name;
    for(cursor=name;*cursor;++cursor)
        if(*cursor==L'\\' || *cursor==L'/' || *cursor==L':')base=cursor+1;
    qualified=name[0]==L'\\' || name[0]==L'/' || name[1]==L':';
    if(!*base || wcspbrk(name,L"*?")){
        SetLastError(ERROR_INVALID_NAME);return 0;
    }
    length=wcslen(name);
    extra=extension && !wcschr(base,L'.')?wcslen(extension):0;
    if(length>=32768 || extra>=32768-length){
        SetLastError(ERROR_FILENAME_EXCED_RANGE);return 0;
    }
    leaf=HeapAlloc(GetProcessHeap(),0,(length+extra+1)*sizeof(WCHAR));
    candidate=HeapAlloc(GetProcessHeap(),0,32768*sizeof(WCHAR));
    if(!leaf || !candidate){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    CopyMemory(leaf,name,length*sizeof(WCHAR));
    if(extra)CopyMemory(leaf+length,extension,extra*sizeof(WCHAR));
    leaf[length+extra]=0;length+=extra;
    error=compat_guest_drives_clone_context(drives,&snapshot);
    if(error)goto done;
    cursor=paths;
    for(;;){
        DWORD attributes;
        if(!qualified && !*cursor){error=ERROR_FILE_NOT_FOUND;goto done;}
        end=wcschr(cursor,L';');
        if(!end)end=cursor+wcslen(cursor);
        prefix=qualified?0:(size_t)(end-cursor);
        total=prefix+length;
        if(prefix && cursor[prefix-1]!=L'\\' && cursor[prefix-1]!=L'/' &&
            cursor[prefix-1]!=L':')++total;
        if(total>=32768){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
        if(prefix)CopyMemory(candidate,cursor,prefix*sizeof(WCHAR));
        if(prefix && candidate[prefix-1]!=L'\\' && candidate[prefix-1]!=L'/' &&
            candidate[prefix-1]!=L':')
            candidate[prefix++]=L'\\';
        CopyMemory(candidate+prefix,leaf,(length+1)*sizeof(WCHAR));
        error=compat_guest_drives_resolve(snapshot,candidate,&guest,&host);
        if(error){
            if(error!=ERROR_INVALID_NAME || qualified)goto done;
            goto next_candidate;
        }
        attributes=GetFileAttributesW(host);
        error=attributes==INVALID_FILE_ATTRIBUTES?GetLastError():ERROR_FILE_NOT_FOUND;
        compat_guest_drives_free(host);host=NULL;
        if(attributes!=INVALID_FILE_ATTRIBUTES){
            error=0;goto done;
        }
next_candidate:
        compat_guest_drives_free(guest);guest=NULL;
        if(error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND &&
            error!=ERROR_INVALID_NAME)goto done;
        if(qualified || !*end){error=ERROR_FILE_NOT_FOUND;goto done;}
        cursor=end+1;
    }
done:
    compat_guest_drives_free(host);
    compat_guest_drives_close(snapshot);
    HeapFree(GetProcessHeap(),0,leaf);HeapFree(GetProcessHeap(),0,candidate);
    result=path_result(guest,error,capacity,output,part);
    return result;
}

DWORD compat_guest_current_directory(compat_guest_drives *drives,
    DWORD capacity,PWSTR output)
{
    PWSTR guest=NULL;
    DWORD error=compat_guest_drives_get_directory(drives,&guest);
    return path_result(guest,error,capacity,output,NULL);
}

DWORD compat_guest_short_path(compat_guest_drives *drives,PCWSTR input,
    PWSTR output,DWORD capacity)
{
    PWSTR guest=NULL;
    DWORD error=compat_guest_drives_short_path(drives,input,&guest);
    return path_result(guest,error,capacity,output,NULL);
}

static PWSTR host_path(compat_guest_drives *drives,PCWSTR input)
{
    PWSTR guest=NULL,host=NULL;
    DWORD error=compat_guest_drives_resolve(drives,input,&guest,&host);
    compat_guest_drives_free(guest);
    if(error){SetLastError(error);return NULL;}
    return host;
}

static void release_path(PWSTR host,DWORD error)
{
    compat_guest_drives_free(host);
    SetLastError(error);
}

HANDLE compat_guest_file_open(compat_guest_drives *context,
    compat_guest_open_provider provider,LPCWSTR name,DWORD access,DWORD sharing,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file,
    BOOL dos_read_attributes)
{
    PWSTR guest=NULL,host=NULL;PCWSTR actual=name;
    HANDLE result;DWORD error;
    if(!name){SetLastError(ERROR_INVALID_PARAMETER);return INVALID_HANDLE_VALUE;}
    if(context){
        typedef ULONG (NTAPI *device_name_fn)(PCWSTR);
        device_name_fn device_name=(device_name_fn)GetProcAddress(
            GetModuleHandleW(L"ntdll.dll"),"RtlIsDosDeviceName_U");
        BOOL endpoint=!_wcsicmp(name,L"CONIN$") || !_wcsicmp(name,L"CONOUT$");
        if(!device_name){SetLastError(ERROR_PROC_NOT_FOUND);return INVALID_HANDLE_VALUE;}
        if(!endpoint && ((name[0]==L'\\' && name[1]==L'\\') || !device_name(name))){
            error=compat_guest_drives_resolve(context,name,&guest,&host);
            compat_guest_drives_free(guest);
            if(error){SetLastError(error);return INVALID_HANDLE_VALUE;}
            actual=host;
        }
    }
    /* Resolve exactly once. OEM's optional access retry targets the same file. */
    if(!provider)provider=CreateFileW;
    result=provider(actual,dos_read_attributes && access==GENERIC_READ?
        access|FILE_WRITE_ATTRIBUTES:access,sharing,security,disposition,flags,template_file);
    if(result==INVALID_HANDLE_VALUE && dos_read_attributes && access==GENERIC_READ)
        result=provider(actual,access,sharing,security,disposition,flags,template_file);
    error=GetLastError();compat_guest_drives_free(host);SetLastError(error);
    return result;
}

HANDLE compat_guest_file_create(compat_guest_drives *drives,PCWSTR input,
    DWORD access,DWORD sharing,LPSECURITY_ATTRIBUTES security,DWORD disposition,
    DWORD attributes,HANDLE template_file)
{
    return compat_guest_file_open(drives,NULL,input,access,sharing,security,
        disposition,attributes,template_file,FALSE);
}

BOOL compat_guest_file_delete(compat_guest_drives *drives,PCWSTR input)
{
    PWSTR host=host_path(drives,input);
    BOOL result;DWORD error;
    if(!host)return FALSE;
    result=DeleteFileW(host);error=GetLastError();release_path(host,error);return result;
}

BOOL compat_guest_file_move(compat_guest_drives *drives,PCWSTR source,
    PCWSTR destination,DWORD flags)
{
    PWSTR host_source=NULL,host_destination=NULL;
    DWORD error;
    BOOL result;
    /* Deferred system-wide renames would outlive this guest instance. */
    if(flags&MOVEFILE_DELAY_UNTIL_REBOOT){SetLastError(ERROR_NOT_SUPPORTED);return FALSE;}
    error=compat_guest_drives_resolve_pair(drives,source,destination,
        &host_source,&host_destination);
    if(error){SetLastError(error);return FALSE;}
    result=MoveFileExW(host_source,host_destination,flags);error=GetLastError();
    compat_guest_drives_free(host_source);release_path(host_destination,error);return result;
}

BOOL compat_guest_file_attributes_set(compat_guest_drives *drives,PCWSTR input,DWORD attributes)
{
    PWSTR host=host_path(drives,input);
    BOOL result;DWORD error;
    if(!host)return FALSE;
    result=SetFileAttributesW(host,attributes);error=GetLastError();
    release_path(host,error);return result;
}

DWORD compat_guest_file_attributes_get(compat_guest_drives *drives,PCWSTR input)
{
    PWSTR host=host_path(drives,input);
    DWORD result,error;
    if(!host)return INVALID_FILE_ATTRIBUTES;
    result=GetFileAttributesW(host);error=GetLastError();release_path(host,error);return result;
}

BOOL compat_guest_directory_create(compat_guest_drives *drives,PCWSTR input,
    LPSECURITY_ATTRIBUTES security)
{
    PWSTR host=host_path(drives,input);
    BOOL result;DWORD error;
    if(!host)return FALSE;
    result=CreateDirectoryW(host,security);error=GetLastError();release_path(host,error);return result;
}

BOOL compat_guest_directory_remove(compat_guest_drives *drives,PCWSTR input)
{
    PWSTR host=host_path(drives,input);
    BOOL result;DWORD error;
    if(!host)return FALSE;
    result=RemoveDirectoryW(host);error=GetLastError();release_path(host,error);return result;
}

HANDLE compat_guest_file_find_first(compat_guest_drives *drives,PCWSTR input,
    LPWIN32_FIND_DATAW data)
{
    PWSTR host=host_path(drives,input);
    HANDLE result;DWORD error;
    if(!host)return INVALID_HANDLE_VALUE;
    result=FindFirstFileW(host,data);error=GetLastError();release_path(host,error);return result;
}

static PWSTR directory_path(compat_guest_drives *drives,PCWSTR input)
{
    PWSTR host=host_path(drives,input?input:L"\\");
    DWORD attributes,error;
    if(!host)return NULL;
    attributes=GetFileAttributesW(host);
    if(attributes==INVALID_FILE_ATTRIBUTES || !(attributes&FILE_ATTRIBUTE_DIRECTORY)){
        error=attributes==INVALID_FILE_ATTRIBUTES?GetLastError():ERROR_DIRECTORY;
        release_path(host,error);return NULL;
    }
    return host;
}

UINT compat_guest_drive_type(compat_guest_drives *drives,PCWSTR input)
{
    PWSTR host=directory_path(drives,input);
    UINT result;DWORD error;
    if(!host)return DRIVE_NO_ROOT_DIR;
    result=GetDriveTypeW(host);error=GetLastError();release_path(host,error);return result;
}

BOOL compat_guest_drive_space(compat_guest_drives *drives,PCWSTR input,
    LPDWORD sectors,LPDWORD bytes,LPDWORD available,LPDWORD total)
{
    PWSTR host=directory_path(drives,input);
    BOOL result;DWORD error;
    if(!host)return FALSE;
    result=GetDiskFreeSpaceW(host,sectors,bytes,available,total);
    error=GetLastError();release_path(host,error);return result;
}

BOOL compat_guest_volume_information(compat_guest_drives *drives,PCWSTR input,
    LPWSTR label,DWORD label_count,LPDWORD serial,LPDWORD max_component,
    LPDWORD flags,LPWSTR filesystem,DWORD filesystem_count)
{
    DWORD incoming_error=GetLastError();
    PWSTR host=directory_path(drives,input);
    HANDLE directory;
    BOOL result;DWORD error;
    if(!host)return FALSE;
    directory=CreateFileW(host,FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,NULL);
    error=GetLastError();release_path(host,error);
    if(directory==INVALID_HANDLE_VALUE)return FALSE;
    result=GetVolumeInformationByHandleW(directory,label,label_count,serial,
        max_component,flags,filesystem,filesystem_count);
    error=result?incoming_error:GetLastError();CloseHandle(directory);SetLastError(error);return result;
}
