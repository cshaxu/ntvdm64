#define WIN32_LEAN_AND_MEAN
#include "include/guest_drives.h"
#include <wchar.h>

#define PATH_CAP 32768u
#define SECTION_CAP 65536u
struct guest_drive_map {
    volatile LONG references;
    PWSTR host[26];
    PWSTR native[26]; /* QueryDosDevice ABI only; never a filesystem path. */
    DWORD mask;
};

struct compat_guest_drives {
    CRITICAL_SECTION lock;
    struct guest_drive_map *map;
    PWSTR cwd[26];
    PWSTR subst[26];
    DWORD subst_mask;
    unsigned current;
};

static int letter(WCHAR value)
{
    if(value>=L'a' && value<=L'z')value-=L'a'-L'A';
    return value>=L'A' && value<=L'Z' ? (int)(value-L'A') : -1;
}

void compat_guest_drives_free(PWSTR text)
{
    if(text)HeapFree(GetProcessHeap(),0,text);
}

static PWSTR buffer(void)
{
    return HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,PATH_CAP*sizeof(WCHAR));
}

static PWSTR copy_path(PCWSTR input)
{
    size_t bytes=(wcslen(input)+1)*sizeof(WCHAR);
    PWSTR output=HeapAlloc(GetProcessHeap(),0,bytes);
    if(output)CopyMemory(output,input,bytes);
    return output;
}

void compat_guest_drives_close(compat_guest_drives *drives)
{
    unsigned i;
    if(!drives)return;
    for(i=0;i<26;++i){
        compat_guest_drives_free(drives->cwd[i]);
        compat_guest_drives_free(drives->subst[i]);
    }
    if(drives->map && InterlockedDecrement(&drives->map->references)==0){
        for(i=0;i<26;++i){
            compat_guest_drives_free(drives->map->host[i]);
            compat_guest_drives_free(drives->map->native[i]);
        }
        HeapFree(GetProcessHeap(),0,drives->map);
    }
    DeleteCriticalSection(&drives->lock);
    HeapFree(GetProcessHeap(),0,drives);
}

static DWORD target_path(PCWSTR input,PWSTR *output,PWSTR *native)
{
    HANDLE file;
    BY_HANDLE_FILE_INFORMATION info;
    DWORD length,error=0;
    size_t size=wcslen(input);
    *output=NULL;*native=NULL;
    if(!((size>=3 && letter(input[0])>=0 && input[1]==L':' &&
        (input[2]==L'\\' || input[2]==L'/')) ||
        (size>=5 && input[0]==L'\\' && input[1]==L'\\' &&
        input[2]!=L'?' && input[2]!=L'.')))return ERROR_BAD_PATHNAME;
    file=CreateFileW(input,FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,NULL);
    if(file==INVALID_HANDLE_VALUE)return GetLastError();
    if(!GetFileInformationByHandle(file,&info))error=GetLastError();
    else if(!(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))error=ERROR_DIRECTORY;
    else if(!(*output=buffer()))error=ERROR_NOT_ENOUGH_MEMORY;
    else {
        length=GetFinalPathNameByHandleW(file,*output,PATH_CAP,VOLUME_NAME_DOS);
        if(!length)error=GetLastError();
        else if(length>=PATH_CAP)error=ERROR_FILENAME_EXCED_RANGE;
        else {
            /* Host consumers share ordinary DOS/UNC spelling. Device names
             * are retained separately only for QueryDosDevice's NT contract. */
            if(!wcsncmp(*output,L"\\\\?\\UNC\\",8))
                memmove(*output+2,*output+8,(length-7)*sizeof(WCHAR));
            else if(length>=7 && !wcsncmp(*output,L"\\\\?\\",4) &&
                    letter((*output)[4])>=0 && (*output)[5]==L':')
                memmove(*output,*output+4,(length-3)*sizeof(WCHAR));
            else error=ERROR_NOT_SUPPORTED;
            if(!error){
                length=(DWORD)wcslen(*output);
                while(length>1 && (*output)[length-1]==L'\\')(*output)[--length]=0;
                *native=buffer();
                if(!*native)error=ERROR_NOT_ENOUGH_MEMORY;
                else {
                    length=GetFinalPathNameByHandleW(file,*native,PATH_CAP,VOLUME_NAME_NT);
                    if(!length)error=GetLastError();
                    else if(length>=PATH_CAP)error=ERROR_FILENAME_EXCED_RANGE;
                    else while(length>1 && (*native)[length-1]==L'\\')(*native)[--length]=0;
                }
            }
        }
    }
    CloseHandle(file);
    return error;
}

