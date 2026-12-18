/* Unicode open adapter for the existing BOP58 and DOS JFT/SFT interfaces.
 * See README.md for ABI provenance and the intentionally bounded operation.
 * No private handle table, drive-map parser or asynchronous guest access.
 */
#include <windows.h>
#include <string.h>
#include <winternl.h>
#include <stddef.h>
#include "request.h"
#include "dem-local.h"
#pragma warning(push)
#pragma warning(disable:4201) /* Original DEM register unions. */
#include "dem-user-frame.inc"
#pragma warning(pop)
typedef WORD (WINAPI *GET16)(void);
typedef void (__cdecl *SETCF)(ULONG);
typedef void (WINAPI *SETAX)(USHORT);
typedef BYTE *(__cdecl *MAP)(ULONG, ULONG, BYTE);
typedef HANDLE (WINAPI *OPENOEM)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES,
                              DWORD, DWORD, HANDLE);
typedef SHORT (__cdecl *ALLOCATE)(ULONG, PVOID *, PVOID *);
typedef VOID (__cdecl *ASSOCIATE)(PVOID, HANDLE, WORD);
static GET16 get_ds, get_si;
static SETCF set_cf;
static SETAX set_ax;
static MAP map_guest;
static OPENOEM open_oem;
typedef DWORD (WINAPI *GETENV_OEM)(LPSTR,LPSTR,DWORD);
static GETENV_OEM drive_environment;
static ALLOCATE allocate_dos;
static ASSOCIATE associate_dos;
typedef ULONG (__cdecl *SEARCH_ALLOCATE)(HANDLE);
typedef ULONG (__cdecl *LFN_ENTRY)(PVOID);
static SEARCH_ALLOCATE allocate_search;
typedef HANDLE (__cdecl *SEARCH_GET)(USHORT);
static SEARCH_GET get_search;

/* XP 303 clears both filter masks. Keep only the request attributes and
 * a borrowed identity for each possible DEM slot. No cursor ownership.
 * A DOS exit may bypass 71A1, so always validate with 306 and overwrite
 * on allocation. The VxD serializes requests. */
enum { SEARCH_TAG = 0x4000 };
static struct { HANDLE cursor; WORD attributes; } filters[SEARCH_TAG];
static LFN_ENTRY lfn_entry;

/* XP 71A1 takes only BX. DEM checks the PSP and closes the cursor. */
static BOOL close_search(USHORT handle)
{
    DEMUSERFRAME frame = {0};
    frame.User_AX = 0x71a1;
    frame.User_BX = handle;
    lfn_entry(&frame);
    if (frame.User_ProtMode_F & 1) return FALSE;
    if ((USHORT)(handle-SEARCH_TAG)<SEARCH_TAG)
        filters[handle-SEARCH_TAG].cursor=NULL;
    return TRUE;
}
static BOOL ready;
__declspec(dllimport) BOOLEAN NTAPI RtlIsNameInExpression(PUNICODE_STRING,PUNICODE_STRING,BOOLEAN,PWCH);
__declspec(dllimport) WCHAR NTAPI RtlUpcaseUnicodeChar(WCHAR);
typedef char request_size_is_1156[sizeof(LFN_REQUEST) == 1156 ? 1 : -1];

static BOOL valid_request(const LFN_REQUEST *r)
{
    return r->size == sizeof(*r) && r->version == LFN_VERSION &&
        (!r->reserved || (r->reserved==1 && (r->operation==7 || r->operation==18) && !r->second_chars));
}

static BOOL valid_path(const uint16_t *path, WORD chars)
{
    unsigned i;
    if (!chars || chars >= LFN_PATH_CHARS || path[chars]) return FALSE;
    for (i = 0; i < chars; ++i) if (!path[i]) return FALSE;
    return TRUE;
}

