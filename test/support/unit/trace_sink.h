/* Record the actual formatted writes, including the failed-open path. */
static char compat_test_trace[512];
static DWORD compat_test_used, compat_test_opens, compat_test_closes;
static HANDLE compat_test_open(const char *name, DWORD access, DWORD share, DWORD mode)
{
    ++compat_test_opens;
    if (strcmp(name,"enabled.trace") || access!=FILE_APPEND_DATA || mode!=OPEN_ALWAYS ||
            !(share&FILE_SHARE_READ)) {
        SetLastError(ERROR_PATH_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    SetLastError(ERROR_ALREADY_EXISTS);
    return compat_test_trace;
}
static BOOL compat_test_write(HANDLE out, const void *data, DWORD bytes, DWORD *done)
{
    if (out!=compat_test_trace || bytes>sizeof(compat_test_trace)-compat_test_used) return FALSE;
    memcpy(compat_test_trace+compat_test_used,data,bytes);
    compat_test_used+=bytes;
    *done=bytes;
    return TRUE;
}
#define CreateFileA(p,a,s,b,m,c,d) compat_test_open(p,a,s,m)
#define WriteFile(h,d,n,r,o) compat_test_write(h,d,n,r)
#define CloseHandle(h) do { if ((h)==compat_test_trace) ++compat_test_closes; } while (0)
