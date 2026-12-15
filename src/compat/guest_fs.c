#define WIN32_LEAN_AND_MEAN
#include "include/guest_fs.h"
#include <wchar.h>

static compat_guest_drives *default_context;
void compat_guest_fs_bind(compat_guest_drives *context)
{
    default_context=context;
}
static DWORD (*context_selector)(void *,compat_guest_drives **);
static void *selector_argument;
void compat_guest_fs_select_provider(compat_guest_context_selector select,void *argument)
{
    context_selector=select;selector_argument=select?argument:NULL;
}
DWORD compat_guest_fs_select_context(compat_guest_drives **output)
{
    DWORD error;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    if(!context_selector){*output=default_context;return ERROR_SUCCESS;}
    error=context_selector(selector_argument,output);
    if(error){*output=NULL;return error;}
    return *output?ERROR_SUCCESS:ERROR_INVALID_STATE;
}

/* Selection failure is distinct from an absent mapping. Only the latter may
 * use native host semantics. Every mapped operation checks selection first. */
static BOOL select_mapping(compat_guest_drives **output)
{
    DWORD error=compat_guest_fs_select_context(output);
    if(error){SetLastError(error);return FALSE;}
    if(!compat_guest_drives_mask(*output))*output=NULL;
    return TRUE;
}
/* Raw volumes have no backing representation in a directory mapping. Check
 * before opening or reusing a disk handle; selection errors fail closed. */
BOOL compat_guest_fs_raw_disk_allowed(unsigned drive)
{
    compat_guest_drives *context;
    DWORD error;
    if(drive>=26){SetLastError(ERROR_INVALID_DRIVE);return FALSE;}
    error=compat_guest_fs_select_context(&context);
    if(error){SetLastError(error);return FALSE;}
    if(compat_guest_drives_mask(context)&(1u<<drive)){
        SetLastError(ERROR_NOT_SUPPORTED);return FALSE;
    }
    return TRUE;
}

BOOL compat_guest_fs_active(void)
{
    compat_guest_drives *context;
    /* OEM branches must enter the checked wrapper even when selection fails. */
    return !select_mapping(&context) || context!=NULL;
}

/* Mapped guest policy: application, guest cwd, system, Windows, PATH.
 * This intentionally does not inherit native safe-search-mode changes.
 * These are candidate spellings, never trusted host-resource exceptions. */
DWORD WINAPI compat_fs_SearchPathW(LPCWSTR paths,LPCWSTR name,LPCWSTR extension,
    DWORD capacity,LPWSTR output,LPWSTR *part)
{
    compat_guest_drives *context;
    PWSTR list=NULL,buffer=NULL,slash;DWORD n,error=0,result=0;
    DWORD used,room;unsigned i;
    if(part)*part=NULL;
    if(!select_mapping(&context))return 0;
    if(!context)return SearchPathW(paths,name,extension,capacity,output,part);
    if(paths)return compat_guest_search_path_list(context,paths,name,extension,capacity,output,part);
    list=HeapAlloc(GetProcessHeap(),0,32768*sizeof(WCHAR));
    if(!list){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return 0;}
    n=GetModuleFileNameW(NULL,list,32768);
    if(!n || n>=32768){error=n?ERROR_FILENAME_EXCED_RANGE:GetLastError();goto done;}
    slash=wcsrchr(list,L'\\');
    if(!slash){error=ERROR_BAD_PATHNAME;goto done;}
    used=(DWORD)(slash-list);
    if(used==2 && list[1]==L':')++used;
    if(used+2>=32768){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    list[used++]=L';';list[used++]=L'.';list[used]=0;
    for(i=0;i<3;++i){
        /* Keep the terminator until the next directory has succeeded. */
        buffer=list+used+1;
        room=32768-used-1;
        SetLastError(0);
        n=i==0?GetSystemDirectoryW(buffer,room):i==1?
            GetWindowsDirectoryW(buffer,room):GetEnvironmentVariableW(L"PATH",buffer,room);
        if(!n){
            error=GetLastError();
            if(i==2 && (!error || error==ERROR_ENVVAR_NOT_FOUND))break;
            if(!error)error=ERROR_INVALID_DATA;
            goto done;
        }
        if(n>=room){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
        list[used]=L';';used+=n+1;
    }
    result=compat_guest_search_path_list(context,list,name,extension,capacity,output,part);
    error=GetLastError();
done:
    HeapFree(GetProcessHeap(),0,list);
    SetLastError(error);return result;
}

static compat_guest_open_provider open_provider;
void compat_guest_fs_open_provider(compat_guest_open_provider provider)
{
    open_provider=provider;
}

HANDLE compat_guest_fs_open(LPCWSTR name,DWORD access,DWORD sharing,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file,
    BOOL dos_read_attributes)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return INVALID_HANDLE_VALUE;
    return compat_guest_file_open(context,open_provider,name,access,sharing,security,
        disposition,flags,template_file,dos_read_attributes);
}

HANDLE WINAPI compat_fs_CreateFileW(LPCWSTR name,DWORD access,DWORD sharing,
    LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    return compat_guest_fs_open(name,access,sharing,security,disposition,flags,
        template_file,FALSE);
}

BOOL WINAPI compat_fs_DeleteFileW(LPCWSTR name)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_file_delete(context,name):DeleteFileW(name);
}