static DWORD associate_open(LFN_REQUEST *r, HANDLE file, DWORD error)
{
    WORD taken = 1;
    PVOID sft;
    SHORT handle;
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


static DWORD native_error(NTSTATUS status);

/* Normalize in the selected VM before resolving its root. 8000h leaves
 * SUBST unexpanded: CreateFileOem applies it once, even for Unicode targets.
 * Neither a failed lookup nor a missing drive permits a host-drive retry. */
#define PATH_CAPACITY 32767
typedef struct {
    WCHAR guest[PATH_CAPACITY];
    WCHAR host[PATH_CAPACITY];
} MAPPED_PATH;

static DWORD mapped_path(LPCWSTR input, MAPPED_PATH *path)
{
    WCHAR *guest = path->guest, *host = path->host;
    char drive[] = "A:\\";
    HANDLE root;
    DWORD length, error = 0;
    const DWORD capacity = PATH_CAPACITY;
    /* The SYS callback supplies the guest cwd. Resolve dot components
     * before joining a mapped root, never against the host process cwd. */
    if (!input[0] || input[1]!=L':' || (input[2]!=L'\\' && input[2]!=L'/'))
        return ERROR_BAD_PATHNAME;
    length = GetFullPathNameW(input, capacity, guest, NULL);
    if (!length) return GetLastError();
    if (length >= capacity) return ERROR_FILENAME_EXCED_RANGE;
    if (!((guest[0] >= L'A' && guest[0] <= L'Z') ||
          (guest[0] >= L'a' && guest[0] <= L'z')) || guest[1] != L':' || guest[2] != L'\\') {
        return ERROR_BAD_PATHNAME;
    }
    drive[0] = (char)guest[0];
    root = open_oem(drive, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                    NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (root == INVALID_HANDLE_VALUE) return GetLastError();
    length = GetFinalPathNameByHandleW(root, host, capacity, FILE_NAME_OPENED | VOLUME_NAME_DOS);
    if (!length) error = GetLastError();
    CloseHandle(root);
    if (error) return error;
    if (length >= capacity) return ERROR_FILENAME_EXCED_RANGE;
    /* Use the ordinary DOS/UNC syntax used by the mapping provider. */
    if (!wcsncmp(host, L"\\\\?\\UNC\\", 8)) {
        memmove(host + 2, host + 8, (length - 7) * sizeof(WCHAR));
        length -= 6;
    } else if (length >= 7 && !wcsncmp(host, L"\\\\?\\", 4) && host[5] == L':') {
        memmove(host, host + 4, (length - 3) * sizeof(WCHAR));
        length -= 4;
    } else {
        return ERROR_NOT_SUPPORTED;
    }
    if (host[length - 1] == L'\\') host[--length] = 0;
    if (length + wcslen(guest + 2) >= capacity) error = ERROR_FILENAME_EXCED_RANGE;
    else wcscpy_s(host + length, capacity - length, guest + 2);
    return error;
}

static HANDLE open_guest(LPCWSTR name, DWORD access, DWORD sharing, LPSECURITY_ATTRIBUTES sa,
                         DWORD disposition, DWORD flags, HANDLE templ)
{
    typedef ULONG (NTAPI *DEVICE)(PCWSTR);
    DEVICE device = (DEVICE)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlIsDosDeviceName_U");
    MAPPED_PATH *path;
    HANDLE file = INVALID_HANDLE_VALUE;
    DWORD error;
    /* The worker supplies the virtual console endpoints. Other DOS devices
     * already go to CreateFileW without guest drive translation. */
    if (!_wcsicmp(name, L"CONIN$") || !_wcsicmp(name, L"CONOUT$"))
        return open_oem(!_wcsicmp(name, L"CONIN$") ? "CONIN$" : "CONOUT$",
                        access, sharing, sa, disposition, flags, templ);
    if (!device) { SetLastError(ERROR_PROC_NOT_FOUND); return INVALID_HANDLE_VALUE; }
    if (wcsncmp(name, L"\\\\", 2) && device(name))
        return CreateFileW(name, access, sharing, sa, disposition, flags, templ);
    path = HeapAlloc(GetProcessHeap(), 0, sizeof(*path));
    if (!path) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return INVALID_HANDLE_VALUE; }
    error = mapped_path(name, path);
    if (!error) {
        SetLastError(ERROR_SUCCESS);
        file = CreateFileW(path->host, access, sharing, sa, disposition, flags, templ);
        error = GetLastError(); /* OPEN_ALWAYS distinguishes create and replace. */
    }
    HeapFree(GetProcessHeap(), 0, path);
    SetLastError(error);
    return file;
}

static HANDLE find_guest(LPCWSTR name, LPWIN32_FIND_DATAW found)
{
    MAPPED_PATH *path = HeapAlloc(GetProcessHeap(), 0, sizeof(*path));
    HANDLE search = INVALID_HANDLE_VALUE;
    DWORD error;
    if (!path) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return INVALID_HANDLE_VALUE; }
    error = mapped_path(name, path);
    if (!error) {
        search = FindFirstFileW(path->host, found);
        error = GetLastError();
    }
    HeapFree(GetProcessHeap(), 0, path);
    SetLastError(error);
    return search;
}

