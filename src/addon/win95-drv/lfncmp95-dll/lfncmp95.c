/* Unicode open adapter for the existing BOP58 and DOS JFT/SFT interfaces.
 * See README.md for ABI provenance and the intentionally bounded operation.
 * No private handle table, drive-map parser or asynchronous guest access.
 */
#include <windows.h>
#include <string.h>
#include <winternl.h>
#include <stddef.h>
#include "request.h"
typedef WORD (WINAPI *GET16)(void);
typedef void (__cdecl *SETCF)(ULONG);
typedef void (WINAPI *SETAX)(USHORT);
typedef BYTE *(__cdecl *MAP)(ULONG, ULONG, BYTE);
typedef HANDLE (WINAPI *OPEN)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES,
                              DWORD, DWORD, HANDLE);
typedef SHORT (__cdecl *ALLOCATE)(ULONG, PVOID *, PVOID *);
typedef VOID (__cdecl *ASSOCIATE)(PVOID, HANDLE, WORD);
static GET16 get_ds, get_si;
static SETCF set_cf;
static SETAX set_ax;
static MAP map_guest;
static OPEN open_guest;
static ALLOCATE allocate_dos;
static ASSOCIATE associate_dos;
typedef HANDLE (WINAPI *FIND)(LPCWSTR, LPWIN32_FIND_DATAW);
typedef ULONG (__cdecl *SEARCH_ALLOCATE)(HANDLE);
typedef HANDLE (__cdecl *SEARCH_GET)(USHORT);
typedef BOOL (__cdecl *SEARCH_CLOSE)(USHORT);
static FIND find_guest;
static SEARCH_ALLOCATE allocate_search;
static SEARCH_GET get_search;
static SEARCH_CLOSE close_search;
typedef DWORD (__cdecl *CONVERT_TIME)(FILETIME *, FILETIME *, UINT);
static CONVERT_TIME convert_time;
static BOOL ready;
typedef char request_size_is_1156[sizeof(LFN_REQUEST) == 1156 ? 1 : -1];

/* Interpret the original 716C action/access/share fields. The byte-to-Unicode
 * conversion belongs to IFSMGR in the guest, before this boundary. */
static DWORD open_request(LFN_REQUEST *r)
{
    DWORD access, share, disposition, flags, error;
    WORD taken = 1;
    HANDLE file;
    PVOID sft;
    SHORT handle;
    unsigned i;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, FALSE};
    r->handle = 0xffff;
    r->taken = 0;
    if (r->size != sizeof(*r) || r->version != LFN_VERSION || r->operation != 1 ||
        !r->pdb || (r->pdb & 0xffff) || !r->chars || r->chars >= LFN_PATH_CHARS ||
        r->path[r->chars] || (r->mode & ~0xf7ffu) || (r->attributes & ~0x27u))
        return ERROR_INVALID_PARAMETER;
    for (i = 0; i < r->chars; ++i)
        if (!r->path[i]) return ERROR_INVALID_PARAMETER;
    switch (r->action) {
    case 1: disposition = OPEN_EXISTING; break;
    case 2: disposition = TRUNCATE_EXISTING; break;
    case 0x10: disposition = CREATE_NEW; break;
    case 0x11: case 0x12: disposition = OPEN_ALWAYS; break;
    default: return ERROR_INVALID_PARAMETER;
    }
    switch (r->mode & 0x70) {
    case 0: share = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE; break;
    case 0x10: share = 0; break;
    case 0x20: share = FILE_SHARE_READ; break;
    case 0x30: share = FILE_SHARE_WRITE; break;
    case 0x40: share = FILE_SHARE_READ | FILE_SHARE_WRITE; break;
    default: return ERROR_INVALID_PARAMETER;
    }
    switch (r->mode & 7) {
    case 0: case 4: access = GENERIC_READ; break;
    case 1: access = GENERIC_WRITE; break;
    case 2: access = GENERIC_READ | GENERIC_WRITE; break;
    default: return ERROR_INVALID_PARAMETER;
    }
    flags = r->attributes ? r->attributes : FILE_ATTRIBUTE_NORMAL;
    /* Win9x DFH modes: bit 3/15 are cache hints, not access rights.
     * Extended-size bit 12 needs no native open flag: the handle and DOS
     * offset provider already retain the full unsigned 32-bit file range. */
    if (r->mode & 0x0008) flags |= FILE_FLAG_RANDOM_ACCESS;
    if (r->mode & 0x8000) flags |= FILE_FLAG_SEQUENTIAL_SCAN;
    if (r->mode & 0x100) flags |= FILE_FLAG_NO_BUFFERING;
    if (r->mode & 0x4000) flags |= FILE_FLAG_WRITE_THROUGH;
    sa.bInheritHandle = !(r->mode & 0x80);
    SetLastError(ERROR_SUCCESS);
    file = open_guest((LPCWSTR)r->path, access, share, &sa, disposition, flags, NULL);
    error = GetLastError();
    if (file == INVALID_HANDLE_VALUE) return error ? error : ERROR_OPEN_FAILED;
    if (error == ERROR_ALREADY_EXISTS && r->action == 0x12) {
        if (GetFileType(file) == FILE_TYPE_DISK) {
            if (!SetEndOfFile(file)) {
                error = GetLastError();
                CloseHandle(file);
                return error;
            }
            taken = 3;
        } else taken = 2;
    } else if (r->action == 2) taken = 3;
    else if (error != ERROR_ALREADY_EXISTS && (r->action & 0x10)) taken = 2;
    handle = allocate_dos(r->pdb, &sft, NULL);
    if (handle < 0) {
        CloseHandle(file);
        return (DWORD)-handle;
    }
    /* Association cannot fail: its original ABI returns void. This is the
     * ownership transfer; subsequent DOS close/exit owns the native handle. */
    associate_dos(sft, file, (WORD)(r->mode & ~0x9008u));
    r->handle = (WORD)handle;
    r->taken = taken;
    return ERROR_SUCCESS;
}


