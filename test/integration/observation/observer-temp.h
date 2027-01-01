#ifndef NTVDM_TEST_OBSERVER_TEMP_H
#define NTVDM_TEST_OBSERVER_TEMP_H
#include <windows.h>
#include <wchar.h>

/* NTVDM_TEMP is the validated test.ini path inherited from the test runner. */
static inline const WCHAR *observer_temp_child(const WCHAR *path)
{
    WCHAR root[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"NTVDM_TEMP", root, MAX_PATH);
    if (n <= 3 || n >= MAX_PATH || root[1] != L':') return NULL;
    for (DWORD i = 0; i < n; ++i) if (root[i] == L'/') root[i] = L'\\';
    if (root[2] != L'\\' || _wcsnicmp(path, root, n) || path[n] != L'\\') return NULL;
    return path + n + 1;
}

/* Short writable slots retain their owner receipts. Batch products are
 * winnt, winnt1 ... winnt15. */
static inline BOOL observer_stage_path(const WCHAR *path, const WCHAR *suffix)
{
    const WCHAR *child = observer_temp_child(path);
    if (!child) return FALSE;
    if (_wcsnicmp(child, L"winnt", 5)) {
        return wcsspn(child, L"0123456789abcdefABCDEF") == 1 && !_wcsicmp(child + 1, suffix);
    }
    child += 5;
    if (child[0] == L'1' && child[1] >= L'0' && child[1] <= L'5') child += 2;
    else if (*child >= L'1' && *child <= L'9') ++child;
    return !_wcsicmp(child, suffix);
}

static inline BOOL observer_stage_receipt(const WCHAR *path, const WCHAR *suffix)
{
    WCHAR root[MAX_PATH], marker[MAX_PATH];
    DWORD attributes;
    if (!observer_stage_path(path, suffix) ||
        wcsncpy_s(root, MAX_PATH, path, wcslen(path) - wcslen(suffix))) return FALSE;
    attributes = GetFileAttributesW(root);
    if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) return FALSE;
    const WCHAR *child = observer_temp_child(root);
    if (!child || swprintf_s(marker, MAX_PATH, L"%ls\\%ls", root,
            *child == L'w' || *child == L'W' ? L"product-system32-manifest.json" : L".ntvdm64-test-stage.json") < 0)
        return FALSE;
    attributes = GetFileAttributesW(marker);
    return attributes != INVALID_FILE_ATTRIBUTES &&
        !(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

static inline BOOL observer_output_path(const WCHAR *path)
{
    const WCHAR *child = observer_temp_child(path);
    return child && *child && *child != L'\\' && wcsncmp(child, L"..\\", 3) &&
        !wcschr(child, L'/') && !wcsstr(child, L"\\..\\");
}
#endif