static DWORD open_request(LFN_REQUEST *r)
{
    static const DWORD sharing[] = {
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0,
        FILE_SHARE_READ, FILE_SHARE_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE
    };
    static const DWORD rights[] = {
        GENERIC_READ, GENERIC_WRITE, GENERIC_READ | GENERIC_WRITE, 0, GENERIC_READ
    };
    DWORD mode = r->mode, share = (mode >> 4) & 7, access = mode & 7;
    DWORD disposition, flags, error;
    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, !(mode & 0x80)};
    HANDLE file;
    r->handle = 0xffff;
    r->taken = 0;
    if (!valid_request(r) || r->operation != 1 || !r->pdb || (r->pdb & 0xffff) ||
        !valid_path(r->path, r->chars) || (mode & ~0xf7ffu) || (r->attributes & ~0x27u))
        return ERROR_INVALID_PARAMETER;
    if (share >= _countof(sharing) || access >= _countof(rights) || !rights[access])
        return ERROR_INVALID_PARAMETER;
    switch (r->action) {
    case 1: disposition = OPEN_EXISTING; break;
    case 2: disposition = TRUNCATE_EXISTING; break;
    case 0x10: disposition = CREATE_NEW; break;
    case 0x11: case 0x12: disposition = OPEN_ALWAYS; break;
    default: return ERROR_INVALID_PARAMETER;
    }
    /* Bits 3 and 15 are hints. Bit 12 retains the worker's 32-bit offset range. */
    flags = r->attributes ? r->attributes : FILE_ATTRIBUTE_NORMAL;
    if (mode & 0x0008) flags |= FILE_FLAG_RANDOM_ACCESS;
    if (mode & 0x8000) flags |= FILE_FLAG_SEQUENTIAL_SCAN;
    if (mode & 0x0100) flags |= FILE_FLAG_NO_BUFFERING;
    if (mode & 0x4000) flags |= FILE_FLAG_WRITE_THROUGH;
    SetLastError(ERROR_SUCCESS);
    file = open_guest((LPCWSTR)r->path, rights[access], sharing[share], &sa, disposition, flags, NULL);
    error = GetLastError();
    if (file == INVALID_HANDLE_VALUE) return error ? error : ERROR_OPEN_FAILED;
    return associate_open(r, file, error);
}

/* Namespace operations share the mapped open path. Only a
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
        status=demLFNFileTimeControl(1,&times[index],info);
        if(status)return native_error((NTSTATUS)status);
        if(!SetFileTime(file,index==0?&times[0]:NULL,
            index==1?&times[1]:NULL,index==2?&times[2]:NULL))return GetLastError();
    } else {
        if(!GetFileTime(file,&times[0],&times[1],&times[2]))return GetLastError();
        status=demLFNFileTimeControl(dempUseUTCTimeByHandle(file)?0x10:0,&times[index],info);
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

/* Delete the mapped file itself, including a reparse point. Omit backup
 * semantics so the file operation cannot remove a directory. */
static DWORD delete_file(LPCWSTR path)
{
    HANDLE file=open_guest(path,DELETE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_DELETE_ON_CLOSE,NULL);
    if(file==INVALID_HANDLE_VALUE)return GetLastError();
    return CloseHandle(file)?ERROR_SUCCESS:GetLastError();
}

/* DOS SI!=0 enables wildcard expansion. Both routes delete through the same
 * mapped Win32 facade; no separate matcher, mapping or handle registry. */