/* Namespace operations keep mapping in the exported open facade. Only a
 * single validated leaf is passed to native parent-handle-relative APIs. */
typedef NTSTATUS (NTAPI *NTCREATE)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
    PIO_STATUS_BLOCK, PLARGE_INTEGER, ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
typedef NTSTATUS (NTAPI *NTINFO)(HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG,
    FILE_INFORMATION_CLASS);
typedef ULONG (WINAPI *NTERROR)(NTSTATUS);

static DWORD native_error(NTSTATUS status)
{
    NTERROR convert = (NTERROR)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
                                              "RtlNtStatusToDosError");
    return status >= 0 ? 0 : convert ? convert(status) : ERROR_GEN_FAILURE;
}

static BOOL valid_path(const uint16_t *path, WORD chars)
{
    unsigned i;
    if (!chars || chars >= LFN_PATH_CHARS || path[chars]) return FALSE;
    for (i = 0; i < chars; ++i) if (!path[i]) return FALSE;
    return TRUE;
}

static DWORD split_parent(LPCWSTR path, WCHAR parent[LFN_PATH_CHARS],
                          LPCWSTR *leaf)
{
    WCHAR *last;
    size_t length;
    wcscpy_s(parent, LFN_PATH_CHARS, path);
    for (last = parent; *last; ++last) if (*last == L'/') *last = L'\\';
    last = wcsrchr(parent, L'\\');
    if (last) {
        *leaf = path + (last - parent) + 1;
        if (last == parent || (last == parent + 2 && parent[1] == L':'))
            last[1] = 0;
        else *last = 0;
    } else if (parent[0] && parent[1] == L':') {
        *leaf = path + 2;
        parent[2] = L'.'; parent[3] = 0;
    } else {
        *leaf = path;
        wcscpy_s(parent, LFN_PATH_CHARS, L".");
    }
    length = wcslen(*leaf);
    if (!length || !wcscmp(*leaf,L".") || !wcscmp(*leaf,L"..") ||
        wcspbrk(*leaf,L"\\/:*?\"<>|") ||
        (*leaf)[length-1] == L'.' || (*leaf)[length-1] == L' ')
        return ERROR_INVALID_NAME;
    {
        typedef ULONG (NTAPI *DEVICE)(PCWSTR);
        DEVICE device = (DEVICE)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
                                               "RtlIsDosDeviceName_U");
        if (!device) return ERROR_PROC_NOT_FOUND;
        if (device(*leaf)) return ERROR_INVALID_NAME;
    }
    return 0;
}