DWORD WINAPI compat_fs_GetFileAttributesW(LPCWSTR name)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return INVALID_FILE_ATTRIBUTES;
    return context?compat_guest_file_attributes_get(context,name):GetFileAttributesW(name);
}

BOOL WINAPI compat_fs_SetFileAttributesW(LPCWSTR name,DWORD attributes)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_file_attributes_set(context,name,attributes):SetFileAttributesW(name,attributes);
}

BOOL WINAPI compat_fs_CreateDirectoryW(LPCWSTR name,LPSECURITY_ATTRIBUTES security)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_directory_create(context,name,security):CreateDirectoryW(name,security);
}

BOOL WINAPI compat_fs_RemoveDirectoryW(LPCWSTR name)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_directory_remove(context,name):RemoveDirectoryW(name);
}

HANDLE WINAPI compat_fs_FindFirstFileW(LPCWSTR name,LPWIN32_FIND_DATAW data)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return INVALID_HANDLE_VALUE;
    return context?compat_guest_file_find_first(context,name,data):FindFirstFileW(name,data);
}

BOOL WINAPI compat_fs_MoveFileW(LPCWSTR source,LPCWSTR target)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_file_move(context,source,target,MOVEFILE_COPY_ALLOWED):MoveFileW(source,target);
}

BOOL WINAPI compat_fs_MoveFileExW(LPCWSTR source,LPCWSTR target,DWORD flags)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_file_move(context,source,target,flags):MoveFileExW(source,target,flags);
}

DWORD WINAPI compat_fs_GetFullPathNameW(LPCWSTR name,DWORD capacity,LPWSTR output,LPWSTR *part)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_full_path(context,name,capacity,output,part):GetFullPathNameW(name,capacity,output,part);
}

DWORD WINAPI compat_fs_GetShortPathNameW(LPCWSTR name,LPWSTR output,DWORD capacity)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_short_path(context,name,output,capacity):GetShortPathNameW(name,output,capacity);
}

DWORD WINAPI compat_fs_GetCurrentDirectoryW(DWORD capacity,LPWSTR output)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_current_directory(context,capacity,output):GetCurrentDirectoryW(capacity,output);
}

UINT WINAPI compat_fs_GetDriveTypeW(LPCWSTR root)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return DRIVE_UNKNOWN;
    return context?compat_guest_drive_type(context,root):GetDriveTypeW(root);
}

BOOL WINAPI compat_fs_GetDiskFreeSpaceW(LPCWSTR root,LPDWORD sectors,LPDWORD bytes,LPDWORD available,LPDWORD total)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_drive_space(context,root,sectors,bytes,available,total):GetDiskFreeSpaceW(root,sectors,bytes,available,total);
}

DWORD WINAPI compat_fs_GetLogicalDrives(void)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_drives_logical_mask(context):GetLogicalDrives();
}

BOOL WINAPI compat_fs_SetCurrentDirectoryW(LPCWSTR name)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    DWORD error;
    if(!context)return SetCurrentDirectoryW(name);
    error=compat_guest_drives_set_directory(context,name);
    if(error)SetLastError(error);
    return error==0;
}

/* Win32 A filesystem entry points follow SetFileApisToANSI/OEM. Conversion is
 * separate from mapping; all resulting names enter the same W operation. */
static PWSTR file_name_to_wide(LPCSTR input)
{
    return compat_guest_file_name_to_wide(input,AreFileApisANSI()?CP_ACP:CP_OEMCP);
}

static void release_file_name(PWSTR name,DWORD error)
{
    HeapFree(GetProcessHeap(),0,name);SetLastError(error);
}

