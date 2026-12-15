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
typedef BOOL (WINAPI *DELETE_FILE)(LPCWSTR);
static DELETE_FILE delete_guest;
static ALLOCATE allocate_dos;
static ASSOCIATE associate_dos;
typedef HANDLE (WINAPI *FIND)(LPCWSTR, LPWIN32_FIND_DATAW);
typedef ULONG (__cdecl *SEARCH_ALLOCATE)(HANDLE);
typedef BOOL (__cdecl *SEARCH_CLOSE)(USHORT);
static FIND find_guest;
static SEARCH_ALLOCATE allocate_search;
static SEARCH_CLOSE close_search;
typedef DWORD (__cdecl *SEARCH_RESULT)(USHORT, USHORT, BOOL, PWIN32_FIND_DATAW);
static SEARCH_RESULT search_result;
typedef DWORD (__cdecl *CONVERT_TIME)(FILETIME *, FILETIME *, UINT);
static CONVERT_TIME convert_time;
typedef struct { WORD uDosDate, uDosTime, uMilliseconds; } DOS_TIME_INFO;
typedef DWORD (__cdecl *TIME_CONTROL)(UINT, FILETIME *, DOS_TIME_INFO *);
typedef BOOL (__cdecl *USE_UTC)(HANDLE);
static TIME_CONTROL time_control;
static USE_UTC use_utc;
typedef DWORD (__cdecl *QUERY_PATH)(LPCWSTR,LPWSTR,USHORT,USHORT);
static QUERY_PATH query_path;
typedef DWORD (__cdecl *DIRECTORY)(USHORT,LPCWSTR,LPWSTR,USHORT);
static DIRECTORY directory_guest;
typedef DWORD (__cdecl *SUBST)(USHORT,USHORT,LPWSTR,USHORT);
static SUBST subst_guest;
typedef DWORD (__cdecl *SHORT_NAME)(LPWSTR,LPCWSTR,USHORT);
static SHORT_NAME generate_short;
static BOOL ready;
__declspec(dllimport) BOOLEAN NTAPI RtlIsNameInExpression(PUNICODE_STRING,PUNICODE_STRING,BOOLEAN,PWCH);
__declspec(dllimport) WCHAR NTAPI RtlUpcaseUnicodeChar(WCHAR);
typedef char request_size_is_1156[sizeof(LFN_REQUEST) == 1156 ? 1 : -1];

static BOOL valid_request(const LFN_REQUEST *r)
{
    return r->size == sizeof(*r) && r->version == LFN_VERSION && !r->reserved;
}

static BOOL valid_path(const uint16_t *path, WORD chars)
{
    unsigned i;
    if (!chars || chars >= LFN_PATH_CHARS || path[chars]) return FALSE;
    for (i = 0; i < chars; ++i) if (!path[i]) return FALSE;
    return TRUE;
}

/* Interpret the original 716C action/access/share fields. The byte-to-Unicode
 * conversion belongs to IFSMGR in the guest, before this boundary. */
static DWORD open_request(LFN_REQUEST *r)
{
    DWORD access, share, disposition, flags, error;
    WORD taken = 1;
    HANDLE file;
    PVOID sft;
    SHORT handle;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, FALSE};
    r->handle = 0xffff;
    r->taken = 0;
    if (!valid_request(r) || r->operation != 1 ||
        !r->pdb || (r->pdb & 0xffff) || !valid_path(r->path,r->chars) || (r->mode & ~0xf7ffu) || (r->attributes & ~0x27u))
        return ERROR_INVALID_PARAMETER;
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
/* Original DOS owns date packing, rounding and volume time policy. Native
 * handle APIs own storage; Unicode paths have already crossed the map once. */
static DWORD attribute_time(LFN_REQUEST *r, HANDLE file)
{
    DOS_TIME_INFO *info=(DOS_TIME_INFO *)r->result.find_metadata;
    FILETIME times[3];
    unsigned index=r->mode>=7?0:r->mode>=5?1:2;
    DWORD status;
    r->taken=r->attributes;
    if(r->mode&1) {
        status=time_control(1,&times[index],info);
        if(status)return native_error((NTSTATUS)status);
        if(!SetFileTime(file,index==0?&times[0]:NULL,
            index==1?&times[1]:NULL,index==2?&times[2]:NULL))return GetLastError();
    } else {
        if(!GetFileTime(file,&times[0],&times[1],&times[2]))return GetLastError();
        status=time_control(use_utc(file)?0x10:0,&times[index],info);
        /* Original DEM permits its clamped last-write date on invalid data. */
        if(status && !(r->mode==4 && native_error((NTSTATUS)status)==ERROR_INVALID_DATA))
            return native_error((NTSTATUS)status);
    }
    return 0;
}