DWORD compat_guest_drives_open(PCWSTR ini,compat_guest_drives **output)
{
    compat_guest_drives *drives;
    PWSTR section=NULL,entry,initial=NULL,scratch=NULL;
    HANDLE config=INVALID_HANDLE_VALUE;
    DWORD attributes,length,error=0;
    unsigned i;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    if(!ini || !*ini)return ERROR_INVALID_PARAMETER;
    drives=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*drives));
    if(!drives)return ERROR_NOT_ENOUGH_MEMORY;
    InitializeCriticalSection(&drives->lock);
    drives->map=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*drives->map));
    if(!drives->map){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    drives->map->references=1;
    attributes=GetFileAttributesW(ini);
    if(attributes==INVALID_FILE_ATTRIBUTES){
        error=GetLastError();
        if(error!=ERROR_FILE_NOT_FOUND)goto done;
        error=0;
    }else{
        if(attributes&FILE_ATTRIBUTE_DIRECTORY){error=ERROR_DIRECTORY;goto done;}
        config=CreateFileW(ini,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        if(config==INVALID_HANDLE_VALUE){error=GetLastError();goto done;}
        {
            BYTE prefix[4]={0};
            DWORD bytes=0;
            /* The Windows profile reader supports ANSI and UTF-16LE. Reject
             * other BOMs instead of silently treating [Drives] as absent. */
            if(!ReadFile(config,prefix,sizeof(prefix),&bytes,NULL)){
                error=GetLastError();goto done;
            }
            if((bytes>=3 && prefix[0]==0xef && prefix[1]==0xbb && prefix[2]==0xbf) ||
                (bytes>=2 && prefix[0]==0xfe && prefix[1]==0xff) ||
                (bytes>=4 && prefix[0]==0xff && prefix[1]==0xfe && !prefix[2] && !prefix[3]) ||
                (bytes>=4 && !prefix[0] && !prefix[1] && prefix[2]==0xfe && prefix[3]==0xff)){
                error=ERROR_NO_UNICODE_TRANSLATION;goto done;
            }
        }
        section=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,SECTION_CAP*sizeof(WCHAR));
        if(!section){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
        length=GetPrivateProfileSectionW(L"Drives",section,SECTION_CAP,ini);
        if(length>=SECTION_CAP-2){error=ERROR_INSUFFICIENT_BUFFER;goto done;}
        for(entry=section;*entry;entry+=wcslen(entry)+1){
            int drive=letter(entry[0]);
            if(drive<0 || entry[1]!=L'='){error=ERROR_INVALID_DATA;goto done;}
            if(drives->map->mask&(1u<<drive)){error=ERROR_DUP_NAME;goto done;}
            error=target_path(entry+2,&drives->map->host[drive],&drives->map->native[drive]);
            if(error)goto done;
            drives->map->mask|=1u<<drive;
        }
    }
    /* No override means no guest context and no host-CWD restrictions. */
    if(!drives->map->mask)goto done;
    initial=buffer();scratch=buffer();
    if(!initial || !scratch){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    length=GetCurrentDirectoryW(PATH_CAP,initial);
    if(!length){error=GetLastError();goto done;}
    if(length>=PATH_CAP){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    if(length<3 || letter(initial[0])<0 || initial[1]!=L':'){
        error=ERROR_NOT_SUPPORTED;goto done;
    }
    drives->current=(unsigned)letter(initial[0]);
    for(i=0;i<26;++i){
        WCHAR key[]={L'=',(WCHAR)(L'A'+i),L':',0};
        scratch[0]=0;
        if(!(drives->map->mask&(1u<<i))){
            length=GetEnvironmentVariableW(key,scratch,PATH_CAP);
            if(length>=PATH_CAP){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
            if(length<3 || letter(scratch[0])!=(int)i ||
                scratch[1]!=L':' || scratch[2]!=L'\\')scratch[0]=0;
            if(i==drives->current)wcscpy_s(scratch,PATH_CAP,initial);
        }
        /* Remapped drives start at the guest root, never the inherited host CWD. */
        if(!scratch[0]){
            scratch[0]=(WCHAR)(L'A'+i);scratch[1]=L':';
            scratch[2]=L'\\';scratch[3]=0;
        }
        drives->cwd[i]=copy_path(scratch);
        if(!drives->cwd[i]){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    }
    *output=drives;drives=NULL;
done:
    if(config!=INVALID_HANDLE_VALUE)CloseHandle(config);
    compat_guest_drives_free(section);compat_guest_drives_free(initial);
    compat_guest_drives_free(scratch);
    compat_guest_drives_close(drives);
    return error;
}

/* A context copies directory state, but shares the immutable configured map.
 * The source must remain live during this call, like every other operation. */
DWORD compat_guest_drives_clone_context(compat_guest_drives *source,
    compat_guest_drives **output)
{
    compat_guest_drives *copy;unsigned i;DWORD error=0;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    if(!source)return ERROR_INVALID_PARAMETER;
    copy=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*copy));
    if(!copy)return ERROR_NOT_ENOUGH_MEMORY;
    InitializeCriticalSection(&copy->lock);
    EnterCriticalSection(&source->lock);
    copy->map=source->map;
    InterlockedIncrement(&copy->map->references);
    copy->current=source->current;
    for(i=0;i<26;++i){
        copy->cwd[i]=copy_path(source->cwd[i]);
        if(!copy->cwd[i]){error=ERROR_NOT_ENOUGH_MEMORY;break;}
        if(!source->subst[i])continue;
        copy->subst[i]=copy_path(source->subst[i]);
        if(!copy->subst[i]){error=ERROR_NOT_ENOUGH_MEMORY;break;}
        copy->subst_mask|=1u<<i;
    }
    LeaveCriticalSection(&source->lock);
    if(error)compat_guest_drives_close(copy);
    else *output=copy;
    return error;
}

/* Caller holds the instance lock; build an absolute guest path before asking
 * Win32 to normalize it, so host CWD never resolves a guest relative name. */
static DWORD resolve_depth(compat_guest_drives *drives,PCWSTR input,
    PWSTR *guest,PWSTR *host,DWORD visited)
{
    PWSTR joined=NULL,absolute=NULL,backing=NULL;
    PCWSTR suffix=input;
    unsigned drive=drives->current;
    DWORD length,error=0;
    size_t input_length;
    *guest=NULL;*host=NULL;
    if(!input || !*input)return ERROR_BAD_PATHNAME;
    input_length=wcslen(input);
    if(input_length>=PATH_CAP)return ERROR_FILENAME_EXCED_RANGE;
    /* Explicit device namespaces and UNC paths need distinct adapters.
     * Reject rather than pass them through to a host drive accidentally. */
    if((input[0]==L'\\' || input[0]==L'/') &&
       (input[1]==L'\\' || input[1]==L'/'))return ERROR_NOT_SUPPORTED;
    if(input_length>=2 && input[1]==L':'){
        int index=letter(input[0]);
        if(index<0)return ERROR_BAD_PATHNAME;
        drive=(unsigned)index;suffix+=2;
    }
    joined=buffer();absolute=buffer();backing=buffer();
    if(!joined || !absolute || !backing){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    if(*suffix==L'\\' || *suffix==L'/'){
        joined[0]=(WCHAR)(L'A'+drive);joined[1]=L':';
    }else{
        wcscpy_s(joined,PATH_CAP,drives->cwd[drive]);
        length=(DWORD)wcslen(joined);
        if(length && joined[length-1]!=L'\\'){
            if(length+1>=PATH_CAP){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
            joined[length]=L'\\';joined[length+1]=0;
        }
    }
    if(wcslen(joined)+wcslen(suffix)>=PATH_CAP){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    wcscat_s(joined,PATH_CAP,suffix);
    length=GetFullPathNameW(joined,PATH_CAP,absolute,NULL);
    if(!length){error=GetLastError();goto done;}
    if(length>=PATH_CAP){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    if(length<3 || letter(absolute[0])!=(int)drive || absolute[1]!=L':'){
        error=ERROR_NOT_SUPPORTED;goto done;
    }
    if(drives->subst[drive]){
        PWSTR expanded=NULL,resolved=NULL;
        if(visited&(1u<<drive)){error=ERROR_CIRCULAR_DEPENDENCY;goto done;}
        if(wcslen(drives->subst[drive])+length-2>=PATH_CAP){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
        wcscpy_s(joined,PATH_CAP,drives->subst[drive]);
        wcscat_s(joined,PATH_CAP,absolute+2);
        error=resolve_depth(drives,joined,&expanded,&resolved,visited|(1u<<drive));
        compat_guest_drives_free(expanded);
        if(error){compat_guest_drives_free(resolved);goto done;}
        compat_guest_drives_free(backing);backing=resolved;
    }else if(drives->map->host[drive]){
        if(wcslen(drives->map->host[drive])+length-2>=PATH_CAP){
            error=ERROR_FILENAME_EXCED_RANGE;goto done;
        }
        wcscpy_s(backing,PATH_CAP,drives->map->host[drive]);
        wcscat_s(backing,PATH_CAP,absolute+2);
    }else wcscpy_s(backing,PATH_CAP,absolute);
    *guest=absolute;absolute=NULL;*host=backing;backing=NULL;
done:
    compat_guest_drives_free(joined);compat_guest_drives_free(absolute);
    compat_guest_drives_free(backing);
    return error;
}

static DWORD resolve_locked(compat_guest_drives *drives,PCWSTR input,PWSTR *guest,PWSTR *host)
{
    return resolve_depth(drives,input,guest,host,0);
}

DWORD compat_guest_drives_resolve(compat_guest_drives *drives,PCWSTR input,
    PWSTR *guest,PWSTR *host)
{
    DWORD error;
    if(!drives || !guest || !host || guest==host)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&drives->lock);
    error=resolve_locked(drives,input,guest,host);
    LeaveCriticalSection(&drives->lock);
    return error;
}

DWORD compat_guest_drives_resolve_pair(compat_guest_drives *drives,
    PCWSTR first,PCWSTR second,PWSTR *host_first,PWSTR *host_second)
{
    PWSTR guest_first=NULL,guest_second=NULL;
    DWORD error;
    if(!host_first || !host_second || host_first==host_second)return ERROR_INVALID_PARAMETER;
    *host_first=NULL;*host_second=NULL;
    if(!drives)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&drives->lock);
    error=resolve_locked(drives,first,&guest_first,host_first);
    if(!error)error=resolve_locked(drives,second,&guest_second,host_second);
    if(error){
        compat_guest_drives_free(*host_first);compat_guest_drives_free(*host_second);
        *host_first=NULL;*host_second=NULL;
    }
    compat_guest_drives_free(guest_first);compat_guest_drives_free(guest_second);
    LeaveCriticalSection(&drives->lock);
    return error;
}

static DWORD set_directory(compat_guest_drives *drives,PCWSTR input,BOOL select_drive)
{
    PWSTR guest=NULL,host=NULL;
    DWORD error,attributes;
    if(!drives)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&drives->lock);
    error=resolve_locked(drives,input,&guest,&host);
    if(!error){
        attributes=GetFileAttributesW(host);
        if(attributes==INVALID_FILE_ATTRIBUTES)error=GetLastError();
        else if(!(attributes&FILE_ATTRIBUTE_DIRECTORY))error=ERROR_DIRECTORY;
        else {
            unsigned index=(unsigned)letter(guest[0]);
            if(select_drive)drives->current=index;
            compat_guest_drives_free(drives->cwd[index]);
            drives->cwd[index]=guest;guest=NULL;
        }
    }
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    LeaveCriticalSection(&drives->lock);
    return error;
}

DWORD compat_guest_drives_set_directory(compat_guest_drives *drives,PCWSTR input)
{
    return set_directory(drives,input,TRUE);
}

DWORD compat_guest_drives_set_drive_directory(compat_guest_drives *drives,PCWSTR input)
{
    /* An explicit drive avoids updating an unintended drive through ambient CWD. */
    if(!input || !input[0] || input[1]!=L':' || letter(input[0])<0)
        return ERROR_INVALID_PARAMETER;
    return set_directory(drives,input,FALSE);
}

DWORD compat_guest_drives_select_drive(compat_guest_drives *drives,unsigned index)
{
    DWORD mask;
    if(!drives || index>=26)return ERROR_INVALID_PARAMETER;
    mask=compat_guest_drives_logical_mask(drives);
    if(!mask)return GetLastError();
    if(!(mask&(1u<<index)))return ERROR_INVALID_DRIVE;
    EnterCriticalSection(&drives->lock);
    drives->current=index;
    LeaveCriticalSection(&drives->lock);
    return 0;
}

DWORD compat_guest_drives_get_drive_directory(compat_guest_drives *drives,
    unsigned index,PWSTR *output)
{
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    if(!drives || index>=26)return ERROR_INVALID_PARAMETER;
    *output=buffer();if(!*output)return ERROR_NOT_ENOUGH_MEMORY;
    EnterCriticalSection(&drives->lock);
    wcscpy_s(*output,PATH_CAP,drives->cwd[index]);
    LeaveCriticalSection(&drives->lock);
    return 0;
}

DWORD compat_guest_drives_get_directory(compat_guest_drives *drives,PWSTR *output)
{
    if(!drives || !output)return ERROR_INVALID_PARAMETER;
    *output=buffer();if(!*output)return ERROR_NOT_ENOUGH_MEMORY;
    EnterCriticalSection(&drives->lock);
    wcscpy_s(*output,PATH_CAP,drives->cwd[drives->current]);
    LeaveCriticalSection(&drives->lock);
    return 0;
}

DWORD compat_guest_drives_mask(compat_guest_drives *drives)
{
    DWORD mask;
    if(!drives)return 0;
    EnterCriticalSection(&drives->lock);
    mask=drives->map->mask|drives->subst_mask;
    LeaveCriticalSection(&drives->lock);
    return mask;
}

DWORD compat_guest_drives_logical_mask(compat_guest_drives *drives)
{
    DWORD host;
    if(!drives){SetLastError(ERROR_INVALID_PARAMETER);return 0;}
    host=GetLogicalDrives();
    return host?host|compat_guest_drives_mask(drives):0;
}

static DWORD query_short(PCWSTR path,PWSTR *output)
{
    DWORD length;
    *output=buffer();
    if(!*output)return ERROR_NOT_ENOUGH_MEMORY;
    length=GetShortPathNameW(path,*output,PATH_CAP);
    if(!length)return GetLastError();
    return length>=PATH_CAP?ERROR_FILENAME_EXCED_RANGE:0;
}

DWORD compat_guest_drives_short_path(compat_guest_drives *drives,PCWSTR input,
    PWSTR *output)
{
    PWSTR guest=NULL,host=NULL,root_guest=NULL,root_host=NULL,result=NULL;
    WCHAR root_name[4]={0,L':',L'\\',0};
    PCWSTR cursor,end,name;
    WIN32_FIND_DATAW data;
    HANDLE search;
    DWORD error,attributes;
    size_t host_used,result_used,component_length,name_length;
    if(!output)return ERROR_INVALID_PARAMETER;
    *output=NULL;
    if(!drives)return ERROR_INVALID_PARAMETER;
    EnterCriticalSection(&drives->lock);
    error=resolve_locked(drives,input,&guest,&host);
    if(error)goto done;
    if(!drives->map->host[letter(guest[0])] && !drives->subst[letter(guest[0])]){
        error=query_short(host,output);
        if(error){compat_guest_drives_free(*output);*output=NULL;}
        goto done;
    }
    if(wcspbrk(guest,L"*?")){error=ERROR_INVALID_NAME;goto done;}
    root_name[0]=guest[0];
    error=resolve_locked(drives,root_name,&root_guest,&root_host);
    if(error)goto done;
    attributes=GetFileAttributesW(root_host);
    if(attributes==INVALID_FILE_ATTRIBUTES){error=GetLastError();goto done;}
    if(!(attributes&FILE_ATTRIBUTE_DIRECTORY)){error=ERROR_DIRECTORY;goto done;}
    result=buffer();
    if(!result){error=ERROR_NOT_ENOUGH_MEMORY;goto done;}
    wcscpy_s(result,PATH_CAP,root_name);
    result_used=3;host_used=wcslen(root_host);cursor=guest+3;
    /* Directory enumeration reports each actual alias. Query exact
     * components, never a wildcard, and expose only guest names. */
    while(*cursor){
        end=wcschr(cursor,L'\\');
        component_length=end?(size_t)(end-cursor):wcslen(cursor);
        if(!component_length || host_used+component_length>=PATH_CAP){
            error=ERROR_INVALID_NAME;goto done;
        }
        memcpy(root_host+host_used,cursor,component_length*sizeof(WCHAR));
        host_used+=component_length;root_host[host_used]=0;
        search=FindFirstFileW(root_host,&data);
        if(search==INVALID_HANDLE_VALUE){error=GetLastError();goto done;}
        FindClose(search);
        name=data.cAlternateFileName[0]?data.cAlternateFileName:data.cFileName;
        name_length=wcslen(name);
        if(result_used+name_length+(end?1u:0u)>=PATH_CAP){
            error=ERROR_FILENAME_EXCED_RANGE;goto done;
        }
        memcpy(result+result_used,name,(name_length+1)*sizeof(WCHAR));
        result_used+=name_length;
        if(!end)break;
        if(!(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)){
            error=ERROR_PATH_NOT_FOUND;goto done;
        }
        if(host_used+1>=PATH_CAP){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
        root_host[host_used++]=L'\\';root_host[host_used]=0;
        result[result_used++]=L'\\';result[result_used]=0;
        cursor=end+1;
    }
    *output=result;result=NULL;
done:
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    compat_guest_drives_free(root_guest);compat_guest_drives_free(root_host);
    compat_guest_drives_free(result);
    LeaveCriticalSection(&drives->lock);
    return error;
}

DWORD compat_guest_drives_query_device(compat_guest_drives *drives,unsigned drive,
    PWSTR output,DWORD capacity)
{
    PCWSTR value,prefix=L"";size_t length,prefix_length;DWORD error=0,result=0;
    if(!drives || drive>=26){SetLastError(ERROR_FILE_NOT_FOUND);return 0;}
    EnterCriticalSection(&drives->lock);
    value=drives->map->native[drive];
    if(drives->subst[drive]){value=drives->subst[drive];prefix=L"\\??\\";}
    if(!value){error=ERROR_FILE_NOT_FOUND;goto done;}
    prefix_length=wcslen(prefix);length=prefix_length+wcslen(value);
    if(capacity<length+2){error=ERROR_INSUFFICIENT_BUFFER;goto done;}
    if(!output){error=ERROR_INVALID_PARAMETER;goto done;}
    CopyMemory(output,prefix,prefix_length*sizeof(WCHAR));
    CopyMemory(output+prefix_length,value,(wcslen(value)+1)*sizeof(WCHAR));
    output[length+1]=0;result=(DWORD)length+2;
done:
    LeaveCriticalSection(&drives->lock);
    if(error)SetLastError(error);
    return result;
}

DWORD compat_guest_drives_subst(compat_guest_drives *drives,unsigned drive,
    PCWSTR target,DWORD flags)
{
    PWSTR guest=NULL,host=NULL;DWORD error=0,attributes;
    WCHAR name[3]={(WCHAR)(L'A'+drive),L':',0},native[4];
    if(!drives || drive>=26)return ERROR_INVALID_PARAMETER;
    if(flags&~(DDD_REMOVE_DEFINITION|DDD_EXACT_MATCH_ON_REMOVE|DDD_NO_BROADCAST_SYSTEM))
        return ERROR_NOT_SUPPORTED;
    EnterCriticalSection(&drives->lock);
    if(drives->map->mask&(1u<<drive)){error=ERROR_ACCESS_DENIED;goto done;}
    if(flags&DDD_REMOVE_DEFINITION){
        if(!drives->subst[drive]){error=ERROR_FILE_NOT_FOUND;goto done;}
        if(target && ((flags&DDD_EXACT_MATCH_ON_REMOVE)?
            _wcsicmp(target,drives->subst[drive]):
            _wcsnicmp(target,drives->subst[drive],wcslen(target)))){
            error=ERROR_FILE_NOT_FOUND;goto done;
        }
        compat_guest_drives_free(drives->subst[drive]);drives->subst[drive]=NULL;
        drives->subst_mask&=~(1u<<drive);
        /* Every stored absolute directory has room for its four-character root. */
        drives->cwd[drive][0]=name[0];drives->cwd[drive][1]=L':';
        drives->cwd[drive][2]=L'\\';drives->cwd[drive][3]=0;
        goto done;
    }
    if(!target || !*target){error=ERROR_INVALID_PARAMETER;goto done;}
    if(drives->subst[drive]){error=ERROR_ALREADY_EXISTS;goto done;}
    /* Even a too-small native query proves a host name already exists. */
    if(QueryDosDeviceW(name,native,4) || GetLastError()!=ERROR_FILE_NOT_FOUND){
        error=ERROR_ALREADY_EXISTS;goto done;
    }
    error=resolve_locked(drives,target,&guest,&host);
    if(error)goto done;
    if(letter(guest[0])==(int)drive){error=ERROR_CIRCULAR_DEPENDENCY;goto done;}
    attributes=GetFileAttributesW(host);
    if(attributes==INVALID_FILE_ATTRIBUTES){error=GetLastError();goto done;}
    if(!(attributes&FILE_ATTRIBUTE_DIRECTORY)){error=ERROR_DIRECTORY;goto done;}
    drives->subst[drive]=guest;guest=NULL;drives->subst_mask|=1u<<drive;
    drives->cwd[drive][0]=name[0];drives->cwd[drive][1]=L':';
    drives->cwd[drive][2]=L'\\';drives->cwd[drive][3]=0;
done:
    compat_guest_drives_free(guest);compat_guest_drives_free(host);
    LeaveCriticalSection(&drives->lock);
    return error;
}
