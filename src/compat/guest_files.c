#define WIN32_LEAN_AND_MEAN
#include "include/guest_files.h"
#include <wchar.h>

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
    size_t length,extra,prefix;DWORD error=ERROR_FILE_NOT_FOUND;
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
        BOOL separator=prefix && !wcschr(L"\\/:",cursor[prefix-1]);
        if(prefix+separator+length>=32768){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
        if(prefix)CopyMemory(candidate,cursor,prefix*sizeof(WCHAR));
        if(separator)candidate[prefix++]=L'\\';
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
    return path_result(guest,error,capacity,output,part);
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

PWSTR compat_guest_host_path(compat_guest_drives *drives,PCWSTR input)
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

static PWSTR directory_path(compat_guest_drives *drives,PCWSTR input)
{
    PWSTR host=compat_guest_host_path(drives,input?input:L"\\");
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
    UINT result;
    if(!host)return DRIVE_NO_ROOT_DIR;
    result=GetDriveTypeW(host);
    release_path(host,GetLastError());return result;
}

BOOL compat_guest_drive_space(compat_guest_drives *drives,PCWSTR input,
    LPDWORD sectors,LPDWORD bytes,LPDWORD available,LPDWORD total)
{
    PWSTR host=directory_path(drives,input);
    BOOL result;
    if(!host)return FALSE;
    result=GetDiskFreeSpaceW(host,sectors,bytes,available,total);
    release_path(host,GetLastError());return result;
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