static HANDLE open_directory(LPCWSTR path, DWORD access)
{
    return open_guest(path, access, FILE_SHARE_READ | FILE_SHARE_WRITE |
        FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
}

static DWORD relative_rename(HANDLE source, HANDLE parent, LPCWSTR leaf)
{
    BYTE storage[offsetof(FILE_RENAME_INFO,FileName) + LFN_PATH_CHARS*sizeof(WCHAR)];
    FILE_RENAME_INFO *info = (FILE_RENAME_INFO *)storage;
    IO_STATUS_BLOCK io;
    NTINFO set = (NTINFO)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
                                       "NtSetInformationFile");
    DWORD length = (DWORD)(wcslen(leaf)*sizeof(WCHAR));
    if (!set) return ERROR_PROC_NOT_FOUND;
    memset(storage,0,sizeof(storage));
    info->RootDirectory = parent;
    info->FileNameLength = length;
    memcpy(info->FileName,leaf,length);
    return native_error(set(source,&io,info,
        (ULONG)offsetof(FILE_RENAME_INFO,FileName)+length,
        (FILE_INFORMATION_CLASS)10));
}

/* Capture the actual names of the opened object. The input path may itself
 * use an alias, so it is not a sufficient rollback name. */
static DWORD original_names(HANDLE file, WCHAR leaf[LFN_PATH_CHARS], WCHAR alias[14])
{
    struct { ULONG bytes; WCHAR name[14]; } alternate={0};
    IO_STATUS_BLOCK io;
    NTINFO query=(NTINFO)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtQueryInformationFile");
    DWORD length,error=0;
    WCHAR *name;
    NTSTATUS status;
    WCHAR *base;
    alias[0]=0;
    if(!query)return ERROR_PROC_NOT_FOUND;
    name=HeapAlloc(GetProcessHeap(),0,32768*sizeof(WCHAR));
    if(!name)return ERROR_NOT_ENOUGH_MEMORY;
    length=GetFinalPathNameByHandleW(file,name,32768,FILE_NAME_NORMALIZED|VOLUME_NAME_NONE);
    if(!length)error=GetLastError();
    else if(length>=32768)error=ERROR_FILENAME_EXCED_RANGE;
    else {
        base=wcsrchr(name,L'\\');base=base?base+1:name;
        if(wcslen(base)>=LFN_PATH_CHARS)error=ERROR_FILENAME_EXCED_RANGE;
        else wcscpy_s(leaf,LFN_PATH_CHARS,base);
    }
    HeapFree(GetProcessHeap(),0,name);
    if(error)return error;
    status=query(file,&io,&alternate,sizeof(alternate),(FILE_INFORMATION_CLASS)21);
    if(status<0)return (ULONG)status==0xc0000034u?0:native_error(status);
    if(alternate.bytes>12*sizeof(WCHAR)||(alternate.bytes&1))return ERROR_INVALID_DATA;
    memcpy(alias,alternate.name,alternate.bytes);
    alias[alternate.bytes/sizeof(WCHAR)]=0;
    return 0;
}
/* Generate the destination alias with the native filesystem naming policy.
 * SetFileShortNameW resolves collisions against the actual parent directory. */