static DWORD delete_request(LFN_REQUEST *r)
{
    WCHAR path[LFN_PATH_CHARS],*leaf,*part;
    WIN32_FIND_DATAW found;
    HANDLE search;
    WORD must=r->attributes>>8, mask=r->attributes&255;
    DWORD error=0,status=0;
    size_t prefix,length;
    BOOL deleted=FALSE;
    r->handle=0;r->taken=0;
    if(!valid_request(r) || !valid_path(r->path,r->chars))return ERROR_INVALID_PARAMETER;
    if(!r->action) {
        if(wcspbrk((LPCWSTR)r->path,L"*?"))return ERROR_INVALID_PARAMETER;
        return delete_file((LPCWSTR)r->path);
    }
    if(!r->pdb || (r->pdb&0xffff))return ERROR_INVALID_PARAMETER;
    wcscpy_s(path,LFN_PATH_CHARS,(LPCWSTR)r->path);
    for(part=path;*part;++part)if(*part==L'/')*part=L'\\';
    leaf=wcsrchr(path,L'\\');
    leaf=leaf?leaf+1:path+(path[1]==L':'?2:0);
    prefix=(size_t)(leaf-path);
    /* As in XP 7141, the native enumeration never escapes this call. */
    search=find_guest(path,&found);
    if(search==INVALID_HANDLE_VALUE)return GetLastError();
    if(!dempLFNMatchFile(&found,must,mask))
        status=dempLFNFindNextFile(search,&found,must,mask);
    while(!status) {
        length=wcslen(found.cFileName);
        if(prefix+length>=LFN_PATH_CHARS) {error=ERROR_FILENAME_EXCED_RANGE;break;}
        memcpy(leaf,found.cFileName,(length+1)*sizeof(WCHAR));
        error=delete_file(path);
        if(error)break;
        deleted=TRUE;
        status=dempLFNFindNextFile(search,&found,must,mask);
    }
    FindClose(search);
    if(!deleted && status) {
        error=native_error((NTSTATUS)status);
        if(error==ERROR_NO_MORE_FILES)error=ERROR_FILE_NOT_FOUND;
    }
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

static DWORD open_parent(LPCWSTR path, DWORD access, HANDLE *parent, LPCWSTR *leaf)
{
    WCHAR directory[LFN_PATH_CHARS];
    DWORD error = split_parent(path, directory, leaf);
    if (error) return error;
    *parent = open_directory(directory, FILE_LIST_DIRECTORY | access);
    return *parent == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;
}

static DWORD create_directory(LPCWSTR path)
{
    HANDLE file, parent;
    LPCWSTR leaf;
    UNICODE_STRING text;
    OBJECT_ATTRIBUTES object = {0};
    IO_STATUS_BLOCK io;
    NTCREATE create;
    DWORD error = open_parent(path, FILE_ADD_SUBDIRECTORY, &parent, &leaf);
    if (error) return error;
    create = (NTCREATE)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtCreateFile");
    if (!create) error = ERROR_PROC_NOT_FOUND;
    else {
        text.Buffer = (PWSTR)leaf;
        text.Length = (USHORT)(wcslen(leaf)*sizeof(WCHAR));
        text.MaximumLength = text.Length;
        object.Length = sizeof(object);
        object.RootDirectory = parent;
        object.ObjectName = &text;
        object.Attributes = 0x40;
        error = native_error(create(&file, FILE_READ_ATTRIBUTES | SYNCHRONIZE,
            &object, &io, NULL, FILE_ATTRIBUTE_DIRECTORY,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            2, 0x21, NULL, 0)); /* FILE_CREATE, directory, synchronous. */
        if (!error) CloseHandle(file);
    }
    CloseHandle(parent);
    return error;
}

static DWORD rename_with_alias(HANDLE file, HANDLE old_parent, HANDLE parent, LPCWSTR leaf)
{
    WCHAR alias[14] = {0}, original[LFN_PATH_CHARS];
    BOOL spaces, legal;
    DWORD error, rollback;
    if (!CheckNameLegalDOS8Dot3W(leaf, NULL, 0, &spaces, &legal))
        return GetLastError();
    /* A short destination is its own DOS name. Holding the previous alias
     * on a backup would prevent a replacement at the old name. */
    if (legal && !spaces) return relative_rename(file, parent, leaf);
    error = original_names(file, original, alias);
    if (error) return error;
    error = relative_rename(file, parent, leaf);
    if (error) return error;
    error = generated_alias(file, leaf);
    if (!error) return ERROR_SUCCESS;
    rollback = relative_rename(file, old_parent, original);
    if (rollback) return rollback;
    if (!SetFileShortNameW(file, alias)) return GetLastError();
    return error;
}

static DWORD rename_request(const LFN_REQUEST *r)
{
    LPCWSTR path = (LPCWSTR)r->path, old_leaf, leaf;
    HANDLE file, parent, old_parent;
    DWORD error;
    if (!valid_path(r->second_path, r->second_chars)) return ERROR_INVALID_PARAMETER;
    error = open_parent((LPCWSTR)r->second_path, 0, &parent, &leaf);
    if (error) return error;
    error = open_parent(path, 0, &old_parent, &old_leaf);
    if (!error) {
        file = open_directory(path, DELETE | FILE_READ_ATTRIBUTES);
        if (file == INVALID_HANDLE_VALUE) error = GetLastError();
        else {
            error = rename_with_alias(file, old_parent, parent, leaf);
            CloseHandle(file);
        }
        CloseHandle(old_parent);
    }
    CloseHandle(parent);
    return error;
}

static DWORD remove_directory(HANDLE file)
{
    FILE_DISPOSITION_INFO disposition = {TRUE};
    FILE_BASIC_INFO basic;
    if (!GetFileInformationByHandleEx(file, FileBasicInfo, &basic, sizeof(basic)))
        return GetLastError();
    if (!(basic.FileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return ERROR_DIRECTORY;
    return SetFileInformationByHandle(file, FileDispositionInfo, &disposition, sizeof(disposition))
        ? ERROR_SUCCESS : GetLastError();
}

static DWORD attribute_request(LFN_REQUEST *r, HANDLE file)
{
    FILE_BASIC_INFO basic = {0};
    r->handle = 0x7143;
    r->taken = r->attributes;
    if (r->mode == 2) return compressed_size(r, file);
    if (r->mode >= 3) return attribute_time(r, file);
    if (!r->mode) {
        if (!GetFileInformationByHandleEx(file, FileBasicInfo, &basic, sizeof(basic)))
            return GetLastError();
        r->handle = r->taken = (WORD)(basic.FileAttributes & 0x37);
        return ERROR_SUCCESS;
    }
    basic.FileAttributes = r->attributes & 0x27;
    if (!basic.FileAttributes) basic.FileAttributes = FILE_ATTRIBUTE_NORMAL;
    return SetFileInformationByHandle(file, FileBasicInfo, &basic, sizeof(basic))
        ? ERROR_SUCCESS : GetLastError();
}

static DWORD volume_request(LFN_REQUEST *r, HANDLE file)
{
    WCHAR filesystem[32];
    DWORD maximum, flags;
    if (!GetVolumeInformationByHandleW(file, NULL, 0, NULL, &maximum, &flags, filesystem, 32))
        return GetLastError();
    r->volume_flags = (flags & 0x8007) | 0x4000;
    r->maximum_component = min(maximum, LFN_PATH_CHARS - 1);
    r->maximum_path = LFN_PATH_CHARS;
    for (unsigned i = 0; i < 32; ++i) {
        if (filesystem[i] > 127) return ERROR_INVALID_DATA;
        r->filesystem[i] = (char)filesystem[i];
        if (!filesystem[i]) break;
    }
    return ERROR_SUCCESS;
}

static DWORD namespace_request(LFN_REQUEST *r)
{
    LPCWSTR path = (LPCWSTR)r->path;
    DWORD error, access = FILE_READ_ATTRIBUTES;
    HANDLE file;
    r->handle = r->taken = 0;
    if (!valid_request(r) || !valid_path(r->path, r->chars)) return ERROR_INVALID_PARAMETER;
    switch (r->operation) {
    case 2: return create_directory(path);
    case 3: access |= DELETE; break;
    case 4:
        if (r->mode > 8) return ERROR_INVALID_PARAMETER;
        if (r->mode == 1 && (r->attributes & ~0x2fu)) return ERROR_ACCESS_DENIED;
        if (r->mode & 1) access = FILE_WRITE_ATTRIBUTES;
        break;
    case 5: return rename_request(r);
    case 6: case 17: break;
    default: return ERROR_INVALID_FUNCTION;
    }
    file = open_directory(path, access);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    switch (r->operation) {
    case 3: error = remove_directory(file); break;
    case 4: error = attribute_request(r, file); break;
    case 6: error = volume_request(r, file); break;
    default: error = volume_space(file, &r->result.space); break;
    }
    CloseHandle(file);
    return error;
}

/* Transform both paths so a long or non-OEM host prefix never leaks into
 * the guest spelling. Only the selected DOS drive supplies the root. */
static DWORD translate_path(LPCWSTR input, LPWSTR output, WORD mode)
{
    MAPPED_PATH *path;
    DWORD error,n,m;
    size_t root;
    WCHAR separator;
    DWORD (WINAPI *convert)(LPCWSTR,LPWSTR,DWORD);
    if (!(mode&255)) {
        n=GetFullPathNameW(input,LFN_PATH_CHARS,output,NULL);
        if(!n)return GetLastError();
        return n<LFN_PATH_CHARS?0:ERROR_FILENAME_EXCED_RANGE;
    }
    path=HeapAlloc(GetProcessHeap(),0,sizeof(*path));
    if(!path)return ERROR_NOT_ENOUGH_MEMORY;
    error=mapped_path(input,path);
    if(error)goto done;
    convert=(mode&255)==1?GetShortPathNameW:GetLongPathNameW;
    root=wcslen(path->host)-(wcslen(path->guest)-3);
    separator=path->host[root];
    path->host[root]=0;
    m=convert(path->host,path->guest,PATH_CAPACITY);
    path->host[root]=separator;
    if(!m){error=GetLastError();goto done;}
    if(m>=PATH_CAPACITY){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    n=convert(path->host,path->host,PATH_CAPACITY);
    if(!n){error=GetLastError();goto done;}
    if(n>=PATH_CAPACITY){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    if(n<m || path->guest[m-1]!=L'\\' || _wcsnicmp(path->host,path->guest,m)){
        error=ERROR_BAD_PATHNAME;goto done;
    }
    if(n-m+3>=LFN_PATH_CHARS){error=ERROR_FILENAME_EXCED_RANGE;goto done;}
    memcpy(output,input,3*sizeof(WCHAR));
    wcscpy_s(output+3,LFN_PATH_CHARS-3,path->host+m);
done:
    HeapFree(GetProcessHeap(),0,path);
    return error;
}

/* Persist missing aliases only below the guest root. */
static DWORD dos_path(LPCWSTR input,LPWSTR output,WORD mode)
{
    WCHAR path[LFN_PATH_CHARS],leaf[LFN_PATH_CHARS],alias[14];
    DWORD status=translate_path(input,output,mode);
    if(status)return status;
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
        status=translate_path(input,output,mode);
        if(status)return status;
    }
    return ERROR_INVALID_NAME;
}

/* Classic FindFirst still uses the DOS DTA. Resolve the parent separately
 * for a wildcard or an absent 8.3 leaf. Never truncate a literal long leaf. */
static DWORD classic_leaf(WCHAR *path, WCHAR *output)
{
    WCHAR parent[LFN_PATH_CHARS];
    const WCHAR *leaf;
    BOOL spaces, legal;
    DWORD error;
    size_t n;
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

static DWORD classic_path(WCHAR *path, WCHAR *output, WORD function)
{
    DWORD error;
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
    return classic_leaf(path, output);
}

/* DOS supplies the selected drive and its current directory through the SYS
 * callback. Normalize a fully qualified guest string (no host cwd lookup),
 * then resolve the drive through its DOS root handle. */
static DWORD join_guest_path(const LFN_REQUEST *r, WCHAR joined[LFN_PATH_CHARS])
{
    LPCWSTR tail = (LPCWSTR)r->path;
    size_t count, used = 3;
    if (tail[0] == L'\\' && tail[1] == L'\\') {
        wcscpy_s(joined, LFN_PATH_CHARS, tail);
        return ERROR_SUCCESS;
    }
    if (!r->action || r->action > 26 || r->second_chars >= LFN_PATH_CHARS ||
        wcsnlen((LPCWSTR)r->second_path, LFN_PATH_CHARS) != r->second_chars)
        return ERROR_INVALID_PARAMETER;
    joined[0] = (WCHAR)(L'A' + r->action - 1);
    joined[1] = L':';
    joined[2] = L'\\';
    if (tail[1] == L':') {
        WCHAR drive = tail[0];
        if (drive >= L'a' && drive <= L'z') drive -= L'a' - L'A';
        if (drive != joined[0]) return ERROR_INVALID_DRIVE;
        tail += 2;
    }
    if (*tail == L'\\' || *tail == L'/') {
        ++tail;
        /* 7160 without bit 15: the driver already queried the actual
         * substitution. Expand only the drive component. */
        if (r->operation==7 && !(r->mode&0x8000) && r->second_chars) {
            LPCWSTR target=(LPCWSTR)r->second_path;
            if (r->second_chars<3 || target[1]!=L':' || target[2]!=L'\\')
                return ERROR_BAD_PATHNAME;
            used=r->second_chars;
            memcpy(joined,target,used*sizeof(WCHAR));
            if(joined[used-1]!=L'\\')joined[used++]=L'\\';
        }
    } else if (r->reserved) {
        /* Only a successful long chdir in this VM can set this flag.
         * DOS saved the full short path in =X: before reducing CDS to root. */
        char name[]="=A:", cwd[LFN_PATH_CHARS];
        name[1]=(char)joined[0];
        DWORD n=drive_environment(name,cwd,sizeof(cwd));
        if(n>67 && n<sizeof(cwd) && !_strnicmp(cwd,name+1,2) && cwd[2]=='\\') {
            int length=MultiByteToWideChar(CP_OEMCP,0,cwd,-1,joined,LFN_PATH_CHARS);
            if(!length)return GetLastError();
            used=(size_t)length-1;
            if(joined[used-1]!=L'\\')joined[used++]=L'\\';
        }
    } else if (r->second_chars) {
        count = r->second_chars;
        if (used + count + 1 >= LFN_PATH_CHARS) return ERROR_FILENAME_EXCED_RANGE;
        memcpy(joined + used, r->second_path, count * sizeof(WCHAR));
        used += count;
        joined[used++] = L'\\';
    }
    if (!wcscmp(tail,L".") && joined[used-1]==L'\\') {
        joined[used==3 ? 3 : used-1]=0;
        return ERROR_SUCCESS;
    }
    count = wcslen(tail);
    if (used + count >= LFN_PATH_CHARS) return ERROR_FILENAME_EXCED_RANGE;
    memcpy(joined + used, tail, (count + 1) * sizeof(WCHAR));
    return ERROR_SUCCESS;
}

static DWORD path_request(LFN_REQUEST *r)
{
    WCHAR joined[LFN_PATH_CHARS];
    LPWSTR output = (LPWSTR)r->second_path;
    DWORD error;
    if (!valid_request(r) || !valid_path(r->path, r->chars)) return ERROR_INVALID_PARAMETER;
    if (r->operation == 7 && ((r->mode & ~0x8003) || (r->mode & 0xff) > 2))
        return ERROR_INVALID_PARAMETER;
    error = join_guest_path(r, joined);
    if (error) return error;
    if (r->operation == 18) error = classic_path(joined, output, r->mode);
    else if ((r->mode & 0xff) == 1) error = dos_path(joined, output, r->mode);
    else error = translate_path(joined,output,r->mode);
    if (error) return error;
    r->second_chars = (WORD)wcslen(output);
    r->handle = r->taken = 0;
    return ERROR_SUCCESS;
}

static DWORD short_name_request(LFN_REQUEST *r)
{
    DWORD status;
    if(!valid_request(r) || !valid_path(r->path,r->chars) || r->mode>1)
        return ERROR_INVALID_PARAMETER;
    if(wcspbrk((LPCWSTR)r->path,L"\\/:"))return ERROR_INVALID_NAME;
    memset(r->second_path,0,sizeof(r->second_path));
    status=demLFNGenerateShortFileName((LPSTR)r->second_path,(LPSTR)r->path,r->mode,0x22);
    if(status)return native_error((NTSTATUS)status);
    r->second_chars=(WORD)wcslen((LPCWSTR)r->second_path);
    r->handle=0;r->taken=0;
    return 0;
}

static DWORD register_search(HANDLE cursor,WORD attributes,WORD *handle)
{
    ULONG dos=allocate_search(cursor);
    if(dos==(ULONG)-1) {
        FindClose(cursor);
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    if(dos-SEARCH_TAG>=SEARCH_TAG) {
        close_search((WORD)dos);
        return ERROR_INVALID_HANDLE;
    }
    filters[dos-SEARCH_TAG].cursor=cursor;
    filters[dos-SEARCH_TAG].attributes=attributes;
    *handle=(WORD)dos;
    return 0;
}

/* Only the volume label is synthesized: query the existing mapped directory
 * handle, use the native wildcard matcher, and borrow the original DEM table. */
static DWORD volume_search(LPCWSTR input,WIN32_FIND_DATAW *found,WORD *handle)
{
    WCHAR parent[LFN_PATH_CHARS],pattern[LFN_PATH_CHARS],*leaf,*p;
    UNICODE_STRING expression,name;
    HANDLE directory;
    DWORD error=0;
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
    /* The matched label is the only result. Give XP a Win32 single-result
     * device search already positioned at EOF. No directory enumeration,
     * second handle table or private marker in DEM. */
    WIN32_FIND_DATAW device;
    HANDLE exhausted=FindFirstFileW(L"NUL",&device);
    if(exhausted==INVALID_HANDLE_VALUE)return GetLastError();
    return register_search(exhausted,0x0808,handle);
}

static DWORD open_search(LPCWSTR path,WORD attributes,WIN32_FIND_DATAW *found,WORD *handle)
{
    HANDLE cursor=find_guest(path,found);
    WORD must=attributes>>8,mask=attributes&255;
    if(cursor==INVALID_HANDLE_VALUE)return GetLastError();
    if(!dempLFNMatchFile(found,must,mask)) {
        DWORD error=native_error((NTSTATUS)dempLFNFindNextFile(cursor,found,must,mask));
        if(error) {
            FindClose(cursor);
            return error==ERROR_NO_MORE_FILES?ERROR_FILE_NOT_FOUND:error;
        }
    }
    return register_search(cursor,attributes,handle);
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
        if (!valid_path(r->path,r->chars))return ERROR_INVALID_PARAMETER;
        error=(r->attributes==8 || r->attributes==0x0808)?
            volume_search((LPCWSTR)r->path,&found,&r->handle):
            open_search((LPCWSTR)r->path,r->attributes,&found,&r->handle);
        if(error)return error;
    } else if (r->operation == 9) {
        USHORT slot=(USHORT)(r->mode-SEARCH_TAG);
        HANDLE cursor=get_search(r->mode);
        WORD attributes;
        if(cursor==INVALID_HANDLE_VALUE || !cursor || slot>=SEARCH_TAG ||
           filters[slot].cursor!=cursor)return ERROR_INVALID_HANDLE;
        attributes=filters[slot].attributes;
        status=dempLFNFindNextFile(cursor,&found,attributes>>8,attributes&255);
        if(status)return native_error((NTSTATUS)status);
    } else return ERROR_INVALID_FUNCTION;
    if (r->action == 1) {
        FILETIME times[3];
        status = dempLFNConvertFileTime(&times[0], &found.ftCreationTime, 1);
        if (!status) status = dempLFNConvertFileTime(&times[1], &found.ftLastAccessTime, 1);
        if (!status) status = dempLFNConvertFileTime(&times[2], &found.ftLastWriteTime, 1);
        if (status) {
            if(r->operation==8){close_search(r->handle);r->handle=0;}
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
    open_oem = (OPENOEM)GetProcAddress(worker, "CreateFileOem");
    allocate_dos = (ALLOCATE)GetProcAddress(worker, "VDDAllocateDosHandle");
    associate_dos = (ASSOCIATE)GetProcAddress(worker, "VDDAssociateNtHandle");
    allocate_search = (SEARCH_ALLOCATE)GetProcAddress(worker, "demWOWLFNAllocateSearchHandle");
    get_search = (SEARCH_GET)GetProcAddress(worker, "demWOWLFNGetSearchHandle");
    lfn_entry = (LFN_ENTRY)GetProcAddress(worker, "demWOWLFNEntry");
    drive_environment = (GETENV_OEM)GetProcAddress(worker, "GetEnvironmentVariableOem");
    ready = drive_environment && allocate_search && get_search && lfn_entry && get_ds && get_si && set_cf && set_ax && map_guest && open_oem &&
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
        case 15:error=short_name_request(&request);break;
        case 2: case 3: case 4: case 5: case 6: case 17:
            error = namespace_request(&request);
            break;
        default:
            request.handle = request.taken = 0;
            error = valid_request(&request) ? ERROR_INVALID_FUNCTION : ERROR_INVALID_PARAMETER;
            break;
        }
        request.error = (WORD)error;
        memcpy(guest, &request, sizeof(request));
    }
    set_ax((USHORT)error);
    set_cf(error != ERROR_SUCCESS);
}