BOOL WINAPI compat_fs_GetBinaryTypeW(LPCWSTR name,LPDWORD type)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return FALSE;
    return context?compat_guest_binary_type(context,name,type):GetBinaryTypeW(name,type);
}
BOOL WINAPI compat_fs_GetBinaryTypeA(LPCSTR name,LPDWORD type)
{
    PWSTR wide=file_name_to_wide(name);BOOL result;
    if(!wide)return FALSE;
    result=compat_fs_GetBinaryTypeW(wide,type);
    release_file_name(wide,GetLastError());return result;
}

HANDLE WINAPI compat_fs_CreateFileA(LPCSTR name,DWORD access,DWORD sharing,LPSECURITY_ATTRIBUTES security,DWORD disposition,DWORD flags,HANDLE template_file)
{
    PWSTR wide=file_name_to_wide(name);HANDLE result;
    if(!wide)return INVALID_HANDLE_VALUE;
    result=compat_fs_CreateFileW(wide,access,sharing,security,disposition,flags,template_file);
    release_file_name(wide,GetLastError());return result;
}

BOOL WINAPI compat_fs_DeleteFileA(LPCSTR name)
{
    PWSTR wide=file_name_to_wide(name);BOOL result;
    if(!wide)return FALSE;
    result=compat_fs_DeleteFileW(wide);
    release_file_name(wide,GetLastError());return result;
}

DWORD WINAPI compat_fs_GetFileAttributesA(LPCSTR name)
{
    PWSTR wide=file_name_to_wide(name);DWORD result;
    if(!wide)return INVALID_FILE_ATTRIBUTES;
    result=compat_fs_GetFileAttributesW(wide);
    release_file_name(wide,GetLastError());return result;
}

BOOL WINAPI compat_fs_SetFileAttributesA(LPCSTR name,DWORD attributes)
{
    PWSTR wide=file_name_to_wide(name);BOOL result;
    if(!wide)return FALSE;
    result=compat_fs_SetFileAttributesW(wide,attributes);
    release_file_name(wide,GetLastError());return result;
}

BOOL WINAPI compat_fs_CreateDirectoryA(LPCSTR name,LPSECURITY_ATTRIBUTES security)
{
    PWSTR wide=file_name_to_wide(name);BOOL result;
    if(!wide)return FALSE;
    result=compat_fs_CreateDirectoryW(wide,security);
    release_file_name(wide,GetLastError());return result;
}

BOOL WINAPI compat_fs_RemoveDirectoryA(LPCSTR name)
{
    PWSTR wide=file_name_to_wide(name);BOOL result;
    if(!wide)return FALSE;
    result=compat_fs_RemoveDirectoryW(wide);
    release_file_name(wide,GetLastError());return result;
}

BOOL WINAPI compat_fs_SetCurrentDirectoryA(LPCSTR name)
{
    PWSTR wide=file_name_to_wide(name);BOOL result;
    if(!wide)return FALSE;
    result=compat_fs_SetCurrentDirectoryW(wide);
    release_file_name(wide,GetLastError());return result;
}

BOOL WINAPI compat_fs_MoveFileExA(LPCSTR source,LPCSTR target,DWORD flags)
{
    PWSTR from=file_name_to_wide(source),to=NULL;
    BOOL result;DWORD error;
    if(!from)return FALSE;
    if(target){
        to=file_name_to_wide(target);
        if(!to){error=GetLastError();release_file_name(from,error);return FALSE;}
    }
    result=compat_fs_MoveFileExW(from,to,flags);
    error=GetLastError();if(to)release_file_name(to,error);
    release_file_name(from,error);return result;
}

UINT WINAPI compat_fs_GetTempFileNameW(LPCWSTR directory,LPCWSTR prefix,
    UINT unique,LPWSTR output)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_temp_name(context,directory,prefix,unique,output):
        GetTempFileNameW(directory,prefix,unique,output);
}