typedef struct {
    USHORT checksum;
    BOOLEAN checksum_inserted;
    UCHAR name_length;
    WCHAR name[8];
    ULONG extension_length;
    WCHAR extension[4];
    ULONG last_index;
} SHORT_CONTEXT;
static DWORD generated_alias(HANDLE file, LPCWSTR leaf)
{
    typedef VOID (NTAPI *GENERATE)(PUNICODE_STRING,BOOLEAN,SHORT_CONTEXT *,PUNICODE_STRING);
    GENERATE generate=(GENERATE)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGenerate8dot3Name");
    SHORT_CONTEXT context={0};
    WCHAR name[14];
    UNICODE_STRING source={(USHORT)(wcslen(leaf)*2),(USHORT)(wcslen(leaf)*2),(PWSTR)leaf};
    UNICODE_STRING target={0,sizeof(name)-sizeof(WCHAR),name};
    DWORD error,attempt;
    if(!generate)return ERROR_PROC_NOT_FOUND;
    for(attempt=0;attempt<1024;++attempt) {
        target.Length=0;
        generate(&source,FALSE,&context,&target);
        if(!target.Length || target.Length>sizeof(name)-sizeof(WCHAR) || (target.Length&1))return ERROR_INVALID_DATA;
        name[target.Length/sizeof(WCHAR)]=0;
        if(SetFileShortNameW(file,name))return 0;
        error=GetLastError();
        if(error!=ERROR_ALREADY_EXISTS && error!=ERROR_FILE_EXISTS)return error;
    }
    return ERROR_FILE_EXISTS;
}
static DWORD namespace_request(LFN_REQUEST *r)
{
    LPCWSTR path = (LPCWSTR)r->path, leaf, old_leaf;
    WCHAR parent_path[LFN_PATH_CHARS], old_parent_path[LFN_PATH_CHARS], alias[14], original_leaf[LFN_PATH_CHARS];
    HANDLE file = INVALID_HANDLE_VALUE, parent = INVALID_HANDLE_VALUE;
    HANDLE old_parent = INVALID_HANDLE_VALUE;
    DWORD error = 0;
    FILE_BASIC_INFO basic;
    BOOL long_target=FALSE;
    r->handle = 0; r->taken = 0;
    if (r->size != sizeof(*r) || r->version != LFN_VERSION || r->reserved ||
        !valid_path(r->path,r->chars)) return ERROR_INVALID_PARAMETER;
    if (r->operation == 2 || r->operation == 5) {
        LPCWSTR destination = r->operation == 5 ? (LPCWSTR)r->second_path : path;
        if (r->operation == 5 && !valid_path(r->second_path,r->second_chars))
            return ERROR_INVALID_PARAMETER;
        error = split_parent(destination,parent_path,&leaf);
        if (error) return error;
        parent = open_directory(parent_path,FILE_LIST_DIRECTORY |
            (r->operation == 2 ? FILE_ADD_SUBDIRECTORY : 0));
        if (parent == INVALID_HANDLE_VALUE) return GetLastError();
        if (r->operation == 2) {
            UNICODE_STRING text;
            OBJECT_ATTRIBUTES object = {0};
            IO_STATUS_BLOCK io;
            NTCREATE create = (NTCREATE)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
                                                       "NtCreateFile");
            if (!create) { error = ERROR_PROC_NOT_FOUND; goto done; }
            text.Buffer = (PWSTR)leaf;
            text.Length = (USHORT)(wcslen(leaf)*sizeof(WCHAR));
            text.MaximumLength = text.Length;
            object.Length = sizeof(object); object.RootDirectory = parent;
            object.ObjectName = &text; object.Attributes = 0x40;
            error = native_error(create(&file,FILE_READ_ATTRIBUTES|SYNCHRONIZE,
                &object,&io,NULL,FILE_ATTRIBUTE_DIRECTORY,
                FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                2,0x21,NULL,0)); /* FILE_CREATE, directory, synchronous. */
            if (error) file = INVALID_HANDLE_VALUE;
            goto done;
        }
        error = split_parent(path,old_parent_path,&old_leaf);
        if (error) goto done;
        old_parent = open_directory(old_parent_path,FILE_LIST_DIRECTORY);
        if (old_parent == INVALID_HANDLE_VALUE) { error = GetLastError(); goto done; }
        file = open_directory(path,DELETE|FILE_READ_ATTRIBUTES);
        if (file == INVALID_HANDLE_VALUE) { error = GetLastError(); goto done; }
        {
            BOOL spaces, legal;
            if (!CheckNameLegalDOS8Dot3W(leaf,NULL,0,&spaces,&legal)) {
                error = GetLastError(); goto done;
            }
            /* A short destination is its own DOS name. Keeping the old name
             * would reserve it on the backup and prevent file replacement. */
            alias[0] = 0;
            long_target = !legal || spaces;
            if (long_target) {
                error = original_names(file,original_leaf,alias);
                if (error) goto done;
            }
        }
        error = relative_rename(file,parent,leaf);
        if (error || !long_target) goto done;
        error = generated_alias(file,leaf);
        if (error) {
            DWORD rollback;
            rollback = relative_rename(file,old_parent,original_leaf);
            if (!rollback && !SetFileShortNameW(file,alias)) rollback = GetLastError();
            if (rollback) error = rollback;
        }
        goto done;
    }
    if (r->operation == 12 && (r->action || wcspbrk(path,L"*?")))
        return ERROR_INVALID_PARAMETER;
    if (r->operation != 12 && (r->operation < 3 || r->operation > 6))
        return ERROR_INVALID_FUNCTION;
    if (r->operation == 4 && (r->mode > 1 ||
        (r->mode == 1 && (r->attributes & ~0x37u)))) return ERROR_INVALID_PARAMETER;
    file = open_guest(path,FILE_READ_ATTRIBUTES |
        ((r->operation == 3 || r->operation == 12) ? DELETE : 0) |
        (r->operation == 4 && r->mode == 1 ? FILE_WRITE_ATTRIBUTES : 0),
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS |
        (r->operation == 12 ? FILE_FLAG_OPEN_REPARSE_POINT : 0),NULL);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    if (!GetFileInformationByHandleEx(file,FileBasicInfo,&basic,sizeof(basic))) {
        error = GetLastError(); goto done;
    }
    switch (r->operation) {
    case 3:
    case 12: {
        FILE_DISPOSITION_INFO disposition = {TRUE};
        BOOL directory = (basic.FileAttributes&FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (r->operation == 3 && !directory) error = ERROR_DIRECTORY;
        else if (r->operation == 12 && directory) error = ERROR_ACCESS_DENIED;
        else if (!SetFileInformationByHandle(file,FileDispositionInfo,
                                             &disposition,sizeof(disposition)))
            error = GetLastError();
        break;
    }
    case 4:
        if (!r->mode) r->taken = (WORD)(basic.FileAttributes&0x37);
        else {
            memset(&basic,0,sizeof(basic));
            basic.FileAttributes = (r->attributes & 0x27) ? (r->attributes & 0x27) : FILE_ATTRIBUTE_NORMAL;
            if (!SetFileInformationByHandle(file,FileBasicInfo,&basic,sizeof(basic)))
                error = GetLastError();
        }
        break;
    case 6: {
        WCHAR filesystem[32];
        DWORD maximum, flags;
        if (!GetVolumeInformationByHandleW(file,NULL,0,NULL,&maximum,
                                           &flags,filesystem,32))
            error = GetLastError();
        else {
            unsigned i;
            /* Only the original DOS-visible capability bits cross this ABI. */
            r->volume_flags = flags & 0x8007;
            r->maximum_component = min(maximum,LFN_PATH_CHARS-1);
            r->maximum_path = LFN_PATH_CHARS;
            for (i=0; i<32; ++i) {
                if (filesystem[i]>127) { error = ERROR_INVALID_DATA; break; }
                r->filesystem[i] = (char)filesystem[i];
                if (!filesystem[i]) break;
            }
            /* LFN capability is intentionally withheld until guest routing
             * and the required namespace services pass integration. */
        }
        break;
    }
    default: error = ERROR_INVALID_FUNCTION; break;
    }
done:
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (parent != INVALID_HANDLE_VALUE) CloseHandle(parent);
    if (old_parent != INVALID_HANDLE_VALUE) CloseHandle(old_parent);
    return error;
}



