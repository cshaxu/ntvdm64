/* Test-only persistent bytes. The real provider still decodes, serializes,
 * locks and replaces its view. Each writer has its own pending image. */
#include <wchar.h>
typedef struct {
    DWORD size;
    BYTE bytes[65535];
} compat_wow_test_image;
static compat_wow_test_image compat_wow_test_pending, *compat_wow_test_store;
static DWORD compat_wow_test_refusal;
static BOOL compat_wow_test_flushed;

DWORD compat_guest_fs_product_path_w(LPCWSTR relative, LPWSTR path, DWORD capacity)
{
    if (_wcsicmp(relative,L"system32\\NTVDM.REG")) return ERROR_FILE_NOT_FOUND;
    return wcscpy_s(path,capacity,relative) ? ERROR_INSUFFICIENT_BUFFER : ERROR_SUCCESS;
}
static void compat_wow_test_seed(compat_wow_test_image *image, const char *data)
{
    compat_wow_test_store=image;
    image->size=(DWORD)strlen(data);
    memcpy(image->bytes,data,image->size);
}
static HANDLE compat_wow_test_open(LPCWSTR name, DWORD access, DWORD share, DWORD mode)
{
    if (mode==OPEN_EXISTING && access==GENERIC_READ && share==(FILE_SHARE_DELETE|FILE_SHARE_READ)
            && !_wcsicmp(name,L"system32\\NTVDM.REG")) return compat_wow_test_store;
    if (mode==TRUNCATE_EXISTING && access==GENERIC_WRITE && !share && !wcscmp(name,L"system32\\reg.tmp")) {
        compat_wow_test_flushed=FALSE;
        return &compat_wow_test_pending;
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return INVALID_HANDLE_VALUE;
}
static BOOL compat_wow_test_read(HANDLE h, void *data, DWORD bytes, DWORD *done)
{
    if (h!=compat_wow_test_store || bytes!=compat_wow_test_store->size) return FALSE;
    memcpy(data,compat_wow_test_store->bytes,bytes);
    *done=bytes;
    return TRUE;
}
static BOOL compat_wow_test_write(HANDLE h, const void *data, DWORD bytes, DWORD *done)
{
    if (h!=&compat_wow_test_pending || bytes>sizeof(compat_wow_test_pending.bytes)) return FALSE;
    memcpy(compat_wow_test_pending.bytes,data,bytes);
    compat_wow_test_pending.size=*done=bytes;
    return TRUE;
}
static BOOL compat_wow_test_replace(LPCWSTR target, LPCWSTR pending)
{
    if (!compat_wow_test_flushed || _wcsicmp(target,L"system32\\NTVDM.REG") ||
            wcscmp(pending,L"system32\\reg.tmp")) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (compat_wow_test_refusal) {
        SetLastError(compat_wow_test_refusal);
        return FALSE;
    }
    *compat_wow_test_store=compat_wow_test_pending;
    return TRUE;
}
#define CreateFileW(p,a,s,b,m,c,d) compat_wow_test_open(p,a,s,m)
#define GetFileSizeEx(h,n) (((n)->QuadPart=compat_wow_test_store->size),TRUE)
#define ReadFile(h,d,n,r,o) compat_wow_test_read(h,d,n,r)
#define WriteFile(h,d,n,r,o) compat_wow_test_write(h,d,n,r)
#define GetTempFileNameW(dir,p,n,t) (!wcscmp(dir,L"system32") && !wcscpy_s(t,MAX_PATH,L"system32\\reg.tmp"))
#define FlushFileBuffers(h) (compat_wow_test_flushed=((h)==&compat_wow_test_pending))
#define ReplaceFileW(a,b,c,d,e,f) compat_wow_test_replace(a,b)
#define MoveFileExW(a,b,f) compat_wow_test_replace(b,a)
#define DeleteFileW(p) ((void)(p))
#define CloseHandle(h) ((h)==compat_wow_test_store || (h)==&compat_wow_test_pending || CloseHandle(h))