UINT WINAPI compat_fs_GetTempFileNameA(LPCSTR directory,LPCSTR prefix,
    UINT unique,LPSTR output)
{
    PWSTR wide_directory=NULL,wide_prefix=NULL;
    WCHAR generated[MAX_PATH];CHAR encoded[MAX_PATH];
    UINT result=0;DWORD error;int count;
    compat_guest_drives *context;
    UINT page;
    if(!select_mapping(&context))return 0;
    if(!context)return GetTempFileNameA(directory,prefix,unique,output);
    page=AreFileApisANSI()?CP_ACP:CP_OEMCP;
    if(!output){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    wide_directory=compat_guest_file_name_to_wide(directory,page);
    if(!wide_directory)return 0;
    wide_prefix=compat_guest_file_name_to_wide(prefix,page);
    if(!wide_prefix){error=GetLastError();goto done;}
    result=compat_guest_temp_name(context,wide_directory,wide_prefix,unique,generated);
    error=GetLastError();
    if(!result)goto done;
    count=WideCharToMultiByte(page,0,generated,-1,encoded,MAX_PATH,NULL,NULL);
    if(!count){
        error=GetLastError();
        if(!unique)compat_guest_file_delete(context,generated);
        result=0;goto done;
    }
    CopyMemory(output,encoded,(SIZE_T)count);
done:
    if(wide_prefix)release_file_name(wide_prefix,error);
    release_file_name(wide_directory,error);return result;
}


/* All narrow path-returning interfaces use one encoding adapter. Resolve the
 * wide result once; derive file_part by encoding its wide prefix, not by
 * searching bytes (a DBCS trailing byte can equal a backslash). */
typedef enum path_query { path_full, path_short, path_current } path_query;
static DWORD encoded_path(compat_guest_drives *context,UINT page,path_query query,LPCSTR input,
    DWORD capacity,LPSTR output,LPSTR *part)
{
    PWSTR wide_input=NULL,wide_output=NULL,wide_part=NULL;
    DWORD length,result=0,error=0;
    int bytes,offset=0;
    if(part)*part=NULL;
    if(query!=path_current){
        wide_input=compat_guest_file_name_to_wide(input,page);
        if(!wide_input)return 0;
    }
    wide_output=HeapAlloc(GetProcessHeap(),0,32768*sizeof(WCHAR));
    if(!wide_output){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    if(query==path_full)
        length=context?compat_guest_full_path(context,wide_input,32768,wide_output,&wide_part):
            GetFullPathNameW(wide_input,32768,wide_output,&wide_part);
    else if(query==path_short)
        length=compat_guest_short_path(context,wide_input,wide_output,32768);
    else
        length=context?compat_guest_current_directory(context,32768,wide_output):
            GetCurrentDirectoryW(32768,wide_output);
    if(!length){error=GetLastError();goto done;}
    if(length>=32768){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    bytes=WideCharToMultiByte(page,0,wide_output,-1,NULL,0,NULL,NULL);
    if(!bytes){error=GetLastError();goto done;}
    if(capacity<(DWORD)bytes){result=(DWORD)bytes;goto done;}
    if(!output){error=ERROR_INVALID_PARAMETER;goto done;}
    if(part && wide_part){
        offset=WideCharToMultiByte(page,0,wide_output,(int)(wide_part-wide_output),
            NULL,0,NULL,NULL);
        if(!offset){error=GetLastError();goto done;}
    }
    if(!WideCharToMultiByte(page,0,wide_output,-1,output,bytes,NULL,NULL)){
        error=GetLastError();goto done;
    }
    if(part && wide_part)*part=output+offset;
    result=(DWORD)bytes-1;
done:
    if(wide_input)HeapFree(GetProcessHeap(),0,wide_input);
    if(wide_output)HeapFree(GetProcessHeap(),0,wide_output);
    if(error)SetLastError(error);
    return result;
}

DWORD WINAPI compat_fs_GetFullPathNameA(LPCSTR input,DWORD capacity,LPSTR output,LPSTR *part)
{
    compat_guest_drives *context;
    if(!select_mapping(&context)){if(part)*part=NULL;return 0;}
    if(!context)return GetFullPathNameA(input,capacity,output,part);
    return encoded_path(context,AreFileApisANSI()?CP_ACP:CP_OEMCP,path_full,input,capacity,output,part);
}
DWORD WINAPI compat_fs_GetShortPathNameA(LPCSTR input,LPSTR output,DWORD capacity)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    if(!context)return GetShortPathNameA(input,output,capacity);
    return encoded_path(context,AreFileApisANSI()?CP_ACP:CP_OEMCP,path_short,input,capacity,output,NULL);
}
DWORD WINAPI compat_fs_GetCurrentDirectoryA(DWORD capacity,LPSTR output)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    if(!context)return GetCurrentDirectoryA(capacity,output);
    return encoded_path(context,AreFileApisANSI()?CP_ACP:CP_OEMCP,path_current,NULL,capacity,output,NULL);
}
DWORD WINAPI compat_fs_GetFullPathNameOem(LPCSTR input,DWORD capacity,LPSTR output,LPSTR *part)
{
    compat_guest_drives *context;
    if(!select_mapping(&context)){if(part)*part=NULL;return 0;}
    return encoded_path(context,CP_OEMCP,path_full,input,capacity,output,part);
}
DWORD WINAPI compat_fs_GetCurrentDirectoryOem(DWORD capacity,LPSTR output)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return encoded_path(context,CP_OEMCP,path_current,NULL,capacity,output,NULL);
}
BOOL WINAPI compat_fs_SetCurrentDirectoryOem(LPCSTR input)
{
    PWSTR wide=compat_guest_file_name_to_wide(input,CP_OEMCP);BOOL result;
    if(!wide)return FALSE;
    result=compat_fs_SetCurrentDirectoryW(wide);
    release_file_name(wide,GetLastError());return result;
}
BOOL WINAPI compat_fs_GetVolumeInformationW(LPCWSTR root,LPWSTR label,DWORD label_count,
    LPDWORD serial,LPDWORD max_component,LPDWORD flags,LPWSTR filesystem,DWORD filesystem_count)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    return context?compat_guest_volume_information(context,root,label,label_count,
        serial,max_component,flags,filesystem,filesystem_count):
        GetVolumeInformationW(root,label,label_count,serial,max_component,flags,filesystem,filesystem_count);
}