/* DOS supplies the selected drive and its current directory through the SYS
 * callback. Normalize a fully qualified guest string (no host cwd lookup),
 * then query each component through the existing mapped wide find facade. */
static DWORD path_request(LFN_REQUEST *r)
{
    WCHAR joined[LFN_PATH_CHARS], full[LFN_PATH_CHARS], output[LFN_PATH_CHARS];
    LPCWSTR input=(LPCWSTR)r->path, tail, cwd=(LPCWSTR)r->second_path;
    WCHAR *part,*end;
    size_t used=3, count;
    DWORD n;
    BOOL absolute;
    if(r->size!=sizeof(*r) || r->version!=LFN_VERSION || r->reserved ||
       r->mode>2 || r->action<1 || r->action>26 ||
       !valid_path(r->path,r->chars) || r->second_chars>=LFN_PATH_CHARS ||
       r->second_path[r->second_chars]) return ERROR_INVALID_PARAMETER;
    for(n=0;n<r->second_chars;++n)if(!r->second_path[n])return ERROR_INVALID_PARAMETER;
    tail=input;
    if(input[1]==L':'){
        WCHAR drive=input[0];
        if(drive>=L'a' && drive<=L'z')drive-=L'a'-L'A';
        if(drive!=L'A'+r->action-1)return ERROR_INVALID_DRIVE;
        tail+=2;
    }
    absolute=tail[0]==L'\\' || tail[0]==L'/';
    joined[0]=(WCHAR)(L'A'+r->action-1);joined[1]=L':';joined[2]=L'\\';joined[3]=0;
    if(!absolute && r->second_chars){
        count=r->second_chars;
        if(used+count+1>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
        memcpy(joined+used,cwd,count*sizeof(WCHAR));used+=count;
        joined[used++]=L'\\';
    }
    if(absolute)++tail;
    count=wcslen(tail);
    if(used+count>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
    memcpy(joined+used,tail,(count+1)*sizeof(WCHAR));
    n=GetFullPathNameW(joined,LFN_PATH_CHARS,full,NULL);
    if(!n)return GetLastError();
    if(n>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
    if(!r->mode)wcscpy_s(output,LFN_PATH_CHARS,full);
    else {
        memcpy(output,full,3*sizeof(WCHAR));output[3]=0;used=3;
        part=full+3;
        while(*part){
            WIN32_FIND_DATAW found;
            HANDLE search;
            LPCWSTR name;
            WCHAR saved;
            end=wcschr(part,L'\\');
            if(!end)end=part+wcslen(part);
            saved=*end;*end=0;
            search=find_guest(full,&found);
            *end=saved;
            if(search==INVALID_HANDLE_VALUE)return GetLastError();
            FindClose(search);
            name=r->mode==1 && found.cAlternateFileName[0] ?
                found.cAlternateFileName : found.cFileName;
            count=wcslen(name);
            if(used+count+(saved?1:0)>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
            memcpy(output+used,name,count*sizeof(WCHAR));used+=count;
            if(saved)output[used++]=L'\\';
            output[used]=0;
            if(!saved)break;
            part=end+1;
        }
    }
    r->second_chars=(WORD)wcslen(output);
    memcpy(r->second_path,output,(r->second_chars+1)*sizeof(WCHAR));
    r->handle=0;r->taken=0;
    return 0;
}

/* Reuse the original DEM search table, including its PSP checks and DOS_Abort
 * cleanup. No addon search-handle registry or native handles in guest memory.
 * The Win32 unfiltered/date-format0 contract is the selected boundary; other
 * DOS attribute filters remain with the original guest provider. */
static DWORD search_request(LFN_REQUEST *r)
{
    WIN32_FIND_DATAW found;
    HANDLE search;
    ULONG dos;
    if (r->size != sizeof(*r) || r->version != LFN_VERSION || r->reserved ||
        !r->pdb || (r->pdb&0xffff)) return ERROR_INVALID_PARAMETER;
    r->taken = 0; r->handle = 0;
    if (r->operation == 10)
        return close_search(r->mode) ? 0 : ERROR_INVALID_HANDLE;
    if (r->action > 1) return ERROR_INVALID_PARAMETER;
    if (r->operation == 8) {
        if (!valid_path(r->path,r->chars) || (r->attributes&0xff00) ||
            (r->attributes&0x16)!=0x16) return ERROR_INVALID_PARAMETER;
        search = find_guest((LPCWSTR)r->path,&found);
        if (search == INVALID_HANDLE_VALUE) return GetLastError();
        dos = allocate_search(search);
        if (dos == (ULONG)-1) {
            FindClose(search);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        r->handle = (WORD)dos;
    } else if (r->operation == 9) {
        search = get_search(r->mode);
        if (search == INVALID_HANDLE_VALUE) return ERROR_INVALID_HANDLE;
        if (!FindNextFileW(search,&found)) return GetLastError();
        r->handle = 0;
    } else return ERROR_INVALID_FUNCTION;
    if (r->action == 1) {
        FILETIME times[3];
        DWORD status = convert_time(&times[0], &found.ftCreationTime, 1);
        if (!status) status = convert_time(&times[1], &found.ftLastAccessTime, 1);
        if (!status) status = convert_time(&times[2], &found.ftLastWriteTime, 1);
        if (status) {
            if (r->operation == 8) { close_search(r->handle); r->handle = 0; }
            return native_error((NTSTATUS)status);
        }
        found.ftCreationTime = times[0];
        found.ftLastAccessTime = times[1];
        found.ftLastWriteTime = times[2];
    }
    memcpy(r->find_metadata,&found,offsetof(WIN32_FIND_DATAW,cFileName));
    r->chars = (WORD)wcslen(found.cFileName);
    memcpy(r->path,found.cFileName,(r->chars+1)*sizeof(WCHAR));
    r->second_chars = (WORD)wcslen(found.cAlternateFileName);
    memcpy(r->second_path,found.cAlternateFileName,
           (r->second_chars+1)*sizeof(WCHAR));
    return 0;
}

static BOOL bind_worker(void)
{
    HMODULE worker = GetModuleHandleW(NULL);
    ready = FALSE;
    get_ds = (GET16)GetProcAddress(worker, "getDS");
    get_si = (GET16)GetProcAddress(worker, "getSI");
    set_cf = (SETCF)GetProcAddress(worker, "setCF");
    set_ax = (SETAX)GetProcAddress(worker, "setAX");
    map_guest = (MAP)GetProcAddress(worker, "MGetVdmPointer");
    open_guest = (OPEN)GetProcAddress(worker, "compat_fs_CreateFileW");
    allocate_dos = (ALLOCATE)GetProcAddress(worker, "VDDAllocateDosHandle");
    associate_dos = (ASSOCIATE)GetProcAddress(worker, "VDDAssociateNtHandle");
    find_guest = (FIND)GetProcAddress(worker, "compat_fs_FindFirstFileW");
    allocate_search = (SEARCH_ALLOCATE)GetProcAddress(worker, "demWOWLFNAllocateSearchHandle");
    get_search = (SEARCH_GET)GetProcAddress(worker, "demWOWLFNGetSearchHandle");
    close_search = (SEARCH_CLOSE)GetProcAddress(worker, "demWOWLFNCloseSearchHandle");
    convert_time = (CONVERT_TIME)GetProcAddress(worker, "dempLFNConvertFileTime");
    ready = convert_time && find_guest && allocate_search && get_search && close_search && get_ds && get_si && set_cf && set_ax && map_guest && open_guest &&
            allocate_dos && associate_dos;
    return ready;
}

/* BOP58 registers the module even when LfnInit sets CF. Reject unavailable
 * host interfaces before registration instead. Only inspect exports of the
 * already loaded executable here; no guest calls, I/O or module loading. */
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reserved;
    return reason != DLL_PROCESS_ATTACH || bind_worker();
}

void WINAPI LfnInit(void)
{
    set_cf(0);
}

void WINAPI LfnDispatch(void)
{
    LFN_REQUEST request;
    BYTE *guest;
    WORD offset;
    DWORD error = ERROR_INVALID_PARAMETER;
    if (!ready) return;
    offset = get_si();
    guest = offset <= 65536u - sizeof(request) ?
        map_guest(((ULONG)get_ds() << 16) | offset, sizeof(request), FALSE) : NULL;
    if (guest) {
        memcpy(&request, guest, sizeof(request));
        error = request.operation == 1 ? open_request(&request) :
            request.operation == 7 ? path_request(&request) :
            request.operation >= 8 && request.operation <= 10 ? search_request(&request) : namespace_request(&request);
        request.error = (WORD)error;
        memcpy(guest, &request, sizeof(request));
    }
    set_ax((USHORT)error);
    set_cf(error != ERROR_SUCCESS);
}