static DWORD compressed_size(LFN_REQUEST *r,HANDLE file)
{
    FILE_COMPRESSION_INFO info;
    if(!GetFileInformationByHandleEx(file,FileCompressionInfo,&info,sizeof(info)))
        return GetLastError();
    r->result.find_metadata[0]=info.CompressedFileSize.LowPart;
    r->handle=(WORD)info.CompressedFileSize.LowPart;
    return 0;
}

/* Both enumeration and wildcard deletion borrow the original DOS search owner. */
static DWORD open_search(LPCWSTR path,WORD attributes,WIN32_FIND_DATAW *found,WORD *handle)
{
    HANDLE native=find_guest(path,found);
    ULONG dos;
    DWORD status;
    *handle=0;
    if(native==INVALID_HANDLE_VALUE)return GetLastError();
    dos=allocate_search(native);
    if(dos==(ULONG)-1) {FindClose(native);return ERROR_NOT_ENOUGH_MEMORY;}
    status=search_result((WORD)dos,attributes,TRUE,found);
    if(status) {close_search((WORD)dos);return native_error((NTSTATUS)status);}
    *handle=(WORD)dos;
    return 0;
}

/* DOS SI!=0 enables wildcard expansion. Both routes delete through the same
 * mapped Win32 facade; no separate matcher, mapping or handle registry. */
static DWORD delete_request(LFN_REQUEST *r)
{
    WCHAR path[LFN_PATH_CHARS],*leaf,*part;
    WIN32_FIND_DATAW found;
    WORD search;
    DWORD error,status;
    size_t prefix,length;
    BOOL deleted=FALSE;
    r->handle=0;r->taken=0;
    if(!valid_request(r) || !valid_path(r->path,r->chars))return ERROR_INVALID_PARAMETER;
    if(!r->action) {
        if(wcspbrk((LPCWSTR)r->path,L"*?"))return ERROR_INVALID_PARAMETER;
        return delete_guest((LPCWSTR)r->path)?0:GetLastError();
    }
    if(!r->pdb || (r->pdb&0xffff))return ERROR_INVALID_PARAMETER;
    wcscpy_s(path,LFN_PATH_CHARS,(LPCWSTR)r->path);
    for(part=path;*part;++part)if(*part==L'/')*part=L'\\';
    leaf=wcsrchr(path,L'\\');
    leaf=leaf?leaf+1:path+(path[1]==L':'?2:0);
    prefix=(size_t)(leaf-path);
    error=open_search(path,r->attributes,&found,&search);
    if(error)return error;
    for(;;) {
        length=wcslen(found.cFileName);
        if(prefix+length>=LFN_PATH_CHARS) {error=ERROR_FILENAME_EXCED_RANGE;break;}
        memcpy(leaf,found.cFileName,(length+1)*sizeof(WCHAR));
        if(!delete_guest(path)) {error=GetLastError();break;}
        deleted=TRUE;
        status=search_result(search,0,FALSE,&found);
        if(status) {error=native_error((NTSTATUS)status);break;}
    }
    close_search(search);
    /* Retain original DOS behavior: stop at the first failure, but report
     * success if at least one matching file was deleted before that failure. */
    return deleted?0:error;
}

/* FileFsFullSizeInformation, in native allocation units. */
typedef struct {
    LONGLONG total, available, actual;
    ULONG sectors, bytes;
} VOLUME_SIZE;