/* RTL measures both capacity and result in bytes, unlike the Win32 W API.
 * Return the guest-visible absolute name; only file operations resolve it to
 * the backing root. Native no-map behavior stays with the native RTL owner. */
ULONG NTAPI compat_fs_RtlGetFullPathName_U(PCWSTR input,ULONG bytes,
    PWSTR output,PWSTR *part)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    if(context)
        return compat_guest_full_path(context,input,bytes/sizeof(WCHAR),output,part)*sizeof(WCHAR);
    else {
        typedef ULONG (NTAPI *full_path_fn)(PCWSTR,ULONG,PWSTR,PWSTR *);
        full_path_fn native=(full_path_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
            "RtlGetFullPathName_U");
        if(!native){SetLastError(ERROR_PROC_NOT_FOUND);return 0;}
        return native(input,bytes,output,part);
    }
}

DWORD WINAPI compat_fs_QueryDosDeviceW(LPCWSTR name,LPWSTR output,DWORD capacity)
{
    compat_guest_drives *context;
    if(!select_mapping(&context))return 0;
    DWORD mask=compat_guest_drives_mask(context),count;
    unsigned drive;
    if(!mask)return QueryDosDeviceW(name,output,capacity);
    if(name){
        WCHAR letter=name[0];
        if(letter>=L'a' && letter<=L'z')letter-=L'a'-L'A';
        if(letter>=L'A' && letter<=L'Z' && name[1]==L':' && !name[2] &&
            (mask&(1u<<(letter-L'A'))))
            return compat_guest_drives_query_device(context,letter-L'A',output,capacity);
        return QueryDosDeviceW(name,output,capacity);
    }
    /* Preserve other native device names, adding only configured drive names
     * absent from that list. Querying their targets above never uses host maps. */
    count=QueryDosDeviceW(NULL,output,capacity);
    if(!count)return 0;
    for(drive=0;drive<26;++drive)if(mask&(1u<<drive)){
        WCHAR key[3]={(WCHAR)(L'A'+drive),L':',0};
        PWSTR cursor=output;BOOL found=FALSE;
        while(*cursor){
            if(!_wcsicmp(cursor,key))found=TRUE;
            cursor+=wcslen(cursor)+1;
        }
        if(!found){
            size_t used=(size_t)(cursor-output);
            if(used+4>capacity){SetLastError(ERROR_INSUFFICIENT_BUFFER);return 0;}
            CopyMemory(cursor,key,sizeof(key));cursor[3]=0;
            count=(DWORD)used+4;
        }
    }
    return count;
}

BOOL WINAPI compat_fs_DefineDosDeviceW(DWORD flags,LPCWSTR name,LPCWSTR target)
{
    compat_guest_drives *context;
    WCHAR letter;DWORD error;
    if(!select_mapping(&context))return 0;
    if(!context)return DefineDosDeviceW(flags,name,target);
    if(!name || !name[0]){SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    letter=name[0];if(letter>=L'a' && letter<=L'z')letter-=L'a'-L'A';
    if(letter<L'A' || letter>L'Z' || name[1]!=L':' || name[2]){
        SetLastError(ERROR_NOT_SUPPORTED);return FALSE;
    }
    error=compat_guest_drives_subst(context,letter-L'A',target,flags);
    if(error)SetLastError(error);
    return !error;
}