static DWORD format_space(LFN_SPACE *out, const VOLUME_SIZE *size)
{
    LFN_SPACE result = {0};
    ULONGLONG total, available;
    DWORD sectors = size->sectors;
    if (!sectors || !size->bytes || size->total <= 0 || size->available < 0 ||
        size->available > size->total) return ERROR_INVALID_DATA;
    total = size->total;
    available = size->available;
    /* Only the logical cluster pair can change scale. Saturate fixed-unit
       counters independently, before multiplication can overflow. */
    result.size = sizeof(result);
    result.bytes_per_sector = size->bytes;
    result.total_units = (DWORD)min(total,MAXDWORD);
    result.free_units = (DWORD)min(available,MAXDWORD);
    result.total_sectors = total > MAXDWORD/sectors ? MAXDWORD : (DWORD)total*sectors;
    result.free_sectors = available > MAXDWORD/sectors ? MAXDWORD : (DWORD)available*sectors;
    while (total > MAXDWORD) {
        if (sectors > MAXDWORD/2) return ERROR_ARITHMETIC_OVERFLOW;
        sectors *= 2;
        total /= 2;
        available /= 2;
    }
    result.sectors_per_cluster = sectors;
    result.total_clusters = (DWORD)total;
    result.free_clusters = (DWORD)available;
    *out = result;
    return 0;
}

static DWORD volume_space(HANDLE file, LFN_SPACE *out)
{
    typedef NTSTATUS (NTAPI *QUERY_VOLUME)(HANDLE,PIO_STATUS_BLOCK,PVOID,ULONG,ULONG);
    QUERY_VOLUME query = (QUERY_VOLUME)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
                                                     "NtQueryVolumeInformationFile");
    IO_STATUS_BLOCK io;
    VOLUME_SIZE size;
    FILE_STANDARD_INFO info;
    NTSTATUS status;
    if (!query) return ERROR_NOT_SUPPORTED;
    if (!GetFileInformationByHandleEx(file,FileStandardInfo,&info,sizeof(info)))
        return GetLastError();
    if (!info.Directory) return ERROR_DIRECTORY;
    status = query(file,&io,&size,sizeof(size),7); /* FileFsFullSizeInformation */
    if (status < 0) return native_error(status);
    if (io.Information != sizeof(size)) return ERROR_INVALID_DATA;
    return format_space(out,&size);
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
    if (!valid_request(r) ||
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
    if (r->operation != 17 && (r->operation < 3 || r->operation > 6))
        return ERROR_INVALID_FUNCTION;
    if (r->operation == 4) {
        if (r->mode > 8) return ERROR_INVALID_PARAMETER;
        /* Original DOS ignores volume-id, rejects other non-settable bits. */
        if (r->mode == 1 && (r->attributes & ~0x2fu)) return ERROR_ACCESS_DENIED;
    }
    file = open_guest(path,
        (r->operation == 4 && (r->mode & 1) ? FILE_WRITE_ATTRIBUTES : FILE_READ_ATTRIBUTES) |
        (r->operation == 3 ? DELETE : 0),
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,NULL);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    switch (r->operation) {
    case 3: {
        FILE_DISPOSITION_INFO disposition = {TRUE};
        BOOL directory;
        if (!GetFileInformationByHandleEx(file,FileBasicInfo,&basic,sizeof(basic))) {
            error=GetLastError();break;
        }
        directory = (basic.FileAttributes&FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (!directory) error = ERROR_DIRECTORY;
        else if (!SetFileInformationByHandle(file,FileDispositionInfo,
                                             &disposition,sizeof(disposition)))
            error = GetLastError();
        break;
    }
    case 4:
        r->handle=0x7143;r->taken=r->attributes;
        if(r->mode==2) {error=compressed_size(r,file);break;}
        if(r->mode>=3) {error=attribute_time(r,file);break;}
        if (!r->mode) {
            if(!GetFileInformationByHandleEx(file,FileBasicInfo,&basic,sizeof(basic)))
                error=GetLastError();
            else r->handle = r->taken = (WORD)(basic.FileAttributes&0x37);
        }
        else {
            memset(&basic,0,sizeof(basic));
            basic.FileAttributes = (r->attributes & 0x27) ? (r->attributes & 0x27) : FILE_ATTRIBUTE_NORMAL;
            if (!SetFileInformationByHandle(file,FileBasicInfo,&basic,sizeof(basic)))
                error = GetLastError();
        }
        break;
    case 17:
        error = volume_space(file,&r->result.space);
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
            r->volume_flags = (flags & 0x8007) | 0x4000;
            r->maximum_component = min(maximum,LFN_PATH_CHARS-1);
            r->maximum_path = LFN_PATH_CHARS;
            for (i=0; i<32; ++i) {
                if (filesystem[i]>127) { error = ERROR_INVALID_DATA; break; }
                r->filesystem[i] = (char)filesystem[i];
                if (!filesystem[i]) break;
            }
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



/* GetShortPathName may succeed with unchanged long components on volumes
 * without automatic 8.3 creation. Only DOS short-path consumers need a
 * persistent alias. Work below the guest drive root, never on host prefixes. */
static DWORD dos_path(LPCWSTR input,LPWSTR output,WORD mode)
{
    WCHAR path[LFN_PATH_CHARS],leaf[LFN_PATH_CHARS],alias[14];
    DWORD status=query_path(input,output,LFN_PATH_CHARS,mode);
    if(status)return native_error((NTSTATUS)status);
    if(output[0]==L'\\' && output[1]==L'\\')return 0; /* UNC provider owns its names. */
    for(unsigned pass=0;pass<2;++pass) {
        BOOL missing=FALSE;
        if(!output[0] || output[1]!=L':' || output[2]!=L'\\')return ERROR_INVALID_NAME;
        wcscpy_s(path,LFN_PATH_CHARS,output);
        for(WCHAR *part=path+3;*part;) {
            WCHAR *end=wcschr(part,L'\\');
            BOOL spaces,legal;
            if(end)*end=0;
            if(!CheckNameLegalDOS8Dot3W(part,NULL,0,&spaces,&legal))return GetLastError();
            if(!legal || spaces) {
                HANDLE file;
                DWORD error;
                if(pass)return ERROR_INVALID_NAME;
                file=open_guest(path,DELETE|FILE_READ_ATTRIBUTES,
                    FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
                    FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
                if(file==INVALID_HANDLE_VALUE)return GetLastError();
                error=original_names(file,leaf,alias);
                if(!error && !*alias)error=generated_alias(file,leaf);
                CloseHandle(file);
                if(error)return error;
                missing=TRUE;
            }
            if(!end)break;
            *end=L'\\';
            part=end+1;
        }
        if(!missing)return 0;
        status=query_path(input,output,LFN_PATH_CHARS,mode);
        if(status)return native_error((NTSTATUS)status);
    }
    return ERROR_INVALID_NAME;
}

/* Classic FindFirst still uses the DOS DTA. Resolve the parent separately
 * for a wildcard or an absent 8.3 leaf. Never truncate a literal long leaf. */
static DWORD classic_path(WCHAR *path, WCHAR *output, WORD function)
{
    WCHAR parent[LFN_PATH_CHARS];
    const WCHAR *leaf;
    BOOL spaces,legal;
    DWORD error;
    size_t n;
    if(!function) {
        wcscpy_s(output,LFN_PATH_CHARS,path);
        return 0;
    }
    if(function!=0x4e && function!=0x5a && function!=0x60)return ERROR_INVALID_PARAMETER;
    if(!wcsncmp(path,L"\\\\",2))return ERROR_BAD_NETPATH;
    for(WCHAR *p=path;*p;++p)if(*p==L'/')*p=L'\\';
    if(!wcspbrk(path,L"*?")) {
        error=dos_path(path,output,0x8001);
        if(!error || function!=0x60 ||
           (error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND))return error;
    } else if(function==0x5a)return ERROR_INVALID_NAME;
    leaf=wcsrchr(path,L'\\');
    if(!leaf || !leaf[1])return ERROR_INVALID_NAME;
    ++leaf;
    n=(size_t)(leaf-path);
    wcsncpy_s(parent,LFN_PATH_CHARS,path,n);
    if(wcspbrk(parent,L"*?"))return ERROR_PATH_NOT_FOUND;
    if(!wcspbrk(leaf,L"*?")) {
        if(!CheckNameLegalDOS8Dot3W(leaf,NULL,0,&spaces,&legal))return GetLastError();
        if(!legal || spaces)return ERROR_FILE_NOT_FOUND;
    }
    error=dos_path(parent,output,0x8001);
    if(error)return error;
    n=wcslen(output);
    if(n && output[n-1]!=L'\\') {
        if(n+1>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
        output[n++]=L'\\';
    }
    if(n+wcslen(leaf)>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
    wcscpy_s(output+n,LFN_PATH_CHARS-n,leaf);
    return 0;
}

/* DOS supplies the selected drive and its current directory through the SYS
 * callback. Normalize a fully qualified guest string (no host cwd lookup),
 * then call original DEM Unicode path providers, including their SUBST policy. */
static DWORD path_request(LFN_REQUEST *r)
{
    WCHAR joined[LFN_PATH_CHARS];
    LPCWSTR input=(LPCWSTR)r->path,tail,cwd=(LPCWSTR)r->second_path;
    size_t used=3,count;
    DWORD n,status;
    BOOL absolute,unc;
    if(!valid_request(r) || (r->operation==7 && ((r->mode&~0x8003) || (r->mode&0xff)>2)) ||
       !valid_path(r->path,r->chars))return ERROR_INVALID_PARAMETER;
    unc=input[0]==L'\\' && input[1]==L'\\';
    if(unc)wcscpy_s(joined,LFN_PATH_CHARS,input);
    else {
        if(r->action<1 || r->action>26 || r->second_chars>=LFN_PATH_CHARS ||
           r->second_path[r->second_chars])return ERROR_INVALID_PARAMETER;
        for(n=0;n<r->second_chars;++n)if(!cwd[n])return ERROR_INVALID_PARAMETER;
        tail=input;
        if(input[1]==L':') {
            WCHAR drive=input[0];
            if(drive>=L'a' && drive<=L'z')drive-=L'a'-L'A';
            if(drive!=L'A'+r->action-1)return ERROR_INVALID_DRIVE;
            tail+=2;
        }
        absolute=tail[0]==L'\\' || tail[0]==L'/';
        joined[0]=(WCHAR)(L'A'+r->action-1);joined[1]=L':';joined[2]=L'\\';joined[3]=0;
        if(!absolute && r->second_chars) {
            count=r->second_chars;
            if(used+count+1>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
            memcpy(joined+used,cwd,count*sizeof(WCHAR));used+=count;
            joined[used++]=L'\\';
        }
        if(absolute)++tail;
        count=wcslen(tail);
        if(used+count>=LFN_PATH_CHARS)return ERROR_FILENAME_EXCED_RANGE;
        memcpy(joined+used,tail,(count+1)*sizeof(WCHAR));
    }
    if(r->operation==18) {
        status=classic_path(joined,(LPWSTR)r->second_path,r->mode);
        if(status)return status;
    } else if((r->mode&0xff)==1) {
        status=dos_path(joined,(LPWSTR)r->second_path,r->mode);
        if(status)return status;
    } else {
        status=query_path(joined,(LPWSTR)r->second_path,LFN_PATH_CHARS,r->mode);
        if(status)return native_error((NTSTATUS)status);
    }
    r->second_chars=(WORD)wcslen((LPCWSTR)r->second_path);
    r->handle=0;r->taken=0;
    return 0;
}

static DWORD short_name_request(LFN_REQUEST *r)
{
    DWORD status;
    if(!valid_request(r) || !valid_path(r->path,r->chars) || r->mode>1)
        return ERROR_INVALID_PARAMETER;
    if(wcspbrk((LPCWSTR)r->path,L"\\/:"))return ERROR_INVALID_NAME;
    memset(r->second_path,0,sizeof(r->second_path));
    status=generate_short((LPWSTR)r->second_path,(LPCWSTR)r->path,r->mode);
    if(status)return native_error((NTSTATUS)status);
    r->second_chars=(WORD)wcslen((LPCWSTR)r->second_path);
    r->handle=0;r->taken=0;
    return 0;
}

static DWORD subst_request(LFN_REQUEST *r)
{
    DWORD status;
    if(!valid_request(r))return ERROR_INVALID_PARAMETER;
    if(r->mode>2)return ERROR_INVALID_FUNCTION;
    if(!r->action || r->action>26)return ERROR_INVALID_DRIVE;
    if(!r->mode && !valid_path(r->path,r->chars))return ERROR_INVALID_PARAMETER;
    r->handle=0;r->taken=0;
    status=subst_guest(r->mode,r->action,(LPWSTR)(r->mode==2?r->second_path:r->path),LFN_PATH_CHARS);
    if(!status && r->mode==2)r->second_chars=(WORD)wcslen((LPCWSTR)r->second_path);
    return status?native_error((NTSTATUS)status):0;
}

static DWORD directory_request(LFN_REQUEST *r)
{
    DWORD status;
    size_t length;
    if(!valid_request(r))return ERROR_INVALID_PARAMETER;
    r->handle=0;r->taken=0;
    if(r->operation==13) {
        WCHAR short_path[LFN_PATH_CHARS];
        if(!valid_path(r->path,r->chars))return ERROR_INVALID_PARAMETER;
        status=dos_path((LPCWSTR)r->path,short_path,0x8001);
        if(status)return status;
        status=directory_guest(0,short_path,NULL,0);
    } else {
        if(r->mode>26)return ERROR_INVALID_DRIVE;
        status=directory_guest(r->mode,NULL,(LPWSTR)r->second_path,LFN_PATH_CHARS);
        if(!status) {
            length=wcslen((LPCWSTR)r->second_path);
            if(length<3 || r->second_path[1]!=L':' || r->second_path[2]!=92)
                return ERROR_INVALID_DATA;
            length-=3;
            memmove(r->second_path,r->second_path+3,(length+1)*sizeof(WCHAR));
            r->second_chars=(WORD)length;
        }
    }
    return status?native_error((NTSTATUS)status):0;
}

/* Reuse the original DEM search table, including its PSP checks and DOS_Abort
 * cleanup. No addon search-handle registry or native handles in guest memory.
 * The worker binding retains original DEM attribute filters for both native
 * and original-DOS-created searches. Label-only entries share that same owner. */
/* Only the volume label is synthesized: query the existing mapped directory
 * handle, use the native wildcard matcher, and borrow the original DEM table. */
static DWORD volume_search(LPCWSTR input,WIN32_FIND_DATAW *found,WORD *handle)
{
    WCHAR parent[LFN_PATH_CHARS],pattern[LFN_PATH_CHARS],*leaf,*p;
    UNICODE_STRING expression,name;
    HANDLE directory;
    DWORD error=0,status;
    ULONG allocated;
    BOOL matches;
    wcscpy_s(parent,LFN_PATH_CHARS,input);
    for(p=parent;*p;++p)if(*p==L'/')*p=L'\\';
    leaf=wcsrchr(parent,L'\\');
    leaf=leaf?leaf+1:parent+(parent[1]==L':'?2:0);
    if(!*leaf)return ERROR_FILE_NOT_FOUND;
    wcscpy_s(pattern,LFN_PATH_CHARS,leaf);
    if(leaf==parent || leaf[-1]==L':')wcscpy_s(leaf,LFN_PATH_CHARS-(leaf-parent),L".");
    else *leaf=0;
    directory=open_guest(parent,FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,NULL);
    if(directory==INVALID_HANDLE_VALUE)return GetLastError();
    memset(found,0,sizeof(*found));
    if(!GetVolumeInformationByHandleW(directory,found->cFileName,LFN_PATH_CHARS,
                                      NULL,NULL,NULL,NULL,0))error=GetLastError();
    CloseHandle(directory);
    if(error)return error;
    if(!found->cFileName[0])return ERROR_FILE_NOT_FOUND;
    /* Win32 wildcard spelling to native DOS expression; native RTL owns matching. */
    if(!wcscmp(pattern,L"*.*"))wcscpy_s(pattern,LFN_PATH_CHARS,L"*");
    for(p=pattern;*p;++p) {
        if(*p==L'?')*p=L'>';
        else if(*p==L'*' && p[1]==L'.')*p=L'<';
        else if(*p==L'.' && (!p[1] || p[1]==L'?' || p[1]==L'*'))*p=L'"';
        else *p=RtlUpcaseUnicodeChar(*p);
    }
    expression.Buffer=pattern;expression.Length=(USHORT)(wcslen(pattern)*sizeof(WCHAR));
    expression.MaximumLength=expression.Length;
    name.Buffer=found->cFileName;name.Length=(USHORT)(wcslen(found->cFileName)*sizeof(WCHAR));
    name.MaximumLength=name.Length;
    __try {matches=RtlIsNameInExpression(&expression,&name,TRUE,NULL);}
    __except(GetExceptionCode()==0xc0000017?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    if(!matches)return ERROR_FILE_NOT_FOUND;
    found->dwFileAttributes=8;
    allocated=allocate_search(INVALID_HANDLE_VALUE);
    if(allocated==(ULONG)-1)return ERROR_NOT_ENOUGH_MEMORY;
    *handle=(WORD)allocated;
    status=search_result(*handle,0x0808,TRUE,found);
    if(status) {close_search(*handle);*handle=0;return native_error((NTSTATUS)status);}
    return 0;
}

static DWORD search_request(LFN_REQUEST *r)
{
    WIN32_FIND_DATAW found;
    DWORD status,error;
    if (!valid_request(r) ||
        !r->pdb || (r->pdb&0xffff)) return ERROR_INVALID_PARAMETER;
    r->taken = 0; r->handle = 0;
    if (r->operation == 10)
        return close_search(r->mode) ? 0 : ERROR_INVALID_HANDLE;
    if (r->action > 1) return ERROR_INVALID_PARAMETER;
    if (r->operation == 8) {
        if (!valid_path(r->path,r->chars))
            return ERROR_INVALID_PARAMETER;
        /* WinMe asks for a label with CX=0008h. Ordinary DEM filtering
         * would allow archive files when the required mask (CH) is zero. */
        error=(r->attributes==0x0008 || r->attributes==0x0808)?
            volume_search((LPCWSTR)r->path,&found,&r->handle):
            open_search((LPCWSTR)r->path,r->attributes,&found,&r->handle);
        if(error)return error;
    } else if (r->operation == 9) {
        status = search_result(r->mode,0,FALSE,&found);
        if (status) return native_error((NTSTATUS)status);
        r->handle = 0;
    } else return ERROR_INVALID_FUNCTION;
    if (r->action == 1) {
        FILETIME times[3];
        status = convert_time(&times[0], &found.ftCreationTime, 1);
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
    memcpy(r->result.find_metadata,&found,offsetof(WIN32_FIND_DATAW,cFileName));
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
    delete_guest = (DELETE_FILE)GetProcAddress(worker, "compat_fs_DeleteFileW");
    allocate_dos = (ALLOCATE)GetProcAddress(worker, "VDDAllocateDosHandle");
    associate_dos = (ASSOCIATE)GetProcAddress(worker, "VDDAssociateNtHandle");
    find_guest = (FIND)GetProcAddress(worker, "compat_fs_FindFirstFileW");
    allocate_search = (SEARCH_ALLOCATE)GetProcAddress(worker, "demWOWLFNAllocateSearchHandle");
    close_search = (SEARCH_CLOSE)GetProcAddress(worker, "ntvdm_lfn_search_close");
    convert_time = (CONVERT_TIME)GetProcAddress(worker, "dempLFNConvertFileTime");
    search_result = (SEARCH_RESULT)GetProcAddress(worker, "ntvdm_lfn_search_result");
    time_control = (TIME_CONTROL)GetProcAddress(worker, "demLFNFileTimeControl");
    use_utc = (USE_UTC)GetProcAddress(worker, "dempUseUTCTimeByHandle");
    query_path = (QUERY_PATH)GetProcAddress(worker, "ntvdm_lfn_path");
    directory_guest = (DIRECTORY)GetProcAddress(worker, "ntvdm_lfn_directory");
    subst_guest = (SUBST)GetProcAddress(worker, "ntvdm_lfn_subst");
    generate_short = (SHORT_NAME)GetProcAddress(worker, "ntvdm_lfn_short_name");
    ready = generate_short && subst_guest && directory_guest && delete_guest && query_path && time_control && use_utc && search_result && convert_time && find_guest && allocate_search && close_search && get_ds && get_si && set_cf && set_ax && map_guest && open_guest &&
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
        switch(request.operation) {
        case 1:error=open_request(&request);break;
        case 7:case 18:error=path_request(&request);break;
        case 8:case 9:case 10:error=search_request(&request);break;
        case 12:error=delete_request(&request);break;
        case 13:case 14:error=directory_request(&request);break;
        case 16:error=subst_request(&request);break;
        case 15:error=short_name_request(&request);break;
        default:error=namespace_request(&request);break;
        }
        request.error = (WORD)error;
        memcpy(guest, &request, sizeof(request));
    }
    set_ax((USHORT)error);
    set_cf(error != ERROR_SUCCESS);
}
